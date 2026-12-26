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

// An implementation of mutexes for OS/2 (DosMutexSem is recursive).

#include "../../core/os2/SDL_os2.h"

#define INCL_DOSSEMAPHORES
#define INCL_DOSERRORS
#include <os2.h>

struct SDL_Mutex
{
    HMTX handle;
};

SDL_Mutex *SDL_CreateMutex(void)
{
    SDL_Mutex *mutex = (SDL_Mutex *)SDL_calloc(1, sizeof(*mutex));
    ULONG ulRC;

    if (!mutex) {
        return NULL;
    }
    ulRC = DosCreateMutexSem(NULL, &mutex->handle, 0, FALSE);
    if (ulRC != NO_ERROR) {
        SDL_SetError("DosCreateMutexSem() failed, rc = %u", (unsigned)ulRC);
        SDL_free(mutex);
        return NULL;
    }
    return mutex;
}

void SDL_DestroyMutex(SDL_Mutex *mutex)
{
    if (mutex) {
        DosCloseMutexSem(mutex->handle);
        SDL_free(mutex);
    }
}

void SDL_LockMutex(SDL_Mutex *mutex) SDL_NO_THREAD_SAFETY_ANALYSIS
{
    if (mutex) {
        const ULONG ulRC = DosRequestMutexSem(mutex->handle, SEM_INDEFINITE_WAIT);
        if (ulRC != NO_ERROR) {
            debug_os2("DosRequestMutexSem() failed, rc = %u", (unsigned)ulRC);
        }
    }
}

bool SDL_TryLockMutex(SDL_Mutex *mutex)
{
    if (mutex) {
        return DosRequestMutexSem(mutex->handle, SEM_IMMEDIATE_RETURN) == NO_ERROR;
    }
    return true;
}

void SDL_UnlockMutex(SDL_Mutex *mutex) SDL_NO_THREAD_SAFETY_ANALYSIS
{
    if (mutex) {
        const ULONG ulRC = DosReleaseMutexSem(mutex->handle);
        if (ulRC != NO_ERROR) {
            debug_os2("DosReleaseMutexSem() failed, rc = %u", (unsigned)ulRC);
        }
    }
}

#endif // SDL_THREAD_OS2
