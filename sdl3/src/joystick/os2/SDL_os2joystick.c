/*
  Simple DirectMedia Layer
  Copyright (C) 1997-2026 Sam Lantinga <slouken@libsdl.org>

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.
*/
#include "SDL_internal.h"

#ifdef SDL_JOYSTICK_OS2

/* OS/2 joystick driver for the GAME$ device (IBM GAMEDD.SYS), including the virtual game port
 * that GAMEPAD.SYS provides for USB pads.  Based on the SDL2 driver contributed by Daniel Caetano. */

#define INCL_DOS
#define INCL_DOSDEVIOCTL
#define INCL_DOSERRORS
#include <os2.h>

#include "../SDL_sysjoystick.h"
#include "../SDL_joystick_c.h"

#define GAME_GET_VERSION    0x01
#define GAME_GET_PARMS      0x02
#define GAME_GET_CALIB      0x04
#define GAME_GET_STATUS     0x10
#define IOCTL_CAT_USER      0x80
#define GAME_PORT_GET       0x20
#define GAME_PORT_RESET     0x60

#pragma pack(push, 1)
typedef struct
{
    USHORT uJs_AxCnt, uJs_AyCnt, uJs_BxCnt, uJs_ByCnt;
    USHORT usJs_ButtonA1Cnt, usJs_ButtonA2Cnt, usJs_ButtonB1Cnt, usJs_ButtonB2Cnt;
    UCHAR  ucJs_JoyStickMask;   // mask of connected joystick pots
    UCHAR  ucJs_ButtonStatus;
    ULONG  ulJs_Ticks;
} GAME_PORT_STRUCT;

typedef struct { USHORT useA, useB, mode, format, sampDiv, scale, res1, res2; } GAME_PARM_STRUCT;
typedef struct { SHORT lower, centre, upper; } GAME_3POS_STRUCT;
typedef struct { GAME_3POS_STRUCT axis[4]; } GAME_CALIB_STRUCT;    // Ax, Ay, Bx, By
typedef struct { SHORT Ax, Ay, Bx, By; USHORT butMask, b1cnt, b2cnt, b3cnt, b4cnt; } GAME_STATUS_STRUCT;
#pragma pack(pop)

/* The IOCtl buffers live in one block of low memory: the 16-bit driver must not be handed
 * pointers above 512 MB. */
typedef union
{
    ULONG              ulVersion;
    GAME_PARM_STRUCT   parms;
    GAME_CALIB_STRUCT  calib;
    GAME_PORT_STRUCT   port;
    GAME_STATUS_STRUCT status;
    UCHAR              ucMask;
} GAME_IOBUF;

#define MAX_JOYSTICKS   2
#define MAX_AXES        4
#define MAX_BUTTONS     8
#define MAX_JOYNAME     128

typedef struct
{
    int  port;                  // 0 = game port joystick A, 1 = joystick B
    int  axes, buttons;
    char name[MAX_JOYNAME];
    SDL_JoystickID instance_id;
    GAME_3POS_STRUCT cal[MAX_AXES];
    int  buttoncalc[4];         // thresholds for buttons 5..8 built from axes 3 and 4
} OS2_Joystick;

static OS2_Joystick OS2_Joysticks[MAX_JOYSTICKS];
static int OS2_NumSticks = 0;
static HFILE hGame = NULLHANDLE;
static GAME_IOBUF *iobuf = NULL;

struct joystick_hwdata
{
    OS2_Joystick *stick;
};

static APIRET OS2_GameIOCtl(ULONG func, ULONG size)
{
    ULONG len = size;

    return DosDevIOCtl(hGame, IOCTL_CAT_USER, func, NULL, 0, NULL, iobuf, size, &len);
}

static void OS2_ClosePort(void)
{
    if (hGame != NULLHANDLE) {
        DosClose(hGame);
        hGame = NULLHANDLE;
    }
    if (iobuf) {
        DosFreeMem(iobuf);
        iobuf = NULL;
    }
}

static bool OS2_OpenPort(void)
{
    ULONG action;

    if (DosAllocMem((PPVOID)&iobuf, sizeof(GAME_IOBUF), PAG_COMMIT | PAG_READ | PAG_WRITE) != NO_ERROR) {
        iobuf = NULL;
        return false;
    }
    if (DosOpen((PSZ)"GAME$", &hGame, &action, 0, FILE_NORMAL, OPEN_ACTION_OPEN_IF_EXISTS,
                OPEN_ACCESS_READONLY | OPEN_SHARE_DENYNONE, NULL) != NO_ERROR) {
        hGame = NULLHANDLE;
        OS2_ClosePort();
        return false;
    }
    iobuf->ulVersion = 0;
    if (OS2_GameIOCtl(GAME_GET_VERSION, sizeof(iobuf->ulVersion)) != NO_ERROR || iobuf->ulVersion < 0x20) {
        OS2_ClosePort();        // IBM driver version 2.0 or newer is required
        return false;
    }
    return true;
}

