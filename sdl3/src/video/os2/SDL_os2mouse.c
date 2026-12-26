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

#include "SDL_os2video.h"
#include "../../events/SDL_mouse_c.h"
#include "SDL_os2util.h"

HPOINTER hptrCursor = NULLHANDLE;

static SDL_Cursor *OS2_CreateCursorFromPointer(HPOINTER hptr)
{
    SDL_Cursor *cursor = (SDL_Cursor *)SDL_calloc(1, sizeof(SDL_Cursor));

    if (!cursor) {
        WinDestroyPointer(hptr);
        return NULL;
    }
    cursor->internal = (SDL_CursorData *)hptr;
    return cursor;
}

static SDL_Cursor *OS2_CreateCursor(SDL_Surface *surface, int hot_x, int hot_y)
{
    ULONG    ulMaxW = WinQuerySysValue(HWND_DESKTOP, SV_CXPOINTER);
    ULONG    ulMaxH = WinQuerySysValue(HWND_DESKTOP, SV_CYPOINTER);
    HPOINTER hptr;

    if ((ULONG)surface->w > ulMaxW || (ULONG)surface->h > ulMaxH) {
        SDL_SetError("Cursor image is %d x %d, maximum allowed is %u x %u",
                     surface->w, surface->h, (unsigned int)ulMaxW, (unsigned int)ulMaxH);
        return NULL;
    }

    hptr = utilCreatePointer(surface, hot_x, ulMaxH - hot_y - 1);
    if (hptr == NULLHANDLE) {
        return NULL;
    }
    return OS2_CreateCursorFromPointer(hptr);
}

static SDL_Cursor *OS2_CreateSystemCursor(SDL_SystemCursor id)
{
    LONG     lSysId;
    HPOINTER hptr;

    switch (id) {
    case SDL_SYSTEM_CURSOR_DEFAULT:     lSysId = SPTR_ARROW;    break;
    case SDL_SYSTEM_CURSOR_TEXT:        lSysId = SPTR_TEXT;     break;
    case SDL_SYSTEM_CURSOR_WAIT:        lSysId = SPTR_WAIT;     break;
    case SDL_SYSTEM_CURSOR_PROGRESS:    lSysId = SPTR_WAIT;     break;
    case SDL_SYSTEM_CURSOR_CROSSHAIR:   lSysId = SPTR_MOVE;     break;
    case SDL_SYSTEM_CURSOR_NWSE_RESIZE:
    case SDL_SYSTEM_CURSOR_NW_RESIZE:
    case SDL_SYSTEM_CURSOR_SE_RESIZE:   lSysId = SPTR_SIZENWSE; break;
    case SDL_SYSTEM_CURSOR_NESW_RESIZE:
    case SDL_SYSTEM_CURSOR_NE_RESIZE:
    case SDL_SYSTEM_CURSOR_SW_RESIZE:   lSysId = SPTR_SIZENESW; break;
    case SDL_SYSTEM_CURSOR_EW_RESIZE:
    case SDL_SYSTEM_CURSOR_E_RESIZE:
    case SDL_SYSTEM_CURSOR_W_RESIZE:    lSysId = SPTR_SIZEWE;   break;
    case SDL_SYSTEM_CURSOR_NS_RESIZE:
    case SDL_SYSTEM_CURSOR_N_RESIZE:
    case SDL_SYSTEM_CURSOR_S_RESIZE:    lSysId = SPTR_SIZENS;   break;
    case SDL_SYSTEM_CURSOR_MOVE:        lSysId = SPTR_MOVE;     break;
    case SDL_SYSTEM_CURSOR_NOT_ALLOWED: lSysId = SPTR_ILLEGAL;  break;
    case SDL_SYSTEM_CURSOR_POINTER:     lSysId = SPTR_ARROW;    break;
    default:
        SDL_SetError("Unknown system cursor id %d", (int)id);
        return NULL;
    }

    // On eCS/ArcaOS fCopy=TRUE/FALSE gives different "wait" icons.
    hptr = WinQuerySysPointer(HWND_DESKTOP, lSysId, id == SDL_SYSTEM_CURSOR_WAIT);
    if (hptr == NULLHANDLE) {
        SDL_SetError("Cannot load OS/2 system pointer %d", (int)lSysId);
        return NULL;
    }

    return OS2_CreateCursorFromPointer(hptr);
}

