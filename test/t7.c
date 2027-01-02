/* t7: OpenGL through OSMesa8.dll.  "t7 hold" leaves the last picture up for a screenshot. */
#include <stdio.h>
#include <string.h>
#include <float.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

static int fails;
static unsigned base;

static void check(bool ok, const char *s)
{
    unsigned cw = _control87(0, 0);
    printf("  %s %s%s%s\n", ok ? "ok  " : "FAIL", s, ok ? "" : ": ", ok ? "" : SDL_GetError());
    if (!ok) fails++;
    if (cw != base) { printf("  FAIL fpu cw=%04x after %s\n", cw, s); fails++; _control87(base, 0xFFFF); }
    fflush(stdout);
}

static void (APIENTRY *ClearColor)(GLclampf, GLclampf, GLclampf, GLclampf);
static void (APIENTRY *Clear)(GLbitfield);
static void (APIENTRY *Finish)(void);
static void (APIENTRY *Enable)(GLenum);
static void (APIENTRY *Disable)(GLenum);
static void (APIENTRY *Scissor)(GLint, GLint, GLsizei, GLsizei);
static void (APIENTRY *ReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, GLvoid *);
static const GLubyte *(APIENTRY *GetString)(GLenum);
static void (APIENTRY *GetIntegerv)(GLenum, GLint *);

static bool pixel(int x, int y, int r, int g, int b)
{
    unsigned char p[4] = { 1, 2, 3, 4 };
    ReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
    if (p[0] != r || p[1] != g || p[2] != b) printf("       pixel %d,%d = %d %d %d\n", x, y, p[0], p[1], p[2]);
    return p[0] == r && p[1] == g && p[2] == b;
}

/* red picture, green bottom left quarter */
static void picture(SDL_Window *w)
{
    int cx, cy;
    SDL_GetWindowSizeInPixels(w, &cx, &cy);
    Disable(GL_SCISSOR_TEST); ClearColor(1, 0, 0, 1); Clear(GL_COLOR_BUFFER_BIT);
    Enable(GL_SCISSOR_TEST); Scissor(0, 0, cx / 2, cy / 2); ClearColor(0, 1, 0, 1); Clear(GL_COLOR_BUFFER_BIT);
    Disable(GL_SCISSOR_TEST); Finish();
}

static void pump(int ms)
{
    SDL_Event e;
    Uint64 end = SDL_GetTicks() + ms;
    do { while (SDL_PollEvent(&e)) {} SDL_Delay(20); } while (SDL_GetTicks() < end);
}

static void size_step(SDL_Window *w, const char *what)
{
    int cx, cy; GLint vp[4];
    pump(500);
    check(SDL_GL_SwapWindow(w), "swap after size change");
    SDL_GetWindowSizeInPixels(w, &cx, &cy);
    picture(w);
    printf("       %s: %dx%d\n", what, cx, cy);
    check(pixel(cx - 1, cy - 1, 255, 0, 0) && pixel(0, 0, 0, 255, 0), what);
    check(SDL_GL_SwapWindow(w), "swap");
}

int main(int argc, char **argv)
{
    SDL_Window *w, *w2; SDL_GLContext c; SDL_Renderer *r; GLint depth = 0;

    base = _control87(0, 0);
    check(SDL_Init(SDL_INIT_VIDEO), "SDL_Init");

    /* an ordinary window must still get the software renderer */
    w = SDL_CreateWindow("t7 sw", 200, 150, 0);
    r = w ? SDL_CreateRenderer(w, NULL) : NULL;
    check(r && !strcmp(SDL_GetRendererName(r), "software"), "default renderer is software");
    SDL_DestroyRenderer(r); SDL_DestroyWindow(w);

    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    w = SDL_CreateWindow("t7 gl", 320, 240, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    check(w != NULL, "OpenGL window");
    if (!w) goto done;
    c = SDL_GL_CreateContext(w);
    check(c != NULL, "context");
    if (!c) goto done;

#define GET(n) *(void **)&n = (void *)SDL_GL_GetProcAddress("gl" #n)
    GET(ClearColor); GET(Clear); GET(Finish); GET(Enable); GET(Disable); GET(Scissor); GET(ReadPixels);
    GET(GetString); GET(GetIntegerv);
    check(ClearColor && Clear && Finish && Enable && Disable && Scissor && ReadPixels && GetString, "GL functions");
    printf("       renderer: %s\n       version: %s\n", GetString(GL_RENDERER), GetString(GL_VERSION));
    GetIntegerv(GL_DEPTH_BITS, &depth);
    printf("       depth bits: %d\n", (int)depth);

    picture(w);
    check(pixel(319, 239, 255, 0, 0) && pixel(0, 0, 0, 255, 0), "drawing and read back");
    check(SDL_GL_SwapWindow(w), "swap");
    pump(500);
    SDL_SetWindowSize(w, 400, 300); size_step(w, "resized");
    SDL_SetWindowFullscreen(w, true); SDL_SyncWindow(w); size_step(w, "fullscreen");
    SDL_SetWindowFullscreen(w, false); SDL_SyncWindow(w); size_step(w, "windowed again");
    SDL_MinimizeWindow(w); pump(500); check(SDL_GL_SwapWindow(w), "swap while minimized");
    SDL_RestoreWindow(w); size_step(w, "restored");

    w2 = SDL_CreateWindow("t7 second", 160, 120, SDL_WINDOW_OPENGL);
    check(w2 && SDL_GL_MakeCurrent(w2, c), "same context on a second window");
    picture(w2); check(pixel(159, 119, 255, 0, 0), "drawing there"); SDL_GL_SwapWindow(w2);
    SDL_DestroyWindow(w2);      /* while it is current */
    check(SDL_GL_MakeCurrent(w, c), "back to the first window");
    picture(w); check(SDL_GL_SwapWindow(w), "swap");
    if (argc > 1) {                 /* an empty corner of the desktop */
        SDL_SetWindowSize(w, 240, 130); SDL_SetWindowPosition(w, 520, 885); pump(1000);
        SDL_GL_SwapWindow(w); picture(w); SDL_GL_SwapWindow(w);
        printf("       holding\n"); fflush(stdout); pump(15000);
    }
    check(SDL_GL_DestroyContext(c), "destroy context");
    SDL_DestroyWindow(w);

    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengl");
    w = SDL_CreateWindow("t7 renderer", 320, 240, 0);
    r = w ? SDL_CreateRenderer(w, NULL) : NULL;
    check(r && !strcmp(SDL_GetRendererName(r), "opengl"), "opengl renderer on request");
    if (r) {
        SDL_FRect q = { 10, 10, 50, 50 }; SDL_Rect at = { 20, 20, 1, 1 }; SDL_Surface *s; Uint8 cr = 0, cg = 0, cb = 0;
        SDL_SetRenderDrawColor(r, 0, 0, 255, 255); SDL_RenderClear(r);
        SDL_SetRenderDrawColor(r, 255, 255, 0, 255); SDL_RenderFillRect(r, &q);
        s = SDL_RenderReadPixels(r, &at);
        check(s && SDL_ReadSurfacePixel(s, 0, 0, &cr, &cg, &cb, NULL) && cr == 255 && cg == 255 && cb == 0, "renderer output");
        SDL_DestroySurface(s);
        check(SDL_RenderPresent(r), "present");
        SDL_DestroyRenderer(r);
    }
    SDL_DestroyWindow(w);
done:
    SDL_Quit();
    check(true, "SDL_Quit");
    printf("RESULT: %s (%d failures)\n", fails ? "FAIL" : "ALL OK", fails);
    return fails != 0;
}
