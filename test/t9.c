/* t9: timer.  The correction for lost 8254 rounds with simulated values, then the real clock. */
#include <stdio.h>
#include <stdlib.h>
#include <SDL3/SDL.h>
#include "../sdl3/src/timer/os2/SDL_os2timerfix.h"

#define FREQ 1193182u

static int fails;
static void check(int ok, const char *s) { printf("  %s %s\n", ok ? "ok  " : "FAIL", s); fails += !ok; }

/* 2000 reads, 5 ms apart; the coarse count moves in steps; some rounds of the fine counter are lost */
static void simulate(Uint32 step, int lose_every, Uint32 ms_start, const char *what)
{
    OS2_TimerFix fix;
    const Uint64 start = 123456789;
    Uint64 prev, lost = 0, v = 0, ms = 0;
    Sint64 worst = 0;
    int i, back = 0;

    OS2_TimerFixInit(&fix, FREQ, start, ms_start);
    prev = start;
    for (i = 1; i <= 2000; i++) {
        const Uint64 real = start + (Uint64)i * 5 * FREQ / 1000;
        ms = (Uint64)i * 5;
        if (lose_every && i % lose_every == 0) lost += OS2_TIMER_ROUND;
        v = OS2_TimerFixRead(&fix, real - lost, ms_start + (Uint32)(ms - ms % step));
        if (v < prev) back++;
        prev = v;
        if (llabs((Sint64)(v - real)) > llabs(worst)) worst = (Sint64)(v - real);
    }
    printf("       %s: worst error %d ms, end error %d ms\n", what, (int)(worst * 1000 / (Sint64)FREQ),
           (int)((Sint64)(v - (start + ms * FREQ / 1000)) * 1000 / (Sint64)FREQ));
    check(!back, "never goes back");
    check(llabs(worst) <= (Sint64)(100 * (Uint64)FREQ / 1000), "never more than 100 ms off");
    if (!lose_every) check(fix.lost == 0, "nothing added when nothing is lost");
}

int main(void)
{
    Uint64 p0, t0, prev, now;
    int i, back = 0;

    simulate(1, 0, 1000, "exact ms, nothing lost");
    simulate(32, 0, 1000, "32 ms steps, nothing lost");
    simulate(32, 100, 1000, "32 ms steps, a round lost every 0.5 s");
    simulate(32, 100, 0xFFFFF000u, "the same across the ms wrap");

    p0 = SDL_GetPerformanceCounter(); t0 = SDL_GetTicks(); prev = p0;
    for (i = 0; i < 400; i++) {
        SDL_Delay(10);
        now = SDL_GetPerformanceCounter();
        if (now < prev) back++;
        prev = now;
    }
    now = SDL_GetTicks() - t0;
    printf("       400 x SDL_Delay(10) took %d ms by ticks, %d ms by the counter\n", (int)now,
           (int)((prev - p0) * 1000 / SDL_GetPerformanceFrequency()));
    check(!back, "counter never goes back");
    check(now >= 4000 && now < 20000, "plausible duration");
    printf("RESULT: %s (%d failures)\n", fails ? "FAIL" : "ALL OK", fails);
    return fails != 0;
}
