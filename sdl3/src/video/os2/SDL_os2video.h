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
#ifndef SDL_os2video_h_
#define SDL_os2video_h_

#include "../SDL_sysvideo.h"
#include "../../core/os2/SDL_os2.h"

#define INCL_DOS
#define INCL_DOSERRORS
#define INCL_DOSPROCESS
#define INCL_WIN
#define INCL_GPI
#define INCL_OS2MM
#define INCL_DOSMEMMGR
#include <os2.h>

#include "SDL_os2output.h"

struct SDL_VideoData {
    HAB             hab;
    HMQ             hmq;
    OS2VIDEOOUTPUT *pOutput;    // video output routines (DIVE)
    VIDEOOUTPUTINFO voInfo;     // desktop pixel layout
};

struct SDL_WindowData {
    SDL_Window     *window;
    OS2VIDEOOUTPUT *pOutput;
    HWND            hwndFrame;
    HWND            hwnd;       // client
    PFNWP           fnUserWndProc;
    PFNWP           fnWndFrameProc;
    PVODATA         pVOData;
    HPOINTER        hptrIcon;
    LONG            lSkipWMMouseMove;
    bool            shown;          // SDL_ShowWindow() was done: only then forward WM_SHOW
    bool            minimized;      // PM parks a minimized frame: its size and position mean nothing
    bool            ignoreGeometry; // inside a creation or fullscreen change: ignore WM_SIZE and WM_MOVE
    bool            grabbed;        // mouse grabbed: keep the pointer inside the client area
#ifdef SDL_VIDEO_OPENGL
    PVOID           glPixels;       // the picture that OpenGL draws to, 32 bits, bottom line first
    int             glWidth;
    int             glHeight;
    bool            glInMemory;     // the picture on the screen is in glPixels
    bool            glShown;        // there has been one
    Uint64          glRefused;      // when the GPU could not show it, 0: it could
#endif
};

extern HPOINTER hptrCursor;
extern bool OS2_MouseIsCaptured(SDL_WindowData *pWinData);
extern void OS2_InitMouse(SDL_VideoDevice *_this);
extern void OS2_QuitMouse(SDL_VideoDevice *_this);

#endif // SDL_os2video_h_
