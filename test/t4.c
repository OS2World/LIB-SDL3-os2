/* Phase 4 test: joystick driver, driven through the virtual game port (GAMEPAD$). */
#define INCL_DOS
#include <os2.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL3/SDL.h>

static HFILE pad;
static int fails;
static SDL_Joystick *joy[2];

static void feed(int ax, int ay, int bx, int by, int sw)
{
    unsigned char pkt[10] = { 0 };
    ULONG done;
    int i;

    pkt[0] = ax; pkt[2] = ay; pkt[4] = bx; pkt[6] = by; pkt[8] = sw;
    DosWrite(pad, pkt, sizeof(pkt), &done);
    DosSleep(100);
    for (i = 0; i < 3; i++) SDL_UpdateJoysticks();
}

static void check(const char *what, int got, int want)
{
    int ok = abs(got - want) <= 300;
    printf("  %-22s got %6d want %6d %s\n", what, got, want, ok ? "ok" : "FAIL");
    if (!ok) fails++;
}

#define AXIS(j, a) SDL_GetJoystickAxis(joy[j], a)
#define BTN(j, b) SDL_GetJoystickButton(joy[j], b)

int main(void)
{
    SDL_JoystickID *ids;
    ULONG act;
    int i, n = 0;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (DosOpen((PSZ)"GAMEPAD$", &pad, &act, 0, FILE_NORMAL, OPEN_ACTION_OPEN_IF_EXISTS,
                OPEN_ACCESS_READWRITE | OPEN_SHARE_DENYNONE, NULL)) { printf("no GAMEPAD$\n"); return 1; }
    feed(128, 128, 128, 128, 0xF0);
    if (!SDL_Init(SDL_INIT_JOYSTICK)) { printf("SDL_Init failed: %s\n", SDL_GetError()); return 2; }
    ids = SDL_GetJoysticks(&n);
    printf("joysticks: %d\n", n);
    if (n != 2) { printf("RESULT: FAIL (expected 2)\n"); return 3; }
    for (i = 0; i < n; i++) {
        char guid[33];
        joy[i] = SDL_OpenJoystick(ids[i]);
        if (!joy[i]) { printf("open failed: %s\n", SDL_GetError()); return 4; }
        SDL_GUIDToString(SDL_GetJoystickGUID(joy[i]), guid, sizeof(guid));
        printf("%d: '%s' id=%u axes=%d buttons=%d gamepad=%d guid=%s\n", i, SDL_GetJoystickName(joy[i]),
               (unsigned)ids[i], SDL_GetNumJoystickAxes(joy[i]), SDL_GetNumJoystickButtons(joy[i]),
               SDL_IsGamepad(ids[i]), guid);
    }
    SDL_free(ids);

    printf("centred\n");
    feed(128, 128, 128, 128, 0xF0);
    check("A x", AXIS(0, 0), 0); check("A y", AXIS(0, 1), 0); check("A axis 2", AXIS(0, 2), 0);
    check("B x", AXIS(1, 0), 0); check("A button 0", BTN(0, 0), 0); check("B button 0", BTN(1, 0), 0);

    printf("stick A left/down, stick B right/up\n");
    feed(0, 255, 255, 0, 0xF0);
    check("A x", AXIS(0, 0), -32768); check("A y", AXIS(0, 1), 32767);
    check("A axis 2", AXIS(0, 2), 32767); check("A axis 3", AXIS(0, 3), -32768);
    check("B x", AXIS(1, 0), 32767); check("B y", AXIS(1, 1), -32768);

    printf("half deflection\n");
    feed(64, 192, 128, 128, 0xF0);
    check("A x", AXIS(0, 0), -16384); check("A y", AXIS(0, 1), 16512);

    printf("button 1 (bit 4)\n");
    feed(128, 128, 128, 128, 0xE0);
    check("A button 0", BTN(0, 0), 1); check("A button 1", BTN(0, 1), 0); check("B button 0", BTN(1, 0), 0);

    printf("button 3 (bit 6)\n");
    feed(128, 128, 128, 128, 0xB0);
    check("A button 2", BTN(0, 2), 1); check("B button 0", BTN(1, 0), 1); check("B button 1", BTN(1, 1), 0);

    printf("all buttons\n");
    feed(128, 128, 128, 128, 0x00);
    for (i = 0; i < 4; i++) check("A button", BTN(0, i), 1);
    check("B button 0", BTN(1, 0), 1); check("B button 1", BTN(1, 1), 1);

    feed(128, 128, 128, 128, 0xF0);
    check("released", BTN(0, 0) + BTN(1, 1), 0);

    for (i = 0; i < n; i++) SDL_CloseJoystick(joy[i]);
    SDL_Quit();
    SDL_Init(SDL_INIT_JOYSTICK);
    ids = SDL_GetJoysticks(&n);
    printf("after re-init: %d joysticks\n", n);
    if (n != 2) fails++;
    SDL_free(ids);
    SDL_Quit();
    DosClose(pad);
    printf("RESULT: %s (%d failures)\n", fails ? "FAIL" : "ALL OK", fails);
    return fails ? 5 : 0;
}
