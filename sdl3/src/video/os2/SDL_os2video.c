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

#ifdef SDL_VIDEO_DRIVER_OS2

#include <float.h>

#include "../SDL_pixels_c.h"
#include "../../events/SDL_events_c.h"
#include "../../events/SDL_keyboard_c.h"
#include "../../events/SDL_mouse_c.h"
#include "../../events/SDL_windowevents_c.h"
#include "../../events/SDL_dropevents_c.h"
#include "SDL_os2video.h"
#include "SDL_os2util.h"
#include "SDL_os2messagebox.h"
#include "SDL_os2opengl.h"

#define __MEERROR_H__
#define _MEERROR_H_
#include <mmioos2.h>
#include <fourcc.h>
#ifndef FOURCC_R666
#define FOURCC_R666 mmioFOURCC('R','6','6','6')
#endif

#define WIN_CLIENT_CLASS        "SDL3"
#define OS2DRIVER_NAME          "os2"

static const SDL_Scancode aSDLScancode[] = {
         /*   0                       1                           2                           3                           4                        5                                                       6                           7 */
         /*   8                       9                           A                           B                           C                        D                                                       E                           F */
         SDL_SCANCODE_UNKNOWN,        SDL_SCANCODE_ESCAPE,        SDL_SCANCODE_1,             SDL_SCANCODE_2,             SDL_SCANCODE_3,          SDL_SCANCODE_4,             SDL_SCANCODE_5,             SDL_SCANCODE_6,          /* 0 */
         SDL_SCANCODE_7,              SDL_SCANCODE_8,             SDL_SCANCODE_9,             SDL_SCANCODE_0,             SDL_SCANCODE_MINUS,      SDL_SCANCODE_EQUALS,        SDL_SCANCODE_BACKSPACE,     SDL_SCANCODE_TAB,        /* 0 */

         SDL_SCANCODE_Q,              SDL_SCANCODE_W,             SDL_SCANCODE_E,             SDL_SCANCODE_R,             SDL_SCANCODE_T,          SDL_SCANCODE_Y,             SDL_SCANCODE_U,             SDL_SCANCODE_I,          /* 1 */
         SDL_SCANCODE_O,              SDL_SCANCODE_P,             SDL_SCANCODE_LEFTBRACKET,   SDL_SCANCODE_RIGHTBRACKET,  SDL_SCANCODE_RETURN,     SDL_SCANCODE_LCTRL,         SDL_SCANCODE_A,             SDL_SCANCODE_S,          /* 1 */

         SDL_SCANCODE_D,              SDL_SCANCODE_F,             SDL_SCANCODE_G,             SDL_SCANCODE_H,             SDL_SCANCODE_J,          SDL_SCANCODE_K,             SDL_SCANCODE_L,             SDL_SCANCODE_SEMICOLON,  /* 2 */
         SDL_SCANCODE_APOSTROPHE,     SDL_SCANCODE_GRAVE,         SDL_SCANCODE_LSHIFT,        SDL_SCANCODE_BACKSLASH,     SDL_SCANCODE_Z,          SDL_SCANCODE_X,             SDL_SCANCODE_C,             SDL_SCANCODE_V,          /* 2 */

         SDL_SCANCODE_B,              SDL_SCANCODE_N,             SDL_SCANCODE_M,             SDL_SCANCODE_COMMA,         SDL_SCANCODE_PERIOD,     SDL_SCANCODE_SLASH,         SDL_SCANCODE_RSHIFT,  /*55*/SDL_SCANCODE_KP_MULTIPLY,/* 3 */
         SDL_SCANCODE_LALT,           SDL_SCANCODE_SPACE,         SDL_SCANCODE_CAPSLOCK,      SDL_SCANCODE_F1,            SDL_SCANCODE_F2,         SDL_SCANCODE_F3,            SDL_SCANCODE_F4,            SDL_SCANCODE_F5,         /* 3 */

         SDL_SCANCODE_F6,             SDL_SCANCODE_F7,            SDL_SCANCODE_F8,            SDL_SCANCODE_F9,            SDL_SCANCODE_F10,        SDL_SCANCODE_NUMLOCKCLEAR,  SDL_SCANCODE_SCROLLLOCK,    SDL_SCANCODE_KP_7,       /* 4 */
 /*72*/  SDL_SCANCODE_KP_8,     /*73*/SDL_SCANCODE_KP_9,          SDL_SCANCODE_KP_MINUS,/*75*/SDL_SCANCODE_KP_4,    /*76*/SDL_SCANCODE_KP_5, /*77*/SDL_SCANCODE_KP_6,    /*78*/SDL_SCANCODE_KP_PLUS, /*79*/SDL_SCANCODE_KP_1,       /* 4 */

 /*80*/  SDL_SCANCODE_KP_2,     /*81*/SDL_SCANCODE_KP_3,          SDL_SCANCODE_KP_0,    /*83*/SDL_SCANCODE_KP_PERIOD,     SDL_SCANCODE_UNKNOWN,    SDL_SCANCODE_UNKNOWN,       SDL_SCANCODE_NONUSBACKSLASH,SDL_SCANCODE_F11,        /* 5 */
 /*88*/  SDL_SCANCODE_F12,      /*89*/SDL_SCANCODE_PAUSE,   /*90*/SDL_SCANCODE_KP_ENTER,/*91*/SDL_SCANCODE_RCTRL,   /*92*/SDL_SCANCODE_KP_DIVIDE,  SDL_SCANCODE_APPLICATION,   SDL_SCANCODE_RALT,    /*95*/SDL_SCANCODE_UNKNOWN,    /* 5 */

 /*96*/  SDL_SCANCODE_HOME,     /*97*/SDL_SCANCODE_UP,      /*98*/SDL_SCANCODE_PAGEUP,        SDL_SCANCODE_LEFT,   /*100*/SDL_SCANCODE_RIGHT,      SDL_SCANCODE_END,    /*102*/SDL_SCANCODE_DOWN,   /*103*/SDL_SCANCODE_PAGEDOWN,   /* 6 */
/*104*/  SDL_SCANCODE_F17,     /*105*/SDL_SCANCODE_DELETE,        SDL_SCANCODE_F19,           SDL_SCANCODE_UNKNOWN,       SDL_SCANCODE_UNKNOWN,    SDL_SCANCODE_UNKNOWN,/*110*/SDL_SCANCODE_UNKNOWN,/*111*/SDL_SCANCODE_UNKNOWN,    /* 6 */

/*112*/  SDL_SCANCODE_INTERNATIONAL2, SDL_SCANCODE_UNKNOWN,       SDL_SCANCODE_UNKNOWN,       SDL_SCANCODE_INTERNATIONAL1,SDL_SCANCODE_UNKNOWN,    SDL_SCANCODE_UNKNOWN,       SDL_SCANCODE_UNKNOWN,       SDL_SCANCODE_UNKNOWN,    /* 7 */
/*120*/  SDL_SCANCODE_UNKNOWN,        SDL_SCANCODE_INTERNATIONAL4,SDL_SCANCODE_UNKNOWN,       SDL_SCANCODE_INTERNATIONAL5,SDL_SCANCODE_APPLICATION,SDL_SCANCODE_INTERNATIONAL3,SDL_SCANCODE_LGUI,          SDL_SCANCODE_RGUI        /* 7 */
};

