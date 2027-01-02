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
#ifndef SDL_os2timerfix_h_
#define SDL_os2timerfix_h_

/* DosTmrQueryTime() counts the rounds of the 8254 timer (65536 ticks, 55 ms) and
 * loses some of them on some machines: a 50 ms delay then measures as 10 ms.
 * QSV_MS_COUNT is coarse but does not lose time.  Keep the fine counter and add
 * the rounds it is behind by.  The coarse count moves in steps of up to about
 * 32 ms, so only a lag of more than 3/4 of a round is taken as a lost one. */
#define OS2_TIMER_ROUND 65536

typedef struct OS2_TimerFix
{
    Uint32 freq;
    Uint64 start;       // fine counter at the start
    Uint32 last_ms;     // coarse count at the last read
    Uint64 ms;          // coarse milliseconds since the start
    Uint64 lost;        // ticks of the lost rounds
    Uint64 result;      // last value returned: never go back
} OS2_TimerFix;

static void OS2_TimerFixInit(OS2_TimerFix *fix, Uint32 freq, Uint64 counter, Uint32 ms)
{
    fix->freq = freq;
    fix->start = counter;
    fix->last_ms = ms;
    fix->ms = 0;
    fix->lost = 0;
    fix->result = counter;
}

static Uint64 OS2_TimerFixRead(OS2_TimerFix *fix, Uint64 counter, Uint32 ms)
{
    Uint64 expected, value;

    fix->ms += (Uint32)(ms - fix->last_ms);     // right across the 49 day wrap
    fix->last_ms = ms;
    value = counter + fix->lost;

    // Only the 8254 has these rounds.
    if (fix->freq > 1190000 && fix->freq < 1196000) {
        expected = fix->start + fix->ms * fix->freq / 1000;
        if (expected > value + OS2_TIMER_ROUND * 3 / 4) {
            const Uint64 rounds = (expected - value + OS2_TIMER_ROUND / 2) / OS2_TIMER_ROUND;

            fix->lost += rounds * OS2_TIMER_ROUND;
            value += rounds * OS2_TIMER_ROUND;
        }
    }

    if (value < fix->result) {
        value = fix->result;
    }
    fix->result = value;
    return value;
}

#endif // SDL_os2timerfix_h_
