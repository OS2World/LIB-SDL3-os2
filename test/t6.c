/* t6: SDL calls must leave the x87 control word as the application had it. */
#include <stdio.h>
#include <float.h>
#include <SDL3/SDL.h>

static unsigned base;
static int fails;

static void check(const char *s)
{
    unsigned cw = _control87(0, 0);
    printf("  %s cw=%04x %s\n", cw == base ? "ok  " : "FAIL", cw, s);
    fflush(stdout);
    if (cw != base) { fails++; _control87(base, 0xFFFF); }
}

#define STEP(x) do { x; check(#x); } while (0)

static int SDLCALL worker(void *arg)
{
    unsigned before = _control87(0, 0);
    SDL_Delay(10);
    printf("  thread cw at entry %04x, after SDL_Delay %04x\n", before, _control87(0, 0));
    return 0;
}

int main(void)
{
    SDL_Window *w, *w2; SDL_Renderer *r; SDL_Event e; SDL_AudioStream *a;
    volatile double zero = 0.0, q;
    int n, i;

    base = _control87(0, 0);
    printf("start cw=%04x\n", base);

    STEP(SDL_Init(0));
    STEP(SDL_InitSubSystem(SDL_INIT_AUDIO));
    STEP(a = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL, NULL, NULL));
    STEP(SDL_ResumeAudioStreamDevice(a));
    STEP(SDL_Delay(200));
    STEP(SDL_DestroyAudioStream(a));
    STEP(SDL_QuitSubSystem(SDL_INIT_AUDIO));
    STEP(SDL_InitSubSystem(SDL_INIT_JOYSTICK | SDL_INIT_GAMEPAD));
    STEP(SDL_GetJoysticks(&n));
    STEP(SDL_QuitSubSystem(SDL_INIT_JOYSTICK | SDL_INIT_GAMEPAD));
    STEP(SDL_InitSubSystem(SDL_INIT_VIDEO));
    STEP(w = SDL_CreateWindow("t6", 320, 200, 0));
    STEP(for (i = 0; i < 20; i++) { while (SDL_PollEvent(&e)) {} SDL_Delay(10); });
    STEP(SDL_GetWindowSurface(w));
    STEP(SDL_UpdateWindowSurface(w));
    STEP(SDL_SetWindowTitle(w, "t6 b"));
    STEP(SDL_SetWindowSize(w, 400, 300));
    STEP(SDL_SetWindowPosition(w, 50, 50));
    STEP(SDL_SetWindowFullscreen(w, true); SDL_SyncWindow(w));
    STEP(SDL_SetWindowFullscreen(w, false); SDL_SyncWindow(w));
    STEP(SDL_HideCursor(); SDL_ShowCursor());
    STEP(SDL_SetClipboardText("t6"));
    STEP(SDL_free(SDL_GetClipboardText()));
    STEP(w2 = SDL_CreateWindow("t6 r", 200, 100, 0));
    STEP(r = SDL_CreateRenderer(w2, NULL));
    STEP(SDL_RenderClear(r); SDL_RenderPresent(r));
    STEP(SDL_DestroyRenderer(r); SDL_DestroyWindow(w2));
    STEP(SDL_DestroyWindow(w));
    STEP(SDL_WaitThread(SDL_CreateThread(worker, "w", NULL), NULL));
    STEP(SDL_Quit());

    _control87(RC_CHOP, MCW_RC);            /* the application's own setting */
    base = _control87(0, 0);
    printf("application setting cw=%04x\n", base);
    STEP(SDL_InitSubSystem(SDL_INIT_VIDEO));
    STEP(w = SDL_CreateWindow("t6 again", 320, 200, 0));
    STEP(SDL_DestroyWindow(w));
    STEP(SDL_Quit());

    q = zero / zero;   /* must not trap */
    printf("0/0 = %f\n", (double)q);
    printf("RESULT: %s (%d failures)\n", fails ? "FAIL" : "ALL OK", fails);
    return fails != 0;
}