// Utilities
static SDL_PixelFormat OS2_GetPixelFormat(ULONG ulBPP, ULONG fccColorEncoding)
{
    Uint32 Rmask, Gmask, Bmask;

    switch (fccColorEncoding) {
    case FOURCC_R555: Rmask = 0x7C00; Gmask = 0x03E0; Bmask = 0x001F; break;
    case FOURCC_R565: Rmask = 0xF800; Gmask = 0x07E0; Bmask = 0x001F; break;
    case FOURCC_RGB3:
    case FOURCC_RGB4: Rmask = 0x0000FF; Gmask = 0x00FF00; Bmask = 0xFF0000; break;
    case FOURCC_BGR3:
    case FOURCC_BGR4: Rmask = 0xFF0000; Gmask = 0x00FF00; Bmask = 0x0000FF; break;
    default:
        return SDL_PIXELFORMAT_UNKNOWN;     // palettized and exotic modes are not supported
    }

    return SDL_GetPixelFormatForMasks((int)ulBPP, Rmask, Gmask, Bmask, 0);
}

static void OS2_GetDesktopSize(int *w, int *h)
{
    *w = (int)WinQuerySysValue(HWND_DESKTOP, SV_CXSCREEN);
    *h = (int)WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN);
}

static void OS2_SetVisibleRegion(SDL_WindowData *pWinData, BOOL fVisible)
{
    if (pWinData->pVOData) {
        pWinData->pOutput->SetVisibleRegion(pWinData->pVOData, pWinData->hwnd, fVisible);
    }
}

// PM window procedures
static void OS2_WMPaint(SDL_WindowData *pWinData, HWND hwnd)
{
#ifdef SDL_VIDEO_OPENGL
    if ((pWinData->window->flags & SDL_WINDOW_OPENGL) != 0) {
        OS2_GL_Paint(pWinData);
        return;
    }
#endif
    if (!pWinData->pVOData ||
        !pWinData->pOutput->Update(pWinData->pVOData, hwnd, NULL, 0)) {
        RECTL rectl;
        HPS   hps = WinBeginPaint(hwnd, 0, &rectl);

        WinFillRect(hps, &rectl, CLR_BLACK);
        WinEndPaint(hps);
    }
}

bool OS2_MouseIsCaptured(SDL_WindowData *pWinData)
{
    return pWinData->grabbed || SDL_GetMouse()->relative_mode;
}

static void OS2_WMMouseMove(SDL_WindowData *pWinData, SHORT lX, SHORT lY)
{
    SDL_Window *window = pWinData->window;
    SDL_Mouse *mouse = SDL_GetMouse();
    bool focused = (window->flags & SDL_WINDOW_INPUT_FOCUS) != 0;
    POINTL pointl;

    if (mouse->relative_mode && focused) {
        // Report the distance from the window center, then put the pointer back there.
        int cx = window->w / 2, cy = window->h / 2;

        pointl.x = cx;
        pointl.y = cy;
        WinMapWindowPoints(pWinData->hwnd, HWND_DESKTOP, &pointl, 1);
        SDL_SendMouseMotion(0, window, SDL_GLOBAL_MOUSE_ID, true, (float)(lX - cx), (float)(cy - lY));
        pWinData->lSkipWMMouseMove++;
        WinSetPointerPos(HWND_DESKTOP, pointl.x, pointl.y);
        return;
    }

    if (pWinData->grabbed && focused && WinQueryCapture(HWND_DESKTOP) == pWinData->hwnd) {
        SHORT cx = lX, cy = lY;

        if (cx < 0) {
            cx = 0;
        } else if (cx >= window->w) {
            cx = (SHORT)(window->w - 1);
        }
        if (cy < 0) {
            cy = 0;
        } else if (cy >= window->h) {
            cy = (SHORT)(window->h - 1);
        }
        if (cx != lX || cy != lY) {
            lX = cx;
            lY = cy;
            pointl.x = cx;
            pointl.y = cy;
            WinMapWindowPoints(pWinData->hwnd, HWND_DESKTOP, &pointl, 1);
            pWinData->lSkipWMMouseMove++;
            WinSetPointerPos(HWND_DESKTOP, pointl.x, pointl.y);
        }
    }

    SDL_SendMouseMotion(0, window, SDL_GLOBAL_MOUSE_ID, false,
                        (float)lX, (float)(window->h - lY - 1));
}

