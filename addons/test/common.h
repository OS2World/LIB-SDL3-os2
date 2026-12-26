#include <stdio.h>
#include <SDL3/SDL.h>
static int fails;
#define CHECK(cond, ...) do { int ok_ = !!(cond); printf("  %s ", ok_ ? "ok  " : "FAIL"); printf(__VA_ARGS__); \
    if (!ok_) { printf("  [%s]", SDL_GetError()); fails++; } printf("\n"); } while (0)
#define RESULT() (printf("RESULT: %s (%d failures)\n", fails ? "FAIL" : "ALL OK", fails), fails != 0)