/* GAMEPAD$ exists when GAMEPAD.SYS emulates the game port for USB pads. */
static bool OS2_HasVirtualPort(void)
{
    HFILE h = NULLHANDLE;
    ULONG action;
    APIRET rc = DosOpen((PSZ)"GAMEPAD$", &h, &action, 0, FILE_NORMAL, OPEN_ACTION_OPEN_IF_EXISTS,
                        OPEN_ACCESS_READONLY | OPEN_SHARE_DENYNONE, NULL);

    if (rc == NO_ERROR) {
        DosClose(h);
        return true;
    }
    return rc == ERROR_SHARING_VIOLATION || rc == ERROR_ACCESS_DENIED;
}

/* Which sticks have something connected (bit 0 = A, bit 1 = B).  Returns false where the
 * driver cannot tell, as with the virtual port. */
static bool OS2_ProbeSticks(int *present)
{
    ULONG plen = sizeof(iobuf->ucMask);
    ULONG tick;
    int i;

    iobuf->ucMask = 0x0F;
    if (DosDevIOCtl(hGame, IOCTL_CAT_USER, GAME_PORT_RESET, &iobuf->ucMask, sizeof(iobuf->ucMask),
                    &plen, NULL, 0, NULL) != NO_ERROR ||
        OS2_GameIOCtl(GAME_PORT_GET, sizeof(iobuf->port)) != NO_ERROR) {
        return false;
    }
    tick = iobuf->port.ulJs_Ticks;
    for (i = 0; i < 100 && iobuf->port.ulJs_Ticks == tick; i++) {   // wait for one sample
        DosSleep(1);
        if (OS2_GameIOCtl(GAME_PORT_GET, sizeof(iobuf->port)) != NO_ERROR) {
            return false;
        }
    }
    *present = ((iobuf->port.ucJs_JoyStickMask & 0x03) ? 1 : 0) |
               ((iobuf->port.ucJs_JoyStickMask & 0x0C) ? 2 : 0);
    return true;
}

/* SDL_OS2_JOYSTICK="name axes buttons" describes one custom device; the name may be quoted. */
static bool OS2_ParseEnv(char *name, size_t namelen, int *axes, int *buttons)
{
    const char *env = SDL_getenv("SDL_OS2_JOYSTICK");
    char stop = ' ';
    size_t n = 0;
    char *end;

    if (!env) {
        return false;
    }
    while (*env == ' ') {
        env++;
    }
    if (*env == '\'' || *env == '"') {
        stop = *env++;
    }
    while (*env && *env != stop) {
        if (n + 1 < namelen) {
            name[n++] = *env;
        }
        env++;
    }
    name[n] = '\0';
    if (*env) {
        env++;
    }
    *axes = (int)SDL_strtol(env, &end, 10);
    *buttons = (int)SDL_strtol(end, NULL, 10);
    return n > 0;
}

static void OS2_AddStick(int port, int axes, int buttons, const char *name, const GAME_3POS_STRUCT *cal)
{
    OS2_Joystick *stick = &OS2_Joysticks[OS2_NumSticks++];
    int i;

    SDL_zerop(stick);
    stick->port = port;
    stick->axes = axes;
    stick->buttons = buttons;
    if (name) {
        SDL_strlcpy(stick->name, name, sizeof(stick->name));
    } else {
        SDL_snprintf(stick->name, sizeof(stick->name), "Default Joystick %c", 'A' + port);
    }
    for (i = 0; i < MAX_AXES; i++) {
        stick->cal[i] = cal[(port == 1) ? 2 + (i & 1) : i];
    }
    stick->buttoncalc[0] = (cal[2].lower + cal[3].centre) / 2;
    stick->buttoncalc[1] = (cal[3].lower + cal[3].centre) / 2;
    stick->buttoncalc[2] = (cal[2].upper + cal[3].centre) / 2;
    stick->buttoncalc[3] = (cal[3].upper + cal[3].centre) / 2;
    stick->instance_id = SDL_GetNextObjectID();
    SDL_PrivateJoystickAdded(stick->instance_id);
}