static void OS2_WMMouseButton(SDL_WindowData *pWinData, int iButton, bool down)
{
    static const Uint8 aBtn[3] = { SDL_BUTTON_LEFT, SDL_BUTTON_RIGHT, SDL_BUTTON_MIDDLE };

    // Keep the mouse captured while a button is held so the release is not lost.
    if (down) {
        WinSetCapture(HWND_DESKTOP, pWinData->hwnd);
    } else if (!OS2_MouseIsCaptured(pWinData) && WinQueryCapture(HWND_DESKTOP) == pWinData->hwnd) {
        WinSetCapture(HWND_DESKTOP, NULLHANDLE);
    }

    SDL_SendMouseButton(0, pWinData->window, SDL_GLOBAL_MOUSE_ID, aBtn[iButton], down);
}

static void OS2_WMChar(SDL_WindowData *pWinData, MPARAM mp1, MPARAM mp2)
{
    ULONG ulFlags = SHORT1FROMMP(mp1);        // WM_CHAR flags
    ULONG ulVirtualKey = SHORT2FROMMP(mp2);   // virtual key code VK_*
    ULONG ulCharCode = SHORT1FROMMP(mp2);     // character code
    ULONG ulScanCode = CHAR4FROMMP(mp1);      // scan code
    bool down = (ulFlags & KC_KEYUP) == 0;

    if (down && ((ulFlags & (KC_VIRTUALKEY | KC_ALT)) == (KC_VIRTUALKEY | KC_ALT)) &&
        (ulVirtualKey == VK_F4)) {
        SDL_SendWindowEvent(pWinData->window, SDL_EVENT_WINDOW_CLOSE_REQUESTED, 0, 0);
    }

    if ((ulFlags & KC_SCANCODE) != 0 && ulScanCode < SDL_arraysize(aSDLScancode)) {
        SDL_SendKeyboardKey(0, SDL_GLOBAL_KEYBOARD_ID, (int)ulScanCode,
                            aSDLScancode[ulScanCode], down);
    }

    if (down && (ulFlags & KC_CHAR) != 0 && (ulFlags & (KC_CTRL | KC_ALT)) == 0 &&
        (ulCharCode & 0xFF) >= 32 && (ulCharCode & 0xFF) != 127) {
        char acChar[3];
        char *utf8;

        acChar[0] = (char)(ulCharCode & 0xFF);
        acChar[1] = (char)((ulCharCode >> 8) & 0xFF);   // second byte of a DBCS character
        acChar[2] = '\0';
        utf8 = OS2_SysToUTF8(acChar);
        SDL_SendKeyboardText((utf8 && *utf8) ? utf8 : acChar);
        SDL_free(utf8);
    }
}

static void OS2_WMMove(SDL_WindowData *pWinData)
{
    int  dw, dh;
    RECTL rectl;

    SWP   swp;

    OS2_GetDesktopSize(&dw, &dh);
    // Derive the client rectangle from the frame: WM_MOVE can arrive before the client is resized.
    WinQueryWindowPos(pWinData->hwndFrame, &swp);
    rectl.xLeft = swp.x;
    rectl.yBottom = swp.y;
    rectl.xRight = swp.x + swp.cx;
    rectl.yTop = swp.y + swp.cy;
    WinCalcFrameRect(pWinData->hwndFrame, &rectl, TRUE);
    SDL_SendWindowEvent(pWinData->window, SDL_EVENT_WINDOW_MOVED,
                        rectl.xLeft, dh - rectl.yTop);
}

static MRESULT EXPENTRY OS2_FrameProc(HWND hwnd, ULONG msg, MPARAM mp1, MPARAM mp2)
{
    HWND hwndClient = WinQueryWindow(hwnd, QW_BOTTOM);
    SDL_WindowData *pWinData = (SDL_WindowData *)WinQueryWindowULong(hwndClient, 0);

    if (!pWinData) {
        return WinDefWindowProc(hwnd, msg, mp1, mp2);
    }

    switch (msg) {
    case WM_QUERYTRACKINFO:
        {
            MRESULT mr = pWinData->fnWndFrameProc(hwnd, msg, mp1, mp2);
            PTRACKINFO pti = (PTRACKINFO)PVOIDFROMMP(mp2);
            SDL_Window *window = pWinData->window;
            RECTL rectl;

            if (mr && pti && (window->flags & SDL_WINDOW_RESIZABLE) != 0) {
                if (window->min_w > 0 || window->min_h > 0) {
                    rectl.xLeft = 0; rectl.yBottom = 0;
                    rectl.xRight = window->min_w; rectl.yTop = window->min_h;
                    WinCalcFrameRect(hwnd, &rectl, FALSE);
                    if (window->min_w > 0) {
                        pti->ptlMinTrackSize.x = rectl.xRight - rectl.xLeft;
                    }
                    if (window->min_h > 0) {
                        pti->ptlMinTrackSize.y = rectl.yTop - rectl.yBottom;
                    }
                }
                if (window->max_w > 0 || window->max_h > 0) {
                    rectl.xLeft = 0; rectl.yBottom = 0;
                    rectl.xRight = window->max_w; rectl.yTop = window->max_h;
                    WinCalcFrameRect(hwnd, &rectl, FALSE);
                    if (window->max_w > 0) {
                        pti->ptlMaxTrackSize.x = rectl.xRight - rectl.xLeft;
                    }
                    if (window->max_h > 0) {
                        pti->ptlMaxTrackSize.y = rectl.yTop - rectl.yBottom;
                    }
                }
            }
            return mr;
        }

    case WM_MINMAXFRAME:
        if ((((PSWP)mp1)->fl & (SWP_RESTORE | SWP_MAXIMIZE)) != 0) {
            pWinData->minimized = false;
        }
        if ((((PSWP)mp1)->fl & SWP_RESTORE) != 0) {
            SDL_SendWindowEvent(pWinData->window, SDL_EVENT_WINDOW_RESTORED, 0, 0);
        }
        if ((((PSWP)mp1)->fl & SWP_MINIMIZE) != 0) {
            pWinData->minimized = true;
            SDL_SendWindowEvent(pWinData->window, SDL_EVENT_WINDOW_MINIMIZED, 0, 0);
        }
        if ((((PSWP)mp1)->fl & SWP_MAXIMIZE) != 0) {
            SDL_SendWindowEvent(pWinData->window, SDL_EVENT_WINDOW_MAXIMIZED, 0, 0);
        }
        break;
    }

    return pWinData->fnWndFrameProc(hwnd, msg, mp1, mp2);
}

