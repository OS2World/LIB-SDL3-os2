/* Fullscreen transitions: surface size, restored position, moving while fullscreen. */
#define INCL_WIN
#include <os2.h>
#include <stdio.h>
#include <SDL3/SDL.h>

static int fails;
static SDL_Window *win;

#define CHECK(c, ...) do { int ok_ = (c); if (!ok_) fails++; printf(ok_ ? "  ok   " : "  FAIL "); printf(__VA_ARGS__); printf("\n"); } while (0)

static void pump(void)
{
    SDL_Event ev;
    Uint64 t0 = SDL_GetTicks();
    while (SDL_GetTicks() - t0 < 700) {
        while (SDL_PollEvent(&ev)) {}
        SDL_Delay(10);
    }
}

/* What PM really shows: client rectangle in SDL coordinates, and whether the frame top is on screen. */
static void expect(const char *what, int x, int y, int w, int h, int titled)
{
    SDL_PropertiesID p = SDL_GetWindowProperties(win);
    HWND hwnd = (HWND)SDL_GetPointerProperty(p, "SDL.window.os2.hwnd", NULL);
    HWND frame = (HWND)SDL_GetPointerProperty(p, "SDL.window.os2.hwndFrame", NULL);
    int dh = WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN);
    POINTL pt = { 0, 0 };
    RECTL rc;
    SWP swp;
    SDL_Surface *s;
    int sw, sh, sx, sy, cx, cy;

    pump();
    WinQueryWindowRect(hwnd, &rc);
    WinMapWindowPoints(hwnd, HWND_DESKTOP, &pt, 1);
    WinQueryWindowPos(frame, &swp);
    cx = pt.x; cy = dh - (pt.y + rc.yTop);
    SDL_GetWindowSize(win, &sw, &sh);
    SDL_GetWindowPosition(win, &sx, &sy);
    s = SDL_GetWindowSurface(win);
    if (s) { SDL_FillSurfaceRect(s, NULL, SDL_MapSurfaceRGB(s, 30, 90, 160)); SDL_UpdateWindowSurface(win); }
    printf("%s: PM client %d,%d %ldx%ld  SDL %d,%d %dx%d  surface %dx%d  frame top %ld\n", what,
           cx, cy, rc.xRight, rc.yTop, sx, sy, sw, sh, s ? s->w : 0, s ? s->h : 0, (long)(swp.y + swp.cy));
    CHECK(rc.xRight == w && rc.yTop == h, "%s: client size %dx%d", what, w, h);
    CHECK(sw == w && sh == h && s && s->w == w && s->h == h, "%s: SDL size and surface %dx%d", what, w, h);
    CHECK(cx == x && cy == y && sx == x && sy == y, "%s: position %d,%d", what, x, y);
    if (titled) CHECK(swp.y + swp.cy <= dh, "%s: title bar on screen", what);
}

static void run(bool start_fullscreen)
{
    SDL_PropertiesID props = SDL_CreateProperties();
    int dw = WinQuerySysValue(HWND_DESKTOP, SV_CXSCREEN), dh = WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN);
    int x = (dw - 640) / 2, y = (dh - 480) / 2;

    printf("== %s\n", start_fullscreen ? "starts fullscreen" : "starts windowed");
    SDL_SetStringProperty(props, SDL_PROP_WINDOW_CREATE_TITLE_STRING, "t5");
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_X_NUMBER, SDL_WINDOWPOS_CENTERED);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_Y_NUMBER, SDL_WINDOWPOS_CENTERED);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, 640);
    SDL_SetNumberProperty(props, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER, 480);
    SDL_SetBooleanProperty(props, SDL_PROP_WINDOW_CREATE_FULLSCREEN_BOOLEAN, start_fullscreen);
    win = SDL_CreateWindowWithProperties(props);
    SDL_DestroyProperties(props);
    CHECK(win != NULL, "create");
    if (!win) return;
    if (!start_fullscreen) {
        expect("windowed", x, y, 640, 480, 1);
        SDL_SetWindowFullscreen(win, true);
    }
    expect("fullscreen", 0, 0, dw, dh, 0);
    SDL_SetWindowFullscreen(win, false);
    expect("left fullscreen", x, y, 640, 480, 1);
    SDL_SetWindowFullscreen(win, true);
    expect("fullscreen again", 0, 0, dw, dh, 0);
    SDL_SetWindowPosition(win, 100, 80);
    expect("moved while fullscreen", 0, 0, dw, dh, 0);
    SDL_SetWindowFullscreen(win, false);
    expect("left, at new position", 100, 80, 640, 480, 1);
    SDL_SetWindowSize(win, 500, 300);
    expect("resized", 100, 80, 500, 300, 1);
    SDL_SetWindowPosition(win, 150, 120);
    expect("moved", 150, 120, 500, 300, 1);
    SDL_MinimizeWindow(win);
    pump();
    SDL_RestoreWindow(win);
    expect("minimized and restored", 150, 120, 500, 300, 1);
    SDL_HideWindow(win);
    pump();
    SDL_SetWindowSize(win, 400, 320);
    pump();
    SDL_ShowWindow(win);
    expect("resized while hidden", 150, 120, 400, 320, 1);
    SDL_DestroyWindow(win);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (!SDL_Init(SDL_INIT_VIDEO)) { printf("SDL_Init: %s\n", SDL_GetError()); return 1; }
    run(true);
    run(false);
    SDL_Quit();
    printf("RESULT: %s (%d failures)\n", fails ? "FAIL" : "ALL OK", fails);
    return 0;
}
