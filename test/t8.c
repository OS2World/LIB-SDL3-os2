/* t8: SDL_RestoreWindow must bring the window back to the front. */
#include <stdio.h>
#include <string.h>
#define INCL_WIN
#include <os2.h>
#include <SDL3/SDL.h>

static void pump(void)
{
    SDL_Event e; Uint64 end = SDL_GetTicks() + 700;
    do { while (SDL_PollEvent(&e)) {} SDL_Delay(20); } while (SDL_GetTicks() < end);
}

static HWND frame(SDL_Window *w)
{
    return (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(w), "SDL.window.os2.hwndframe", NULL);
}

/* the title bar text of the topmost of the two windows of this test */
static int on_top(const char *title)
{
    HENUM e = WinBeginEnumWindows(HWND_DESKTOP);
    HWND h; char s[64]; int result = 0;

    while ((h = WinGetNextWindow(e)) != NULLHANDLE) {
        HWND bar = WinWindowFromID(h, FID_TITLEBAR);
        s[0] = 0;
        if (bar) WinQueryWindowText(bar, sizeof(s), s);
        if (!strncmp(s, "t8 ", 3)) { result = !strcmp(s, title); break; }
    }
    WinEndEnumWindows(e);
    return result;
}

static int fails;
static void check(int ok, const char *s) { printf("  %s %s\n", ok ? "ok  " : "FAIL", s); fails += !ok; fflush(stdout); }

int main(void)
{
    SDL_Window *a, *b;

    SDL_Init(SDL_INIT_VIDEO);
    a = SDL_CreateWindow("t8 a", 200, 150, 0);
    pump();
    b = SDL_CreateWindow("t8 b", 200, 150, 0);
    pump();
    check(on_top("t8 b"), "the newer window is on top");
    SDL_MinimizeWindow(a); pump();
    SDL_RaiseWindow(b); pump();
    SDL_RestoreWindow(a); pump();
    check(!(SDL_GetWindowFlags(a) & SDL_WINDOW_MINIMIZED), "restored from minimized");
    check(on_top("t8 a"), "restored window is on top");
    SDL_MaximizeWindow(a); pump();
    SDL_RaiseWindow(b); pump();
    check(on_top("t8 b"), "raise puts the other one on top");
    SDL_RestoreWindow(a); pump();
    check(on_top("t8 a"), "restore from maximized puts it on top");
    SDL_Quit();
    printf("RESULT: %s (%d failures)\n", fails ? "FAIL" : "ALL OK", fails);
    return fails != 0;
}