static MRESULT EXPENTRY OS2_ClientProc(HWND hwnd, ULONG msg, MPARAM mp1, MPARAM mp2)
{
    SDL_WindowData *pWinData = (SDL_WindowData *)WinQueryWindowULong(hwnd, 0);

    if (!pWinData) {
        return WinDefWindowProc(hwnd, msg, mp1, mp2);
    }

    switch (msg) {
    case WM_CLOSE:
    case WM_QUIT:
        SDL_SendWindowEvent(pWinData->window, SDL_EVENT_WINDOW_CLOSE_REQUESTED, 0, 0);
        if (!pWinData->fnUserWndProc) {
            return (MRESULT)FALSE;
        }
        break;

    case WM_PAINT:
        OS2_WMPaint(pWinData, hwnd);
        break;

    case WM_SHOW:
        if (!pWinData->shown) {
            break;      // PM shows/hides the window during creation: not an SDL event yet
        }
        SDL_SendWindowEvent(pWinData->window,
                            (SHORT1FROMMP(mp1) == 0) ? SDL_EVENT_WINDOW_HIDDEN : SDL_EVENT_WINDOW_SHOWN,
                            0, 0);
        break;

    case WM_UPDATEFRAME:
        return (MRESULT)TRUE;   // no further action for the frame control window procedure

    case WM_ACTIVATE:
        if ((BOOL)mp1) {
            SDL_SetKeyboardFocus(pWinData->window);
            if (OS2_MouseIsCaptured(pWinData)) {
                WinSetCapture(HWND_DESKTOP, pWinData->hwnd);
            }
        } else {
            if (SDL_GetKeyboardFocus() == pWinData->window) {
                SDL_SetKeyboardFocus(NULL);
            }
            WinSetCapture(HWND_DESKTOP, NULLHANDLE);
        }
        break;

    case WM_MOUSEMOVE:
        WinSetPointer(HWND_DESKTOP, hptrCursor);
        if (pWinData->lSkipWMMouseMove > 0) {
            pWinData->lSkipWMMouseMove--;
        } else {
            OS2_WMMouseMove(pWinData, SHORT1FROMMP(mp1), SHORT2FROMMP(mp1));
        }
        return (MRESULT)FALSE;

    case WM_BUTTON1DOWN:
    case WM_BUTTON1DBLCLK:
        OS2_WMMouseButton(pWinData, 0, true);
        break;
    case WM_BUTTON1UP:
        OS2_WMMouseButton(pWinData, 0, false);
        break;
    case WM_BUTTON2DOWN:
    case WM_BUTTON2DBLCLK:
        OS2_WMMouseButton(pWinData, 1, true);
        break;
    case WM_BUTTON2UP:
        OS2_WMMouseButton(pWinData, 1, false);
        break;
    case WM_BUTTON3DOWN:
    case WM_BUTTON3DBLCLK:
        OS2_WMMouseButton(pWinData, 2, true);
        break;
    case WM_BUTTON3UP:
        OS2_WMMouseButton(pWinData, 2, false);
        break;

    case WM_TRANSLATEACCEL:
        // ALT and accelerator keys must reach WM_CHAR
        if (!mp1 || ((PQMSG)mp1)->msg != WM_CHAR) {
            break;
        }
        return (MRESULT)FALSE;

    case WM_CHAR:
        OS2_WMChar(pWinData, mp1, mp2);
        break;

    case WM_SIZE:
#ifdef SDL_VIDEO_OPENGL
        if (!pWinData->minimized) {
            OS2_GL_WindowResized(pWinData);
        }
#endif
        // SDL drops unchanged sizes and positions itself: no need to count the messages PM will send.
        if (!pWinData->minimized && !pWinData->ignoreGeometry) {
            SDL_SendWindowEvent(pWinData->window, SDL_EVENT_WINDOW_RESIZED,
                                SHORT1FROMMP(mp2), SHORT2FROMMP(mp2));
        }
        break;

    case WM_MOVE:
        if (!pWinData->minimized && !pWinData->ignoreGeometry) {
            OS2_WMMove(pWinData);
        }
        break;

    case WM_VRNENABLED:
        OS2_SetVisibleRegion(pWinData, TRUE);
        return (MRESULT)TRUE;

    case WM_VRNDISABLED:
        OS2_SetVisibleRegion(pWinData, FALSE);
        return (MRESULT)TRUE;
    }

    return pWinData->fnUserWndProc ?
           pWinData->fnUserWndProc(hwnd, msg, mp1, mp2) :
           WinDefWindowProc(hwnd, msg, mp1, mp2);
}

// Events
static void OS2_PumpEvents(SDL_VideoDevice *_this)
{
    SDL_VideoData *pVData = _this->internal;
    QMSG qmsg;
    const unsigned int fpucw = _control87(0, 0);

    while (WinPeekMsg(pVData->hab, &qmsg, NULLHANDLE, 0, 0, PM_REMOVE)) {
        WinDispatchMsg(pVData->hab, &qmsg);
    }
    _control87(fpucw, 0xFFFF);  // see OS2_VideoInit()
}

