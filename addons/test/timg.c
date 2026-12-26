#include <SDL3_image/SDL_image.h>
#include "common.h"

static void load(const char *file)
{
    SDL_Surface *s = IMG_Load(file);
    CHECK(s && s->w > 0 && s->h > 0, "load %-12s %dx%d", file, s ? s->w : 0, s ? s->h : 0);
    SDL_DestroySurface(s);
}

static int differs(SDL_Surface *a, SDL_Surface *b)    /* mean per channel difference */
{
    long sum = 0;
    int x, y;
    if (!a || !b || a->w != b->w || a->h != b->h) return 999;
    for (y = 0; y < a->h; y++)
        for (x = 0; x < a->w; x++) {
            Uint8 r1, g1, b1, a1, r2, g2, b2, a2;
            SDL_ReadSurfacePixel(a, x, y, &r1, &g1, &b1, &a1);
            SDL_ReadSurfacePixel(b, x, y, &r2, &g2, &b2, &a2);
            sum += SDL_abs(r1 - r2) + SDL_abs(g1 - g2) + SDL_abs(b1 - b2);
        }
    return (int)(sum / (3 * a->w * a->h));
}

int main(void)
{
    SDL_Surface *src, *back;
    int d;
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("SDL_image %d\n", IMG_Version());
    load("sample.bmp"); load("sample.png"); load("sample.jpg"); load("sample.qoi");
    load("sample.tga"); load("palette.gif"); load("svg.svg");
    src = IMG_Load("sample.bmp");
    back = IMG_Load("sample.png");
    d = differs(src, back); CHECK(d == 0, "png pixels equal bmp (diff %d)", d);
    SDL_DestroySurface(back);
    CHECK(IMG_SavePNG(src, "out.png"), "save png");
    back = IMG_Load("out.png"); d = differs(src, back); CHECK(d == 0, "png round trip (diff %d)", d);
    SDL_DestroySurface(back);
    CHECK(IMG_SaveJPG(src, "out.jpg", 95), "save jpg");
    back = IMG_Load("out.jpg"); d = differs(src, back); CHECK(d < 12, "jpg round trip (diff %d)", d);
    SDL_DestroySurface(back);
    SDL_DestroySurface(src);
    return RESULT();
}