static void OS2_FreeCursor(SDL_Cursor *cursor)
{
    HPOINTER hptr = (HPOINTER)cursor->internal;

    if (hptr == hptrCursor) {
        hptrCursor = WinQuerySysPointer(HWND_DESKTOP, SPTR_ARROW, TRUE);
    }
    WinDestroyPointer(hptr);
    SDL_free(cursor);
}

static bool OS2_ShowCursor(SDL_Cursor *cursor)
{
    hptrCursor = cursor ? (HPOINTER)cursor->internal : NULLHANDLE;
    if (SDL_GetMouseFocus() != NULL) {
        WinSetPointer(HWND_DESKTOP, hptrCursor);
    }
    return true;
}

static bool OS2_WarpMouse(SDL_Window *window, float x, float y)
{
    SDL_WindowData *pWinData = window->internal;
    POINTL pointl;

    pointl.x = (LONG)x;
    pointl.y = window->h - (LONG)y - 1;
    WinMapWindowPoints(pWinData->hwnd, HWND_DESKTOP, &pointl, 1);
    pWinData->lSkipWMMouseMove++;
    WinSetPointerPos(HWND_DESKTOP, pointl.x, pointl.y);
    SDL_SendMouseMotion(0, window, SDL_GLOBAL_MOUSE_ID, false, x, y);
    return true;
}

static bool OS2_WarpMouseGlobal(float x, float y)
{
    WinSetPointerPos(HWND_DESKTOP, (LONG)x,
                     WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN) - (LONG)y - 1);
    return true;
}

static bool OS2_CaptureMouse(SDL_Window *window)
{
    return WinSetCapture(HWND_DESKTOP, window ? window->internal->hwnd : NULLHANDLE) ? true : false;
}

static SDL_MouseButtonFlags OS2_GetGlobalMouseState(float *x, float *y)
{
    POINTL pointl;
    SDL_MouseButtonFlags res;

    WinQueryPointerPos(HWND_DESKTOP, &pointl);
    *x = (float)pointl.x;
    *y = (float)(WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN) - pointl.y - 1);

    res = (WinGetKeyState(HWND_DESKTOP, VK_BUTTON1) & 0x8000) ? SDL_BUTTON_LMASK : 0;
    if (WinGetKeyState(HWND_DESKTOP, VK_BUTTON2) & 0x8000) {
        res |= SDL_BUTTON_RMASK;
    }
    if (WinGetKeyState(HWND_DESKTOP, VK_BUTTON3) & 0x8000) {
        res |= SDL_BUTTON_MMASK;
    }
    return res;
}

static bool OS2_SetRelativeMouseMode(bool enabled)
{
    SDL_Window *window = SDL_GetKeyboardFocus();

    if (window && window->internal) {
        SDL_WindowData *pWinData = window->internal;

        if (enabled) {
            POINTL pointl;

            pointl.x = window->w / 2;
            pointl.y = window->h / 2;
            WinMapWindowPoints(pWinData->hwnd, HWND_DESKTOP, &pointl, 1);
            pWinData->lSkipWMMouseMove++;
            WinSetPointerPos(HWND_DESKTOP, pointl.x, pointl.y);
            WinSetCapture(HWND_DESKTOP, pWinData->hwnd);
        } else if (!pWinData->grabbed) {
            WinSetCapture(HWND_DESKTOP, NULLHANDLE);
        }
    }
    return true;
}

void OS2_InitMouse(SDL_VideoDevice *_this)
{
    SDL_Mouse *mouse = SDL_GetMouse();

    mouse->CreateCursor        = OS2_CreateCursor;
    mouse->CreateSystemCursor  = OS2_CreateSystemCursor;
    mouse->ShowCursor          = OS2_ShowCursor;
    mouse->FreeCursor          = OS2_FreeCursor;
    mouse->WarpMouse           = OS2_WarpMouse;
    mouse->WarpMouseGlobal     = OS2_WarpMouseGlobal;
    mouse->SetRelativeMouseMode = OS2_SetRelativeMouseMode;
    mouse->CaptureMouse        = OS2_CaptureMouse;
    mouse->GetGlobalMouseState = OS2_GetGlobalMouseState;

    SDL_SetDefaultCursor(OS2_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT));
    if (hptrCursor == NULLHANDLE) {
        hptrCursor = WinQuerySysPointer(HWND_DESKTOP, SPTR_ARROW, TRUE);
    }
}

void OS2_QuitMouse(SDL_VideoDevice *_this)
{
    // The default cursor is released by SDL_QuitMouse().
}

#endif // SDL_VIDEO_DRIVER_OS2