// Windows
static SDL_WindowData *OS2_SetupWindow(SDL_VideoDevice *_this, SDL_Window *window,
                                       HWND hwndFrame, HWND hwnd)
{
    SDL_VideoData *pVData = _this->internal;
    SDL_WindowData *pWinData = (SDL_WindowData *)SDL_calloc(1, sizeof(SDL_WindowData));

    if (!pWinData) {
        return NULL;
    }
    pWinData->hwnd = hwnd;
    pWinData->hwndFrame = hwndFrame;
    pWinData->window = window;
    window->internal = pWinData;

    WinSetWindowULong(hwnd, 0, (ULONG)pWinData);
    pWinData->fnWndFrameProc = WinSubclassWindow(hwndFrame, OS2_FrameProc);

    pWinData->pOutput = pVData->pOutput;
    pWinData->pVOData = pVData->pOutput->Open();
    if (!pWinData->pVOData) {
        WinSetWindowULong(hwnd, 0, 0);
        window->internal = NULL;
        SDL_free(pWinData);
        return NULL;
    }

    WinSetVisibleRegionNotify(hwnd, TRUE);
    return pWinData;
}

static bool OS2_CreateWindow(SDL_VideoDevice *_this, SDL_Window *window, SDL_PropertiesID create_props)
{
    RECTL   rectl;
    HWND    hwndFrame, hwnd;
    int     dw, dh;
    ULONG   ulFrameFlags = FCF_TASKLIST | FCF_TITLEBAR | FCF_SYSMENU |
                           FCF_MINBUTTON | FCF_SHELLPOSITION |
                           FCF_NOBYTEALIGN;     // or PM rounds the window position to 8 pixels
    ULONG   ulSWPFlags = SWP_SIZE | SWP_MOVE | SWP_ZORDER;
    SDL_WindowData *pWinData;
    char   *pszTitle;

    OS2_GetDesktopSize(&dw, &dh);

    if ((window->flags & SDL_WINDOW_RESIZABLE) != 0) {
        ulFrameFlags |= FCF_SIZEBORDER | FCF_DLGBORDER | FCF_MAXBUTTON;
    } else if ((window->flags & SDL_WINDOW_BORDERLESS) == 0) {
        ulFrameFlags |= FCF_DLGBORDER;
    }
    if ((window->flags & SDL_WINDOW_HIDDEN) == 0) {
        ulSWPFlags |= SWP_SHOW | SWP_ACTIVATE;
    }
    if ((window->flags & SDL_WINDOW_MAXIMIZED) != 0) {
        ulSWPFlags |= SWP_MAXIMIZE;
    } else if ((window->flags & SDL_WINDOW_MINIMIZED) != 0) {
        ulSWPFlags |= SWP_MINIMIZE;
    }

    hwndFrame = WinCreateStdWindow(HWND_DESKTOP, 0, &ulFrameFlags,
                                   WIN_CLIENT_CLASS, "SDL3", 0, 0, 0, &hwnd);
    if (hwndFrame == NULLHANDLE) {
        return SDL_SetError("Couldn't create window");
    }

    pWinData = OS2_SetupWindow(_this, window, hwndFrame, hwnd);
    if (!pWinData) {
        WinDestroyWindow(hwndFrame);
        return false;
    }

    pszTitle = window->title ? OS2_UTF8ToSys(window->title) : NULL;
    if (pszTitle) {
        WinSetWindowText(hwndFrame, pszTitle);
        SDL_free(pszTitle);
    }

    // SDL position is the client area's top-left, PM wants the frame's bottom-left.
    rectl.xLeft   = window->x;
    rectl.yTop    = dh - window->y;
    rectl.xRight  = rectl.xLeft + window->w;
    rectl.yBottom = rectl.yTop - window->h;
    WinCalcFrameRect(hwndFrame, &rectl, FALSE);

    pWinData->ignoreGeometry = true;
    WinSetWindowPos(hwndFrame, HWND_TOP, rectl.xLeft, rectl.yBottom,
                    rectl.xRight - rectl.xLeft, rectl.yTop - rectl.yBottom,
                    ulSWPFlags);
    pWinData->ignoreGeometry = false;

    // Report the real client position.
    rectl.xLeft = 0;
    rectl.yBottom = 0;
    WinMapWindowPoints(hwnd, HWND_DESKTOP, (PPOINTL)&rectl, 1);
    window->x = rectl.xLeft;
    window->y = dh - (rectl.yBottom + window->h);

    SDL_PropertiesID props = SDL_GetWindowProperties(window);
    SDL_SetPointerProperty(props, "SDL.window.os2.hwnd", (void *)hwnd);
    SDL_SetPointerProperty(props, "SDL.window.os2.hwndFrame", (void *)hwndFrame);

    return true;
}

static void OS2_DestroyWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_WindowData *pWinData = window->internal;

    if (!pWinData) {
        return;
    }

    if (pWinData->pVOData) {
        pWinData->pOutput->Close(pWinData->pVOData);
        pWinData->pVOData = NULL;
    }

    WinSetWindowULong(pWinData->hwnd, 0, 0);
    WinDestroyWindow(pWinData->hwndFrame);

    if (pWinData->hptrIcon != NULLHANDLE) {
        WinDestroyPointer(pWinData->hptrIcon);
    }

#ifdef SDL_VIDEO_OPENGL
    OS2_GL_DestroyWindow(pWinData);
#endif
    SDL_free(pWinData);
    window->internal = NULL;
}

static void OS2_SetWindowTitle(SDL_VideoDevice *_this, SDL_Window *window)
{
    char *pszTitle = window->title ? OS2_UTF8ToSys(window->title) : NULL;

    WinSetWindowText(window->internal->hwndFrame, pszTitle ? pszTitle : "");
    SDL_free(pszTitle);
}

static bool OS2_SetWindowIcon(SDL_VideoDevice *_this, SDL_Window *window, SDL_Surface *icon)
{
    SDL_WindowData *pWinData = window->internal;
    HPOINTER hptr = utilCreatePointer(icon, 0, 0);

    if (hptr == NULLHANDLE) {
        return SDL_SetError("Cannot create an icon");
    }

    if (pWinData->hptrIcon != NULLHANDLE) {
        WinDestroyPointer(pWinData->hptrIcon);
    }
    pWinData->hptrIcon = hptr;
    WinSendMsg(pWinData->hwndFrame, WM_SETICON, MPFROMLONG(hptr), 0);
    return true;
}