static bool OS2_JoystickInit(void)
{
    GAME_3POS_STRUCT cal[4];
    char name[MAX_JOYNAME];
    int present = 0, axes = 0, buttons = 0, i;

    OS2_NumSticks = 0;
    if (!OS2_OpenPort()) {
        return true;            // no game driver: no joysticks
    }
    if (OS2_GameIOCtl(GAME_GET_PARMS, sizeof(iobuf->parms)) != NO_ERROR) {
        OS2_ClosePort();
        return true;
    }
    present = (iobuf->parms.useA ? 1 : 0) | (iobuf->parms.useB ? 2 : 0);

    if (OS2_HasVirtualPort()) {
        // USB pads deliver raw bytes; the calibration the emulation reports follows the stick.
        for (i = 0; i < 4; i++) {
            cal[i].lower = 0;
            cal[i].centre = 128;
            cal[i].upper = 255;
        }
    } else {
        int probed;

        if (OS2_GameIOCtl(GAME_GET_CALIB, sizeof(iobuf->calib)) != NO_ERROR) {
            OS2_ClosePort();
            return true;
        }
        SDL_memcpy(cal, iobuf->calib.axis, sizeof(cal));
        if (OS2_ProbeSticks(&probed)) {
            present &= probed;
        }
    }

    if (!present) {
        return true;
    }

    if (OS2_ParseEnv(name, sizeof(name), &axes, &buttons)) {
        axes = SDL_clamp(axes, 0, MAX_AXES);
        // Buttons 5..8 are read from axes 3 and 4, so only unused axes can provide them.
        buttons = SDL_clamp(buttons, 0, MAX_BUTTONS - 2 * SDL_max(axes - 2, 0));
        OS2_AddStick(0, axes, buttons, name, cal);
    } else if (present == 3) {
        OS2_AddStick(0, 4, 4, NULL, cal);
        OS2_AddStick(1, 2, 2, NULL, cal);
    } else if (present == 1) {
        OS2_AddStick(0, 2, 4, NULL, cal);
    } else {
        OS2_AddStick(1, 2, 2, NULL, cal);
    }
    return true;
}

static int OS2_JoystickGetCount(void)
{
    return OS2_NumSticks;
}

static void OS2_JoystickDetect(void)
{
}

static bool OS2_JoystickIsDevicePresent(Uint16 vendor_id, Uint16 product_id, Uint16 version, const char *name)
{
    return false;
}

static const char *OS2_JoystickGetDeviceName(int device_index)
{
    return OS2_Joysticks[device_index].name;
}

static const char *OS2_JoystickGetDevicePath(int device_index)
{
    return NULL;
}

static int OS2_JoystickGetDeviceSteamVirtualGamepadSlot(int device_index)
{
    return -1;
}

static int OS2_JoystickGetDevicePlayerIndex(int device_index)
{
    return -1;
}

static void OS2_JoystickSetDevicePlayerIndex(int device_index, int player_index)
{
}

static SDL_GUID OS2_JoystickGetDeviceGUID(int device_index)
{
    return SDL_CreateJoystickGUIDForName(OS2_Joysticks[device_index].name);
}

static SDL_JoystickID OS2_JoystickGetDeviceInstanceID(int device_index)
{
    return OS2_Joysticks[device_index].instance_id;
}

static bool OS2_JoystickOpen(SDL_Joystick *joystick, int device_index)
{
    joystick->hwdata = (struct joystick_hwdata *)SDL_calloc(1, sizeof(*joystick->hwdata));
    if (!joystick->hwdata) {
        return false;
    }
    joystick->hwdata->stick = &OS2_Joysticks[device_index];
    joystick->naxes = OS2_Joysticks[device_index].axes;
    joystick->nbuttons = OS2_Joysticks[device_index].buttons;
    return true;
}

static bool OS2_JoystickRumble(SDL_Joystick *joystick, Uint16 low_frequency_rumble, Uint16 high_frequency_rumble)
{
    return SDL_Unsupported();
}

static bool OS2_JoystickRumbleTriggers(SDL_Joystick *joystick, Uint16 left_rumble, Uint16 right_rumble)
{
    return SDL_Unsupported();
}

static bool OS2_JoystickSetLED(SDL_Joystick *joystick, Uint8 red, Uint8 green, Uint8 blue)
{
    return SDL_Unsupported();
}

static bool OS2_JoystickSendEffect(SDL_Joystick *joystick, const void *data, int size)
{
    return SDL_Unsupported();
}

static bool OS2_JoystickSetSensorsEnabled(SDL_Joystick *joystick, bool enabled)
{
    return SDL_Unsupported();
}

