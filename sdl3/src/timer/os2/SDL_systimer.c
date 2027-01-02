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

#ifdef SDL_TIMER_OS2

// OS/2 timer: DosTmrQueryTime() high-resolution counter, with a QSV_MS_COUNT fallback.
// Based on the SDL2 OS/2 port.

#include "../../core/os2/SDL_os2.h"

#define INCL_DOSERRORS
#define INCL_DOSMISC
#define INCL_DOSPROFILE
#define INCL_DOSSEMAPHORES
#define INCL_DOSDATETIME
#define INCL_DOSPROCESS
#include <os2.h>

#include "SDL_os2timerfix.h"

static bool timer_init_done = false;
static ULONG ulTmrFreq = 0; // 0 = high-resolution timer not available
static Uint64 ui64MsBase = 0; // millisecond fallback: extended 64-bit count
static ULONG ulMsLast = 0;

// see SDL_os2timerfix.h
static OS2_TimerFix timerfix;
static SDL_SpinLock timerlock = 0;

static void InitTimer(void)
{
    ULONG ulRC;
    QWORD qwNow;

    if (timer_init_done) {
        return;
    }
    timer_init_done = true;

    ulRC = DosTmrQueryFreq(&ulTmrFreq);
    if (ulRC == NO_ERROR && ulTmrFreq != 0 && DosTmrQueryTime(&qwNow) == NO_ERROR) {
        ULONG ulMs = 0;

        DosQuerySysInfo(QSV_MS_COUNT, QSV_MS_COUNT, &ulMs, sizeof(ulMs));
        OS2_TimerFixInit(&timerfix, ulTmrFreq, ((Uint64)qwNow.ulHi << 32) | qwNow.ulLo, ulMs);
        return;
    }
    debug_os2("high-resolution timer not available, rc = %u", (unsigned)ulRC);
    ulTmrFreq = 0;
}

static Uint64 GetMsCounter(void)
{
    // QSV_MS_COUNT is 32-bit and wraps every ~49 days: extend it to 64 bits.
    ULONG ulNow = 0;

    DosQuerySysInfo(QSV_MS_COUNT, QSV_MS_COUNT, &ulNow, sizeof(ulNow));
    if (ulNow < ulMsLast) {
        ui64MsBase += 0x100000000ull;
    }
    ulMsLast = ulNow;
    return ui64MsBase + ulNow;
}

Uint64 SDL_GetPerformanceCounter(void)
{
    QWORD qwNow;

    InitTimer();
    if (ulTmrFreq != 0) {
        Uint64 result = 0;
        bool ok;

        SDL_LockSpinlock(&timerlock);   // the correction has a state
        ok = (DosTmrQueryTime(&qwNow) == NO_ERROR);
        if (ok) {
            ULONG ulMs = 0;

            DosQuerySysInfo(QSV_MS_COUNT, QSV_MS_COUNT, &ulMs, sizeof(ulMs));
            result = OS2_TimerFixRead(&timerfix, ((Uint64)qwNow.ulHi << 32) | qwNow.ulLo, ulMs);
        }
        SDL_UnlockSpinlock(&timerlock);
        if (ok) {
            return result;
        }
    }
    return GetMsCounter();
}

Uint64 SDL_GetPerformanceFrequency(void)
{
    InitTimer();
    return (ulTmrFreq != 0) ? (Uint64)ulTmrFreq : 1000;
}

void SDL_SYS_DelayNS(Uint64 ns)
{
    // DosSleep() has ~1 ms granularity (more in practice); round up.
    Uint64 ms = (ns + SDL_NS_PER_MS - 1) / SDL_NS_PER_MS;

    if (ms > 0x7FFFFFFFull) {
        ms = 0x7FFFFFFFull;
    }
    DosSleep((ULONG)ms);
}

#endif // SDL_TIMER_OS2