// Move/resize the frame so that its client area becomes the given SDL rectangle.
static void OS2_PlaceWindow(SDL_WindowData *pWinData, int x, int y, int w, int h, ULONG ulFlags)
{
    RECTL rectl;
    int dw, dh;

    OS2_GetDesktopSize(&dw, &dh);
    rectl.xLeft   = x;
    rectl.yTop    = dh - y;
    rectl.xRight  = x + w;
    rectl.yBottom = rectl.yTop - h;
    WinCalcFrameRect(pWinData->hwndFrame, &rectl, FALSE);
    WinSetWindowPos(pWinData->hwndFrame, HWND_TOP, rectl.xLeft, rectl.yBottom,
                    rectl.xRight - rectl.xLeft, rectl.yTop - rectl.yBottom, ulFlags);
}

static bool OS2_SetWindowPosition(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_WindowData *pWinData = window->internal;

    if ((window->flags & SDL_WINDOW_FULLSCREEN) != 0) {
        return true;    // SDL has stored it for when the window leaves fullscreen
    }
    OS2_PlaceWindow(pWinData, window->pending.x, window->pending.y, window->w, window->h,
                    SWP_MOVE);
    return true;
}

static void OS2_SetWindowSize(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_WindowData *pWinData = window->internal;

    // Keep the top-left corner of the client area where it is.
    OS2_PlaceWindow(pWinData, window->x, window->y, window->pending.w, window->pending.h,
                    SWP_SIZE | SWP_MOVE);
}

static void OS2_ShowWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_WindowData *pWinData = window->internal;

    pWinData->shown = true;
    // FCF_SHELLPOSITION would size the window at its first show: apply the SDL geometry in the same call.
    OS2_PlaceWindow(pWinData, window->x, window->y, window->w, window->h,
                    SWP_SIZE | SWP_MOVE | SWP_SHOW | SWP_ACTIVATE | SWP_ZORDER);
    WinSetActiveWindow(HWND_DESKTOP, pWinData->hwndFrame);
    WinFocusChange(HWND_DESKTOP, pWinData->hwnd, 0);
    // A frame buffer made while the window was hidden got an empty visible region, and PM
    // does not tell us again when the window appears: without this it stays black.
    WinSendMsg(pWinData->hwnd, WM_VRNENABLED, 0, 0);
}

static void OS2_HideWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    WinShowWindow(window->internal->hwndFrame, FALSE);
}

static void OS2_RaiseWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    WinSetWindowPos(window->internal->hwndFrame, HWND_TOP, 0, 0, 0, 0, SWP_ZORDER | SWP_ACTIVATE);
    WinSetActiveWindow(HWND_DESKTOP, window->internal->hwndFrame);
    WinFocusChange(HWND_DESKTOP, window->internal->hwnd, 0);
}

static void OS2_MaximizeWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    WinSetWindowPos(window->internal->hwndFrame, HWND_TOP, 0, 0, 0, 0, SWP_MAXIMIZE);
}

static void OS2_MinimizeWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    WinSetWindowPos(window->internal->hwndFrame, HWND_TOP, 0, 0, 0, 0, SWP_MINIMIZE | SWP_DEACTIVATE);
}

static void OS2_RestoreWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    // SWP_RESTORE alone leaves the window behind the others.
    WinSetWindowPos(window->internal->hwndFrame, HWND_TOP, 0, 0, 0, 0,
                    SWP_RESTORE | SWP_ZORDER | SWP_ACTIVATE);
}

static void OS2_SetWindowBordered(SDL_VideoDevice *_this, SDL_Window *window, bool bordered)
{
    SDL_WindowData *pWinData = window->internal;
    ULONG ulStyle = WinQueryWindowULong(pWinData->hwndFrame, QWL_STYLE);
    RECTL rectl;

    if (bordered) {
        ulStyle |= ((window->flags & SDL_WINDOW_RESIZABLE) != 0) ? FS_SIZEBORDER : FS_DLGBORDER;
    } else {
        ulStyle &= ~(FS_SIZEBORDER | FS_BORDER | FS_DLGBORDER);
    }

    // Save the client window position, change the frame, then restore the client position.
    WinQueryWindowRect(pWinData->hwnd, &rectl);
    WinMapWindowPoints(pWinData->hwnd, HWND_DESKTOP, (PPOINTL)&rectl, 2);

    WinSetWindowULong(pWinData->hwndFrame, QWL_STYLE, ulStyle);
    WinSendMsg(pWinData->hwndFrame, WM_UPDATEFRAME, MPFROMLONG(FCF_BORDER), 0);

    WinCalcFrameRect(pWinData->hwndFrame, &rectl, FALSE);
    WinSetWindowPos(pWinData->hwndFrame, HWND_TOP, rectl.xLeft, rectl.yBottom,
                    rectl.xRight - rectl.xLeft, rectl.yTop - rectl.yBottom,
                    SWP_SIZE | SWP_MOVE | SWP_NOADJUST);
}

static SDL_FullscreenResult OS2_SetWindowFullscreen(SDL_VideoDevice *_this, SDL_Window *window,
                                                    SDL_VideoDisplay *display, SDL_FullscreenOp fullscreen)
{
    SDL_WindowData *pWinData = window->internal;
    int dw, dh;

    OS2_GetDesktopSize(&dw, &dh);

    // SDL sends the fullscreen events itself.  Forwarding PM's messages here would
    // overwrite the windowed position it restores later.
    pWinData->ignoreGeometry = true;

    if (fullscreen == SDL_FULLSCREEN_OP_LEAVE) {
        RECTL rectl;

        OS2_PlaceWindow(pWinData, window->windowed.x, window->windowed.y,
                        window->windowed.w, window->windowed.h,
                        SWP_SIZE | SWP_MOVE | SWP_NOADJUST);
        // SDL does not report the restored size: without this the fullscreen surface stays.
        WinQueryWindowRect(pWinData->hwnd, &rectl);
        SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_RESIZED, rectl.xRight, rectl.yTop);
    } else {
        // Restore first, so WinCalcFrameRect() uses the normal frame.
        WinSetWindowPos(pWinData->hwndFrame, HWND_TOP, 0, 0, 0, 0, SWP_RESTORE);
        OS2_PlaceWindow(pWinData, 0, 0, dw, dh,
                        SWP_SIZE | SWP_MOVE | SWP_ZORDER | SWP_NOADJUST);
    }

    pWinData->ignoreGeometry = false;
    return SDL_FULLSCREEN_SUCCEEDED;
}

