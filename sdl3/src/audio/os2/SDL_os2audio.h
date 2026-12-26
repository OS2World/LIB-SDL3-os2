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

#ifndef SDL_os2audio_h_
#define SDL_os2audio_h_

#include "../SDL_sysaudio.h"

#define INCL_OS2MM
#define INCL_DOS
#define INCL_DOSERRORS
#define INCL_DOSMODULEMGR
#include <os2.h>
#include <os2me.h>

#define NUM_BUFFERS 3

struct SDL_PrivateAudioData
{
    USHORT              usDeviceId;
    MCI_MIXSETUP_PARMS  stMCIMixSetup;
    HEV                 hevBuf;
    SDL_AtomicInt       ready;      // buffers to be filled (playback) or drained (recording)
    ULONG               iNext;      // next buffer for SDL to fill or drain
    volatile ULONG      ulState;    // 0 = not started, 1 = running, 2 = closing
    ULONG               cMixBuffers;
    MCI_MIX_BUFFER      aMixBuffers[NUM_BUFFERS];
};

#endif // SDL_os2audio_h_
