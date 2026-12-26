#include <SDL3_ttf/SDL_ttf.h>
#include "common.h"

static int lit(SDL_Surface *s)
{
    int x, y, n = 0;
    Uint8 r, g, b, a;
    if (!s) return 0;
    for (y = 0; y < s->h; y++)
        for (x = 0; x < s->w; x++) {
            SDL_ReadSurfacePixel(s, x, y, &r, &g, &b, &a);
            if (a > 128 && r > 128) n++;
        }
    return n;
}

int main(void)
{
    SDL_Color white = { 255, 255, 255, 255 };
    TTF_Font *font;
    SDL_Surface *s, *target;
    SDL_Renderer *ren;
    TTF_TextEngine *engine;
    TTF_Text *text;
    int w = 0, h = 0, n, ft_major, ft_minor, ft_patch;

    setvbuf(stdout, NULL, _IONBF, 0);
    CHECK(TTF_Init(), "TTF_Init");
    TTF_GetFreeTypeVersion(&ft_major, &ft_minor, &ft_patch);
    printf("SDL_ttf %d, FreeType %d.%d.%d\n", TTF_Version(), ft_major, ft_minor, ft_patch);
    font = TTF_OpenFont("C:/PSFONTS/DroidSans.ttf", 24);
    CHECK(font != NULL, "open DroidSans.ttf");
    if (!font) return RESULT();
    CHECK(TTF_GetStringSize(font, "Hello OS/2", 0, &w, &h) && w > 60 && h > 20, "string size %dx%d", w, h);
    s = TTF_RenderText_Blended(font, "Hello OS/2", 0, white);
    n = lit(s); CHECK(n > 100, "blended text (%d lit pixels)", n);
    if (s) SDL_SaveBMP(s, "ttf.bmp");
    SDL_DestroySurface(s);
    s = TTF_RenderText_Blended(font, "\xc3\x9c\xc3\xb1\xc3\xad \xce\x93\xce\xb5\xce\xb9\xce\xac", 0, white);
    n = lit(s); CHECK(n > 50, "UTF-8 text (%d lit pixels)", n);
    SDL_DestroySurface(s);
    target = SDL_CreateSurface(200, 50, SDL_PIXELFORMAT_ARGB8888);
    ren = SDL_CreateSoftwareRenderer(target);
    engine = TTF_CreateRendererTextEngine(ren);
    text = TTF_CreateText(engine, font, "engine", 0);
    CHECK(engine && text, "renderer text engine");
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
    SDL_RenderClear(ren);
    CHECK(TTF_DrawRendererText(text, 5, 5), "draw renderer text");
    SDL_RenderPresent(ren);
    n = lit(target); CHECK(n > 50, "renderer text visible (%d lit pixels)", n);
    TTF_DestroyText(text);
    TTF_DestroyRendererTextEngine(engine);
    SDL_DestroyRenderer(ren);
    SDL_DestroySurface(target);
    TTF_CloseFont(font);
    TTF_Quit();
    return RESULT();
}