static bool OS2_SetWindowMouseGrab(SDL_VideoDevice *_this, SDL_Window *window, bool grabbed)
{
    SDL_WindowData *pWinData = window->internal;

    pWinData->grabbed = grabbed;
    if (grabbed && (window->flags & SDL_WINDOW_INPUT_FOCUS) != 0) {
        WinSetCapture(HWND_DESKTOP, pWinData->hwnd);
    } else if (!grabbed && !SDL_GetMouse()->relative_mode &&
               WinQueryCapture(HWND_DESKTOP) == pWinData->hwnd) {
        WinSetCapture(HWND_DESKTOP, NULLHANDLE);
    }
    return true;
}

// Frame buffer
static void OS2_DestroyWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_WindowData *pWinData = window->internal;

    if (pWinData && pWinData->pVOData) {
        OS2_SetVisibleRegion(pWinData, FALSE);
        pWinData->pOutput->VideoBufFree(pWinData->pVOData);
    }
}

static bool OS2_CreateWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window,
                                        SDL_PixelFormat *format, void **pixels, int *pitch)
{
    SDL_WindowData *pWinData = window->internal;
    SDL_VideoData *pVData = _this->internal;
    ULONG ulPitch = 0;
    SDL_PixelFormat fmt = OS2_GetPixelFormat(pVData->voInfo.ulBPP, pVData->voInfo.fccColorEncoding);

    if (fmt == SDL_PIXELFORMAT_UNKNOWN) {
        return SDL_SetError("Unsupported desktop color format");
    }

    *pixels = pWinData->pOutput->VideoBufAlloc(pWinData->pVOData, window->w, window->h,
                                               pVData->voInfo.ulBPP,
                                               pVData->voInfo.fccColorEncoding, &ulPitch);
    if (!*pixels) {
        return false;
    }

    *format = fmt;
    *pitch = (int)ulPitch;
    WinSendMsg(pWinData->hwnd, WM_VRNENABLED, 0, 0);
    return true;
}

static bool OS2_UpdateWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window,
                                        const SDL_Rect *rects, int numrects)
{
    SDL_WindowData *pWinData = window->internal;

    return pWinData->pOutput->Update(pWinData->pVOData, pWinData->hwnd, rects, (ULONG)numrects) ? true : false;
}

// Clipboard
static bool OS2_SetClipboardText(SDL_VideoDevice *_this, const char *text)
{
    SDL_VideoData *pVData = _this->internal;
    PSZ   pszClipboard;
    PSZ   pszText = text ? (PSZ)OS2_UTF8ToSys(text) : NULL;
    ULONG cbText;
    BOOL  fSuccess = FALSE;

    if (!pszText) {
        return false;
    }
    cbText = SDL_strlen((char *)pszText) + 1;

    if (DosAllocSharedMem((PPVOID)&pszClipboard, 0, cbText,
                          PAG_COMMIT | PAG_READ | PAG_WRITE | OBJ_GIVEABLE | OBJ_GETTABLE | OBJ_TILE) != NO_ERROR) {
        SDL_free(pszText);
        return SDL_SetError("DosAllocSharedMem() failed");
    }

    SDL_memcpy(pszClipboard, pszText, cbText);
    SDL_free(pszText);

    if (WinOpenClipbrd(pVData->hab)) {
        WinEmptyClipbrd(pVData->hab);
        fSuccess = WinSetClipbrdData(pVData->hab, (ULONG)pszClipboard, CF_TEXT, CFI_POINTER);
        WinCloseClipbrd(pVData->hab);
    }

    if (!fSuccess) {
        DosFreeMem(pszClipboard);
        return SDL_SetError("Cannot set the clipboard");
    }
    return true;
}

static char *OS2_GetClipboardText(SDL_VideoDevice *_this)
{
    SDL_VideoData *pVData = _this->internal;
    char *pszClipboard = NULL;

    if (WinOpenClipbrd(pVData->hab)) {
        pszClipboard = (char *)WinQueryClipbrdData(pVData->hab, CF_TEXT);
        if (pszClipboard) {
            pszClipboard = OS2_SysToUTF8(pszClipboard);
        }
        WinCloseClipbrd(pVData->hab);
    }

    return pszClipboard ? pszClipboard : SDL_strdup("");
}

static bool OS2_HasClipboardText(SDL_VideoDevice *_this)
{
    SDL_VideoData *pVData = _this->internal;
    PSZ pszClipboard;
    bool result;

    if (!WinOpenClipbrd(pVData->hab)) {
        return false;
    }
    pszClipboard = (PSZ)WinQueryClipbrdData(pVData->hab, CF_TEXT);
    result = (pszClipboard && *pszClipboard) ? true : false;
    WinCloseClipbrd(pVData->hab);
    return result;
}

