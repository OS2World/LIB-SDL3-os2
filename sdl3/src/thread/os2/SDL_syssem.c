/*
  Simple DirectMedia Layer
  Copyright (C) 1997-2026 Sam Lantinga <slouken@libsdl.org>

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.
*/
#include "SDL_internal.h"

#ifdef SDL_THREAD_OS2

// An implementation of semaphores for OS/2: a counter guarded by a mutex,
// with an auto-reset event semaphore to wake waiters.

#include "../../core/os2/SDL_os2.h"

#define INCL_DOSSEMAPHORES
#define INCL_DOSERRORS
#define INCL_DOSMISC
#include <os2.h>

struct SDL_Semaphore
{
    HEV hEv;
    HMTX hMtx;
    ULONG cPost;
};

SDL_Semaphore *SDL_CreateSemaphore(Uint32 initial_value)
{
    ULONG ulRC;
    SDL_Semaphore *sem = (SDL_Semaphore *)SDL_malloc(sizeof(*sem));

    if (!sem) {
        return NULL;
    }

    ulRC = DosCreateEventSem(NULL, &sem->hEv, DCE_AUTORESET, FALSE);
    if (ulRC != NO_ERROR) {
        SDL_SetError("DosCreateEventSem() failed, rc = %u", (unsigned)ulRC);
        SDL_free(sem);
        return NULL;
    }

    ulRC = DosCreateMutexSem(NULL, &sem->hMtx, 0, FALSE);
    if (ulRC != NO_ERROR) {
        SDL_SetError("DosCreateMutexSem() failed, rc = %u", (unsigned)ulRC);
        DosCloseEventSem(sem->hEv);
        SDL_free(sem);
        return NULL;
    }

    sem->cPost = initial_value;
    return sem;
}

void SDL_DestroySemaphore(SDL_Semaphore *sem)
{
    if (sem) {
        DosCloseMutexSem(sem->hMtx);
        DosCloseEventSem(sem->hEv);
        SDL_free(sem);
    }
}

static ULONG GetMsCount(void)
{
    ULONG ulNow = 0;
    DosQuerySysInfo(QSV_MS_COUNT, QSV_MS_COUNT, &ulNow, sizeof(ulNow));
    return ulNow;
}

bool SDL_WaitSemaphoreTimeoutNS(SDL_Semaphore *sem, Sint64 timeoutNS)
{
    ULONG ulRC;
    ULONG ulStart = 0;
    ULONG ulTimeoutMS;
    bool got;

    if (!sem) {
        return true;
    }

    if (timeoutNS < 0) {
        ulTimeoutMS = SEM_INDEFINITE_WAIT;
    } else {
        // round up so a non-zero timeout never becomes a zero (try) wait
        const Uint64 ms = ((Uint64)timeoutNS + SDL_NS_PER_MS - 1) / SDL_NS_PER_MS;
        ulTimeoutMS = (ms >= 0xFFFFFFFEull) ? 0xFFFFFFFEul : (ULONG)ms;
        ulStart = GetMsCount();
    }

    for (;;) {
        ulRC = DosRequestMutexSem(sem->hMtx, SEM_INDEFINITE_WAIT);
        if (ulRC != NO_ERROR) {
            return SDL_SetError("DosRequestMutexSem() failed, rc = %u", (unsigned)ulRC);
        }
        got = (sem->cPost != 0);
        if (got) {
            sem->cPost--;
        }
        DosReleaseMutexSem(sem->hMtx);

        if (got) {
            return true;
        }
        if (timeoutNS == 0) {
            return false;
        }

        if (timeoutNS < 0) {
            ulRC = DosWaitEventSem(sem->hEv, SEM_INDEFINITE_WAIT);
        } else {
            const ULONG ulElapsed = GetMsCount() - ulStart;
            if (ulElapsed >= ulTimeoutMS) {
                return false;
            }
            ulRC = DosWaitEventSem(sem->hEv, ulTimeoutMS - ulElapsed);
        }

        if (ulRC == ERROR_TIMEOUT) {
            return false;
        }
        if (ulRC != NO_ERROR) {
            return SDL_SetError("DosWaitEventSem() failed, rc = %u", (unsigned)ulRC);
        }
    }
}

Uint32 SDL_GetSemaphoreValue(SDL_Semaphore *sem)
{
    Uint32 value = 0;

    if (sem && DosRequestMutexSem(sem->hMtx, SEM_INDEFINITE_WAIT) == NO_ERROR) {
        value = (Uint32)sem->cPost;
        DosReleaseMutexSem(sem->hMtx);
    }
    return value;
}

void SDL_SignalSemaphore(SDL_Semaphore *sem)
{
    ULONG ulRC;

    if (!sem) {
        return;
    }
    if (DosRequestMutexSem(sem->hMtx, SEM_INDEFINITE_WAIT) != NO_ERROR) {
        return;
    }
    sem->cPost++;
    ulRC = DosPostEventSem(sem->hEv);
    if (ulRC != NO_ERROR && ulRC != ERROR_ALREADY_POSTED) {
        debug_os2("DosPostEventSem() failed, rc = %u", (unsigned)ulRC);
    }
    DosReleaseMutexSem(sem->hMtx);
}

#endif // SDL_THREAD_OS2
