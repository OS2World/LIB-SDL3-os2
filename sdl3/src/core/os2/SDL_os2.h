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

/* OS/2 helpers shared by the platform layer. Based on the SDL2 OS/2 port by Andrey Vasilkin. */

#ifndef SDL_os2_h_
#define SDL_os2_h_

#include "SDL_internal.h"

#ifdef OS2DEBUG
#include <stdio.h>
#define debug_os2(s, ...) printf("%s(): " s "\n", __func__, ##__VA_ARGS__)
#else
#define debug_os2(s, ...) do {} while (0)
#endif

/* SDL strings are UTF-8, the OS/2 system strings are in the process code page. */
#include "geniconv/geniconv.h"
#define OS2_SysToUTF8(S) StrUTF8New(1, (S), SDL_strlen((S)) + 1)
#define OS2_UTF8ToSys(S) StrUTF8New(0, (char *)(S), SDL_strlen((S)) + 1)

#endif /* SDL_os2_h_ */