// Video init/quit
static bool OS2_InitVideoSystem(SDL_VideoDevice *_this)
{
    SDL_VideoData *pVData = _this->internal;
    SDL_DisplayMode mode;
    PTIB tib;
    PPIB pib;

    // Allow Win* calls from a VIO session
    DosGetInfoBlocks(&tib, &pib);
    if (pib->pib_ultype == 2 || pib->pib_ultype == 0) {
        pib->pib_ultype = 3;    // Presentation Manager protect-mode session
    }

    pVData->hab = WinInitialize(0);
    pVData->hmq = WinCreateMsgQueue(pVData->hab, 0);
    if (pVData->hmq == NULLHANDLE) {
        return SDL_SetError("Message queue cannot be created.");
    }

    if (!WinRegisterClass(pVData->hab, WIN_CLIENT_CLASS, OS2_ClientProc,
                          CS_SIZEREDRAW | CS_MOVENOTIFY | CS_SYNCPAINT,
                          sizeof(SDL_WindowData *))) {
        WinDestroyMsgQueue(pVData->hmq);
        return SDL_SetError("Window class not successfully registered.");
    }

    pVData->pOutput = &voDive;
    if (!pVData->pOutput->QueryInfo(&pVData->voInfo)) {
        WinDestroyMsgQueue(pVData->hmq);
        return SDL_SetError("Video mode query failed.");
    }

    SDL_zero(mode);
    mode.format = OS2_GetPixelFormat(pVData->voInfo.ulBPP, pVData->voInfo.fccColorEncoding);
    mode.w = (int)pVData->voInfo.ulHorizResolution;
    mode.h = (int)pVData->voInfo.ulVertResolution;
    if (mode.format == SDL_PIXELFORMAT_UNKNOWN) {
        WinDestroyMsgQueue(pVData->hmq);
        return SDL_SetError("Unsupported desktop color format");
    }
    if (SDL_AddBasicVideoDisplay(&mode) == 0) {
        WinDestroyMsgQueue(pVData->hmq);
        return false;
    }

    OS2_InitMouse(_this);
    return true;
}

/* PM initialisation puts the x87 control word back to the OS/2 default
 * (0x0362), which unmasks the FPU exceptions the C runtime had masked: a
 * plain 0.0/0.0 in the application then ends in SIGFPE.  Keep whatever the
 * application had. */
static bool OS2_VideoInit(SDL_VideoDevice *_this)
{
    const unsigned int fpucw = _control87(0, 0);
    const bool result = OS2_InitVideoSystem(_this);

    _control87(fpucw, 0xFFFF);
    return result;
}

static void OS2_VideoQuit(SDL_VideoDevice *_this)
{
    SDL_VideoData *pVData = _this->internal;

    OS2_QuitMouse(_this);

    WinDestroyMsgQueue(pVData->hmq);
    WinTerminate(pVData->hab);
}

static void OS2_DeleteDevice(SDL_VideoDevice *device)
{
    SDL_free(device->internal);
    SDL_free(device);
}

static SDL_VideoDevice *OS2_CreateDevice(void)
{
    SDL_VideoDevice *device;
    SDL_VideoData *pVData;
    VIDEOOUTPUTINFO info;
    const unsigned int fpucw = _control87(0, 0);
    const bool have_dive = voDive.QueryInfo(&info);

    _control87(fpucw, 0xFFFF);  /* see OS2_VideoInit() */
    if (!have_dive) {
        return NULL;
    }

    device = (SDL_VideoDevice *)SDL_calloc(1, sizeof(SDL_VideoDevice));
    if (!device) {
        return NULL;
    }
    pVData = (SDL_VideoData *)SDL_calloc(1, sizeof(SDL_VideoData));
    if (!pVData) {
        SDL_free(device);
        return NULL;
    }
    device->internal = pVData;

    device->VideoInit = OS2_VideoInit;
    device->VideoQuit = OS2_VideoQuit;
    device->PumpEvents = OS2_PumpEvents;
    device->CreateSDLWindow = OS2_CreateWindow;
    device->DestroyWindow = OS2_DestroyWindow;
    device->SetWindowTitle = OS2_SetWindowTitle;
    device->SetWindowIcon = OS2_SetWindowIcon;
    device->SetWindowPosition = OS2_SetWindowPosition;
    device->SetWindowSize = OS2_SetWindowSize;
    device->ShowWindow = OS2_ShowWindow;
    device->HideWindow = OS2_HideWindow;
    device->RaiseWindow = OS2_RaiseWindow;
    device->MaximizeWindow = OS2_MaximizeWindow;
    device->MinimizeWindow = OS2_MinimizeWindow;
    device->RestoreWindow = OS2_RestoreWindow;
    device->SetWindowBordered = OS2_SetWindowBordered;
    device->SetWindowFullscreen = OS2_SetWindowFullscreen;
    device->SetWindowMouseGrab = OS2_SetWindowMouseGrab;
    device->CreateWindowFramebuffer = OS2_CreateWindowFramebuffer;
    device->UpdateWindowFramebuffer = OS2_UpdateWindowFramebuffer;
    device->DestroyWindowFramebuffer = OS2_DestroyWindowFramebuffer;
    device->SetClipboardText = OS2_SetClipboardText;
    device->GetClipboardText = OS2_GetClipboardText;
    device->HasClipboardText = OS2_HasClipboardText;
#ifdef SDL_VIDEO_OPENGL
    device->GL_LoadLibrary = OS2_GL_LoadLibrary;
    device->GL_GetProcAddress = OS2_GL_GetProcAddress;
    device->GL_UnloadLibrary = OS2_GL_UnloadLibrary;
    device->GL_CreateContext = OS2_GL_CreateContext;
    device->GL_MakeCurrent = OS2_GL_MakeCurrent;
    device->GL_SetSwapInterval = OS2_GL_SetSwapInterval;
    device->GL_GetSwapInterval = OS2_GL_GetSwapInterval;
    device->GL_SwapWindow = OS2_GL_SwapWindow;
    device->GL_DestroyContext = OS2_GL_DestroyContext;
#endif
    device->free = OS2_DeleteDevice;

    return device;
}

VideoBootStrap OS2_bootstrap = {
    OS2DRIVER_NAME, "SDL OS/2 video driver (PM + DIVE)",
    OS2_CreateDevice,
    OS2_ShowMessageBox,
    false
};

#endif // SDL_VIDEO_DRIVER_OS2
