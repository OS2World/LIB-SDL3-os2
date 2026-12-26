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

// Thread management routines for SDL (OS/2). Based on the SDL2 OS/2 port.

#include "../SDL_thread_c.h"
#include "../SDL_systhread.h"
#include "../../core/os2/SDL_os2.h"

#define INCL_DOSPROCESS
#define INCL_DOSERRORS
#include <os2.h>
#include <process.h>

static void RunThread(void *data)
{
    SDL_Thread *thread = (SDL_Thread *)data;
    SDL_RunThread(thread);
    // _endthread() is called implicitly when the function returns
}

bool SDL_SYS_CreateThread(SDL_Thread *thread,
                          SDL_FunctionPointer pfnBeginThread,
                          SDL_FunctionPointer pfnEndThread)
{
    (void)pfnBeginThread;
    (void)pfnEndThread;

    if (thread->stacksize == 0) {
        thread->stacksize = 1024 * 1024;
    }

    thread->handle = (SYS_ThreadHandle)_beginthread(RunThread, NULL, (unsigned)thread->stacksize, thread);
    if (thread->handle == -1) {
        return SDL_SetError("Not enough resources to create thread");
    }
    return true;
}

void SDL_SYS_SetupThread(const char *name)
{
    (void)name; // OS/2 threads have no names
}

SDL_ThreadID SDL_GetCurrentThreadID(void)
{
    PTIB tib;
    PPIB pib;

    DosGetInfoBlocks(&tib, &pib);
    return (SDL_ThreadID)tib->tib_ptib2->tib2_ultid;
}

bool SDL_SYS_SetThreadPriority(SDL_ThreadPriority priority)
{
    ULONG ulRC;
    ULONG ulClass;
    LONG lDelta = 0;

    switch (priority) {
    case SDL_THREAD_PRIORITY_LOW:
        ulClass = PRTYC_IDLETIME;
        break;
    case SDL_THREAD_PRIORITY_HIGH:
        ulClass = PRTYC_REGULAR;
        lDelta = PRTYD_MAXIMUM;
        break;
    case SDL_THREAD_PRIORITY_TIME_CRITICAL:
        ulClass = PRTYC_TIMECRITICAL;
        break;
    default:
        ulClass = PRTYC_REGULAR;
        break;
    }

    ulRC = DosSetPriority(PRTYS_THREAD, ulClass, lDelta, 0);
    if (ulRC != NO_ERROR) {
        return SDL_SetError("DosSetPriority() failed, rc = %u", (unsigned)ulRC);
    }
    return true;
}

void SDL_SYS_WaitThread(SDL_Thread *thread)
{
    TID tid = (TID)thread->handle;
    ULONG ulRC = DosWaitThread(&tid, DCWW_WAIT);

    if (ulRC != NO_ERROR && ulRC != ERROR_INVALID_THREADID) {
        debug_os2("DosWaitThread() failed, rc = %u", (unsigned)ulRC);
    }
}

void SDL_SYS_DetachThread(SDL_Thread *thread)
{
    (void)thread; // nothing to release
}

#endif // SDL_THREAD_OS2
