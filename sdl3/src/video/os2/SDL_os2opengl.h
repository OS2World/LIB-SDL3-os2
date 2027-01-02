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
#ifndef SDL_os2opengl_h_
#define SDL_os2opengl_h_

#include "SDL_os2video.h"

#ifdef SDL_VIDEO_OPENGL

extern bool OS2_GL_LoadLibrary(SDL_VideoDevice *_this, const char *path);
extern SDL_FunctionPointer OS2_GL_GetProcAddress(SDL_VideoDevice *_this, const char *proc);
extern void OS2_GL_UnloadLibrary(SDL_VideoDevice *_this);
extern SDL_GLContext OS2_GL_CreateContext(SDL_VideoDevice *_this, SDL_Window *window);
extern bool OS2_GL_MakeCurrent(SDL_VideoDevice *_this, SDL_Window *window, SDL_GLContext context);
extern bool OS2_GL_SetSwapInterval(SDL_VideoDevice *_this, int interval);
extern bool OS2_GL_GetSwapInterval(SDL_VideoDevice *_this, int *interval);
extern bool OS2_GL_SwapWindow(SDL_VideoDevice *_this, SDL_Window *window);
extern bool OS2_GL_DestroyContext(SDL_VideoDevice *_this, SDL_GLContext context);

extern void OS2_GL_WindowResized(SDL_WindowData *data);
extern void OS2_GL_Paint(SDL_WindowData *data);
extern void OS2_GL_DestroyWindow(SDL_WindowData *data);

#endif // SDL_VIDEO_OPENGL

#endif // SDL_os2opengl_h_