/* Scale the raw value into the SDL range, separately on each side of the centre. */
static Sint16 OS2_ScaleAxis(int value, const GAME_3POS_STRUCT *cal)
{
    int delta = value - cal->centre;
    int range = (delta < 0) ? (cal->centre - cal->lower) : (cal->upper - cal->centre);
    int result;

    if (range <= 0) {
        return 0;
    }
    result = delta * ((delta < 0) ? 32768 : 32767) / range;
    return (Sint16)SDL_clamp(result, SDL_JOYSTICK_AXIS_MIN, SDL_JOYSTICK_AXIS_MAX);
}

static void OS2_JoystickUpdate(SDL_Joystick *joystick)
{
    OS2_Joystick *stick = joystick->hwdata->stick;
    GAME_STATUS_STRUCT st;
    Uint64 now;
    int pos[MAX_AXES];
    int i, first, pressed;

    if (hGame == NULLHANDLE || OS2_GameIOCtl(GAME_GET_STATUS, sizeof(iobuf->status)) != NO_ERROR) {
        return;
    }
    st = iobuf->status;
    /* GAMEPAD$ with no pad feeding it reads all zeros, which would be every stick hard up and
     * left with every button down (0 = pressed).  Report nothing until there is data. */
    if (!(st.Ax | st.Ay | st.Bx | st.By | st.butMask)) {
        return;
    }
    now = SDL_GetTicksNS();

    pos[0] = (stick->port == 1) ? st.Bx : st.Ax;
    pos[1] = (stick->port == 1) ? st.By : st.Ay;
    pos[2] = st.Bx;
    pos[3] = st.By;
    for (i = 0; i < joystick->naxes && i < MAX_AXES; i++) {
        SDL_SendJoystickAxis(now, joystick, (Uint8)i, OS2_ScaleAxis(pos[i], &stick->cal[i]));
    }

    // Buttons 1..4 are bits 4..7 of the mask, 0 = pressed.  Stick B owns the last two.
    first = (stick->port == 1) ? 2 : 0;
    pressed = (~st.butMask >> 4) & 0x0F;
    for (i = 0; i < SDL_min(joystick->nbuttons, 4); i++) {
        SDL_SendJoystickButton(now, joystick, (Uint8)i, (pressed & (1 << (first + i))) != 0);
    }

    // Buttons 5..8 of a custom device: axes 3 and 4 used as switches.
    if (joystick->nbuttons >= 5) {
        SDL_SendJoystickButton(now, joystick, 4, st.Bx < stick->buttoncalc[0]);
    }
    if (joystick->nbuttons >= 6) {
        SDL_SendJoystickButton(now, joystick, 5, st.By < stick->buttoncalc[1]);
    }
    if (joystick->nbuttons >= 7) {
        SDL_SendJoystickButton(now, joystick, 6, st.Bx > stick->buttoncalc[2]);
    }
    if (joystick->nbuttons >= 8) {
        SDL_SendJoystickButton(now, joystick, 7, st.By > stick->buttoncalc[3]);
    }
}

static void OS2_JoystickClose(SDL_Joystick *joystick)
{
    SDL_free(joystick->hwdata);
    joystick->hwdata = NULL;
}

static void OS2_JoystickQuit(void)
{
    OS2_NumSticks = 0;
    OS2_ClosePort();
}

static bool OS2_JoystickGetGamepadMapping(int device_index, SDL_GamepadMapping *out)
{
    return false;
}

SDL_JoystickDriver SDL_OS2_JoystickDriver = {
    OS2_JoystickInit,
    OS2_JoystickGetCount,
    OS2_JoystickDetect,
    OS2_JoystickIsDevicePresent,
    OS2_JoystickGetDeviceName,
    OS2_JoystickGetDevicePath,
    OS2_JoystickGetDeviceSteamVirtualGamepadSlot,
    OS2_JoystickGetDevicePlayerIndex,
    OS2_JoystickSetDevicePlayerIndex,
    OS2_JoystickGetDeviceGUID,
    OS2_JoystickGetDeviceInstanceID,
    OS2_JoystickOpen,
    OS2_JoystickRumble,
    OS2_JoystickRumbleTriggers,
    OS2_JoystickSetLED,
    OS2_JoystickSendEffect,
    OS2_JoystickSetSensorsEnabled,
    OS2_JoystickUpdate,
    OS2_JoystickClose,
    OS2_JoystickQuit,
    OS2_JoystickGetGamepadMapping
};

#endif // SDL_JOYSTICK_OS2
