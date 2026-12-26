/* Phase 2 test: renderer (software), keyboard/text/mouse events, relative mode, grab, min/max size.
 * Keys: r = toggle relative mouse, g = toggle grab, f = fullscreen toggle, m = message box, ESC = quit. */
#include <stdio.h>
#include <stdlib.h>
#include <SDL3/SDL.h>

int main(int argc, char **argv)
{
    SDL_Window *win;
    SDL_Renderer *ren;
    SDL_Texture *tex;
    SDL_Surface *s;
    SDL_Event ev;
    Uint64 t0;
    int secs = argc > 1 ? atoi(argv[1]) : 10, frame = 0, rel = 0, grab = 0, full = 0;
    float mx = 0, my = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!SDL_Init(SDL_INIT_VIDEO)) { printf("SDL_Init failed: %s\n", SDL_GetError()); return 1; }
    win = SDL_CreateWindow("SDL3 OS/2 t2", 400, 300, SDL_WINDOW_RESIZABLE);
    if (!win) { printf("CreateWindow failed: %s\n", SDL_GetError()); return 2; }
    SDL_StartTextInput(win);
    printf("flags after create: %llx\n", (unsigned long long)SDL_GetWindowFlags(win));
#define SZ(tag) { int w_, h_; SDL_GetWindowSize(win, &w_, &h_); printf("%s: size %dx%d\n", tag, w_, h_); }
    SZ("after create");
    SDL_SetWindowMinimumSize(win, 200, 150);
    SZ("after min");
    SDL_SetWindowMaximumSize(win, 800, 600);
    SZ("after max");
    ren = SDL_CreateRenderer(win, NULL);
    if (!ren) { printf("CreateRenderer failed: %s\n", SDL_GetError()); return 3; }
    printf("renderer: %s\n", SDL_GetRendererName(ren));
    s = SDL_CreateSurface(64, 64, SDL_PIXELFORMAT_ARGB8888);
    SDL_FillSurfaceRect(s, NULL, SDL_MapSurfaceRGBA(s, 255, 128, 0, 255));
    { SDL_Rect r = { 16, 16, 32, 32 }; SDL_FillSurfaceRect(s, &r, SDL_MapSurfaceRGBA(s, 0, 0, 255, 128)); }
    tex = SDL_CreateTextureFromSurface(ren, s);
    SDL_DestroySurface(s);
    t0 = SDL_GetTicks();
    while (SDL_GetTicks() - t0 < (Uint64)secs * 1000) {
        while (SDL_PollEvent(&ev)) {
            switch (ev.type) {
            case SDL_EVENT_QUIT: case SDL_EVENT_WINDOW_CLOSE_REQUESTED: printf("CLOSE\n"); goto done;
            case SDL_EVENT_WINDOW_RESIZED: printf("RESIZED %d x %d\n", ev.window.data1, ev.window.data2); break;
            case SDL_EVENT_WINDOW_FOCUS_GAINED: printf("FOCUS_GAINED\n"); break;
            case SDL_EVENT_WINDOW_FOCUS_LOST: printf("FOCUS_LOST\n"); break;
            case SDL_EVENT_WINDOW_MOUSE_ENTER: printf("MOUSE_ENTER\n"); break;
            case SDL_EVENT_KEY_DOWN:
                printf("KEY_DOWN scancode=%d key=%s mod=%x\n", ev.key.scancode, SDL_GetKeyName(ev.key.key), ev.key.mod);
                if (ev.key.key == SDLK_ESCAPE) goto done;
                if (ev.key.key == SDLK_R) { rel = !rel; SDL_SetWindowRelativeMouseMode(win, rel); printf("relative=%d\n", rel); }
                if (ev.key.key == SDLK_G) { grab = !grab; SDL_SetWindowMouseGrab(win, grab); printf("grab=%d\n", grab); }
                if (ev.key.key == SDLK_F) { full = !full; printf("fullscreen=%d -> %d\n", full, SDL_SetWindowFullscreen(win, full)); }
                if (ev.key.key == SDLK_M) { const SDL_MessageBoxButtonData b[2] = {{SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT,1,"OK"},{SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT,2,"Cancel"}};
                    SDL_MessageBoxData d = { SDL_MESSAGEBOX_INFORMATION, win, "SDL3 OS/2", "Message box test", 2, b, NULL }; int id = -1;
                    { bool r = SDL_ShowMessageBox(&d, &id); printf("messagebox -> %d id=%d\n", r, id); } }
                break;
            case SDL_EVENT_KEY_UP: printf("KEY_UP scancode=%d\n", ev.key.scancode); break;
            case SDL_EVENT_TEXT_INPUT: printf("TEXT '%s'\n", ev.text.text); break;
            case SDL_EVENT_MOUSE_MOTION: mx = ev.motion.x; my = ev.motion.y;
                if (rel || ev.motion.xrel > 40) printf("MOTION abs=%.0f,%.0f rel=%.0f,%.0f\n", ev.motion.x, ev.motion.y, ev.motion.xrel, ev.motion.yrel); break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN: printf("BUTTON_DOWN %d at %.0f,%.0f\n", ev.button.button, ev.button.x, ev.button.y); break;
            case SDL_EVENT_MOUSE_BUTTON_UP: printf("BUTTON_UP %d\n", ev.button.button); break;
            default: break;
            }
        }
        SDL_SetRenderDrawColor(ren, 20, 20, 60, 255);
        SDL_RenderClear(ren);
        SDL_SetRenderDrawColor(ren, 0, 200, 0, 255);
        { SDL_FRect r = { 10 + (frame % 100), 10, 50, 30 }; SDL_RenderFillRect(ren, &r); }
        { SDL_FRect d = { mx - 32, my - 32, 64, 64 }; SDL_RenderTexture(ren, tex, NULL, &d); }
        SDL_RenderPresent(ren);
        frame++;
        SDL_Delay(16);
    }
done:
    printf("frames=%d\n", frame);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    printf("RESULT: ALL OK\n");
    return 0;
}
