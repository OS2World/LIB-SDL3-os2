/* Phase 1 video smoke test: window + software surface + events. */
#include <stdio.h>
#include <stdlib.h>
#include <SDL3/SDL.h>

int main(int argc, char **argv)
{
    SDL_Window *win;
    SDL_Surface *surf;
    SDL_Event ev;
    Uint64 t0, now;
    int frame = 0, nev = 0, resized = 0, titled = 0;
    int secs = argc > 1 ? atoi(argv[1]) : 8;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!SDL_Init(SDL_INIT_VIDEO)) { printf("SDL_Init failed: %s\n", SDL_GetError()); return 1; }
    printf("video driver: %s\n", SDL_GetCurrentVideoDriver());
    {
        SDL_DisplayID id = SDL_GetPrimaryDisplay();
        const SDL_DisplayMode *m = SDL_GetDesktopDisplayMode(id);
        printf("display %u: %dx%d fmt=%s\n", (unsigned)id, m->w, m->h, SDL_GetPixelFormatName(m->format));
    }
    win = SDL_CreateWindow("SDL3 OS/2 t1", 320, 200, SDL_WINDOW_RESIZABLE);
    if (!win) { printf("CreateWindow failed: %s\n", SDL_GetError()); return 2; }
    { int x, y, w, h; SDL_GetWindowPosition(win, &x, &y); SDL_GetWindowSize(win, &w, &h);
      printf("window at %d,%d size %dx%d\n", x, y, w, h); }
    t0 = SDL_GetTicks();
    for (;;) {
        int x, y;
        now = SDL_GetTicks();
        if (now - t0 > (Uint64)secs * 1000) break;
        while (SDL_PollEvent(&ev)) {
            nev++;
            switch (ev.type) {
            case SDL_EVENT_QUIT: printf("QUIT\n"); goto done;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED: printf("CLOSE_REQUESTED\n"); goto done;
            case SDL_EVENT_WINDOW_RESIZED: printf("RESIZED %d x %d\n", ev.window.data1, ev.window.data2); break;
            case SDL_EVENT_WINDOW_MOVED: printf("MOVED %d,%d\n", ev.window.data1, ev.window.data2); break;
            case SDL_EVENT_WINDOW_SHOWN: printf("SHOWN\n"); break;
            case SDL_EVENT_WINDOW_FOCUS_GAINED: printf("FOCUS_GAINED\n"); break;
            case SDL_EVENT_WINDOW_FOCUS_LOST: printf("FOCUS_LOST\n"); break;
            case SDL_EVENT_KEY_DOWN: printf("KEY_DOWN scancode=%d key=%s\n", ev.key.scancode, SDL_GetKeyName(ev.key.key)); break;
            case SDL_EVENT_TEXT_INPUT: printf("TEXT '%s'\n", ev.text.text); break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN: printf("MOUSE_DOWN %d at %.0f,%.0f\n", ev.button.button, ev.button.x, ev.button.y); break;
            default: break;
            }
        }
        if (!titled && now - t0 > 2000) { SDL_SetWindowTitle(win, "SDL3 OS/2 t1 - title changed"); titled = 1; printf("title changed\n"); }
        if (!resized && now - t0 > 4000) { SDL_SetWindowSize(win, 480, 300); resized = 1; printf("SetWindowSize 480x300\n"); }
        surf = SDL_GetWindowSurface(win);
        if (!surf) { printf("GetWindowSurface failed: %s\n", SDL_GetError()); return 3; }
        if (frame == 0) printf("surface %dx%d pitch=%d fmt=%s\n", surf->w, surf->h, surf->pitch, SDL_GetPixelFormatName(surf->format));
        for (y = 0; y < surf->h; y++) {
            Uint8 *row = (Uint8 *)surf->pixels + y * surf->pitch;
            for (x = 0; x < surf->w; x++) {
                Uint8 r = (Uint8)(x * 255 / surf->w), g = (Uint8)(y * 255 / surf->h), b = (Uint8)(frame * 4);
                Uint32 c = SDL_MapSurfaceRGB(surf, r, g, b);
                if (SDL_BYTESPERPIXEL(surf->format) == 4) ((Uint32 *)row)[x] = c;
                else if (SDL_BYTESPERPIXEL(surf->format) == 2) ((Uint16 *)row)[x] = (Uint16)c;
            }
        }
        { SDL_Rect r = { (frame * 3) % (surf->w - 20), surf->h / 2 - 10, 20, 20 };
          SDL_FillSurfaceRect(surf, &r, SDL_MapSurfaceRGB(surf, 255, 255, 255)); }
        if (!SDL_UpdateWindowSurface(win)) { printf("UpdateWindowSurface failed: %s\n", SDL_GetError()); return 4; }
        frame++;
        SDL_Delay(16);
    }
done:
    printf("frames=%d events=%d\n", frame, nev);
    SDL_DestroyWindow(win);
    SDL_Quit();
    printf("RESULT: ALL OK\n");
    return 0;
}
