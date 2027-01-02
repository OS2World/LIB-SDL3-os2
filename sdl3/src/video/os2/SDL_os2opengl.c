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

#if defined(SDL_VIDEO_DRIVER_OS2) && defined(SDL_VIDEO_OPENGL)

/* OpenGL through OSMesa8.dll (Mesa for OS/2).  It draws with the GPU if one of its backends knows it, otherwise with
 * the CPU.  The DLL is loaded when the first window with SDL_WINDOW_OPENGL is made; without it everything else works.
 *
 * Mesa draws into a picture of its own.  A finished one goes to the window in one of two ways: the GPU copies it there
 * (os2_mesa_present, OSMesa8.dll 0.10.17 or later), or it goes through memory and GpiDrawBits.
 *
 * Environment: SDL_OPENGL_LIBRARY=dll     another DLL than OSMESA8
 *              SDL_OS2_OPENGL_DIRECT=0    always through memory
 */
#include "SDL_os2video.h"
#include "SDL_os2opengl.h"
#include "../../events/SDL_windowevents_c.h"

// From GL/osmesa.h
#define OSMESA_BGRA                  0x1
#define OSMESA_FORMAT                0x22
#define OSMESA_DEPTH_BITS            0x30
#define OSMESA_STENCIL_BITS          0x31
#define OSMESA_PROFILE               0x33
#define OSMESA_CORE_PROFILE          0x34
#define OSMESA_COMPAT_PROFILE        0x35
#define OSMESA_CONTEXT_MAJOR_VERSION 0x36
#define OSMESA_CONTEXT_MINOR_VERSION 0x37
#define OS2_GL_UNSIGNED_BYTE         0x1401

#define MAX_PARTS 64

typedef struct osmesa_context *OSMesaContext;

struct SDL_GLContextState {
    OSMesaContext mesa;
};

static struct {
    SDL_SharedObject *dll;      // stays loaded until the program ends: threads and the GPU belong to it
    OSMesaContext (*CreateContextAttribs)(const int *attribs, OSMesaContext share);
    void (*DestroyContext)(OSMesaContext context);
    unsigned char (*MakeCurrent)(OSMesaContext context, void *buffer, unsigned type, int width, int height);
    SDL_FunctionPointer (*GetProcAddress)(const char *name);
    int (*Present)(const int *rects, int count);
    void (*Finish)(void);
} mesa;

/* OpenGL computes with values that are not finite, which must not raise exceptions.  PM and Gpi may unmask those, so they
 * are masked before each call of Mesa.  The program gets its own setting back at the end. */
static void OS2_GL_MaskFPU(void)
{
    unsigned short cw;

    __asm__ __volatile__("fnstcw %0" : "=m"(cw));
    if ((cw & 0x3f) != 0x3f) {
        cw |= 0x3f;
        __asm__ __volatile__("fnclex; fldcw %0" : : "m"(cw));
    }
}

static unsigned short OS2_GL_GetFPU(void)
{
    unsigned short cw;

    __asm__ __volatile__("fnstcw %0" : "=m"(cw));
    return cw;
}

static void OS2_GL_SetFPU(const unsigned short *cw)
{
    __asm__ __volatile__("fnclex; fldcw %0" : : "m"(*cw));
}

// For the beginning of a function: the setting from here comes back when it returns
#define KEEP_FPU const unsigned short fpucw __attribute__((cleanup(OS2_GL_SetFPU))) = OS2_GL_GetFPU()

bool OS2_GL_LoadLibrary(SDL_VideoDevice *_this, const char *path)
{
    KEEP_FPU;
    if (!path) {
        path = SDL_GetHint(SDL_HINT_OPENGL_LIBRARY);
    }
    if (!path || !*path) {
        path = "OSMESA8";
    }

    if (!mesa.dll) {
        SDL_SharedObject *dll = SDL_LoadObject(path);

        OS2_GL_MaskFPU();
        if (!dll) {
            return false;
        }
        mesa.CreateContextAttribs = (OSMesaContext (*)(const int *, OSMesaContext))SDL_LoadFunction(dll, "OSMesaCreateContextAttribs");
        mesa.DestroyContext = (void (*)(OSMesaContext))SDL_LoadFunction(dll, "OSMesaDestroyContext");
        mesa.MakeCurrent = (unsigned char (*)(OSMesaContext, void *, unsigned, int, int))SDL_LoadFunction(dll, "OSMesaMakeCurrent");
        mesa.GetProcAddress = (SDL_FunctionPointer (*)(const char *))SDL_LoadFunction(dll, "OSMesaGetProcAddress");
        if (!mesa.CreateContextAttribs || !mesa.DestroyContext || !mesa.MakeCurrent || !mesa.GetProcAddress ||
            !(mesa.Finish = (void (*)(void))mesa.GetProcAddress("glFinish"))) {
            SDL_UnloadObject(dll);
            return SDL_SetError("%s is not Mesa for OS/2 (OSMesa8.dll)", path);
        }
        mesa.Present = NULL;
        if (SDL_GetHintBoolean("SDL_OS2_OPENGL_DIRECT", true)) {
            // Older versions do not have it: no error.
            mesa.Present = (int (*)(const int *, int))SDL_LoadFunction(dll, "os2_mesa_present");
            SDL_ClearError();
        }
        mesa.dll = dll;
    }

    _this->gl_config.dll_handle = mesa.dll;
    SDL_strlcpy(_this->gl_config.driver_path, path, sizeof(_this->gl_config.driver_path));
    return true;
}

void OS2_GL_UnloadLibrary(SDL_VideoDevice *_this)
{
    _this->gl_config.dll_handle = NULL;
}

SDL_FunctionPointer OS2_GL_GetProcAddress(SDL_VideoDevice *_this, const char *proc)
{
    return mesa.dll ? mesa.GetProcAddress(proc) : NULL;
}

static void OS2_GL_ClientSize(SDL_WindowData *data, int *w, int *h)
{
    RECTL rectl;

    if (!WinQueryWindowRect(data->hwnd, &rectl)) {
        rectl.xLeft = rectl.yBottom = rectl.xRight = rectl.yTop = 0;
    }
    // Mesa needs at least one pixel.
    *w = SDL_max((int)(rectl.xRight - rectl.xLeft), 1);
    *h = SDL_max((int)(rectl.yTop - rectl.yBottom), 1);
}

// Lets the context draw to the picture of the window, as large as the window is now.
static bool OS2_GL_Bind(SDL_WindowData *data, SDL_GLContext context)
{
    int w = data->glWidth, h = data->glHeight;
    PVOID pixels = data->glPixels;

    if (!pixels || !data->minimized) {
        OS2_GL_ClientSize(data, &w, &h);
    }
    if (!pixels || w != data->glWidth || h != data->glHeight) {
        // Below 512 MB, as Gpi may hand it to drivers
        ULONG rc = DosAllocMem(&pixels, (ULONG)w * h * 4, PAG_COMMIT | PAG_READ | PAG_WRITE);
        if (rc != NO_ERROR) {
            return SDL_SetError("No memory for an OpenGL window of %dx%d, rc = %u", w, h, (unsigned)rc);
        }
    }

    OS2_GL_MaskFPU();
    if (!mesa.MakeCurrent(context->mesa, pixels, OS2_GL_UNSIGNED_BYTE, w, h)) {
        if (pixels != data->glPixels) {
            DosFreeMem(pixels);
        }
        return SDL_SetError("Mesa cannot draw to a picture of %dx%d", w, h);
    }

    if (pixels != data->glPixels) {
        if (data->glPixels) {
            DosFreeMem(data->glPixels);     // Mesa no longer needs it now
        }
        data->glPixels = pixels;
        data->glWidth = w;
        data->glHeight = h;
        data->glInMemory = false;
    }
    return true;
}

static void OS2_GL_MakeNothingCurrent(void)
{
    OS2_GL_MaskFPU();
    mesa.MakeCurrent(NULL, NULL, 0, 0, 0);
}

SDL_GLContext OS2_GL_CreateContext(SDL_VideoDevice *_this, SDL_Window *window)
{
    const int major = _this->gl_config.major_version, minor = _this->gl_config.minor_version;
    const int profile = _this->gl_config.profile_mask;
    const bool modern = major > 3 || (major == 3 && minor >= 2);    // below 3.2 there are no profiles
    const int core = (profile == SDL_GL_CONTEXT_PROFILE_CORE && modern) ? OSMESA_CORE_PROFILE : OSMESA_COMPAT_PROFILE;
    SDL_GLContext previous = SDL_GL_GetCurrentContext();
    SDL_GLContext context;
    int attribs[] = {
        OSMESA_FORMAT, OSMESA_BGRA,
        OSMESA_DEPTH_BITS, _this->gl_config.depth_size <= 0 ? 0 : _this->gl_config.depth_size > 24 ? 32 : 24,
        OSMESA_STENCIL_BITS, _this->gl_config.stencil_size > 0 ? 8 : 0,
        OSMESA_PROFILE, core,
        OSMESA_CONTEXT_MAJOR_VERSION, major,
        OSMESA_CONTEXT_MINOR_VERSION, minor,
        0, 0
    };
    OSMesaContext share = NULL;
    KEEP_FPU;

    if (profile == SDL_GL_CONTEXT_PROFILE_ES) {
        SDL_SetError("There is no OpenGL ES on OS/2");
        return NULL;
    }
    if (_this->gl_config.share_with_current_context && previous) {
        share = previous->mesa;
    }

    context = (SDL_GLContext)SDL_calloc(1, sizeof(*context));
    if (!context) {
        return NULL;
    }

    OS2_GL_MaskFPU();
    // Mesa gives the version that was asked for or a higher one.
    context->mesa = mesa.CreateContextAttribs(attribs, share);
    if (!context->mesa && !profile && modern) {
        // Some GPUs have the higher versions only with the core profile, and the program did not say which one it wants.
        attribs[7] = OSMESA_CORE_PROFILE;
        context->mesa = mesa.CreateContextAttribs(attribs, share);
    }
    if (!context->mesa) {
        SDL_free(context);
        SDL_SetError("OpenGL %d.%d is not available", major, minor);
        return NULL;
    }

    if (!OS2_GL_Bind(window->internal, context)) {
        SDL_Window *previous_window = SDL_GL_GetCurrentWindow();

        mesa.DestroyContext(context->mesa);
        SDL_free(context);
        if (previous && previous_window) {
            char *error = SDL_strdup(SDL_GetError());
            OS2_GL_Bind(previous_window->internal, previous);
            SDL_SetError("%s", error ? error : "");
            SDL_free(error);
        }
        return NULL;
    }
    return context;
}

bool OS2_GL_MakeCurrent(SDL_VideoDevice *_this, SDL_Window *window, SDL_GLContext context)
{
    KEEP_FPU;

    if (!context || !window) {
        if (mesa.dll) {
            OS2_GL_MakeNothingCurrent();
        }
        return true;
    }
    return OS2_GL_Bind(window->internal, context);
}

bool OS2_GL_DestroyContext(SDL_VideoDevice *_this, SDL_GLContext context)
{
    KEEP_FPU;

    OS2_GL_MaskFPU();
    mesa.DestroyContext(context->mesa);
    SDL_free(context);
    return true;
}

// There is no way to wait for the screen.  SDL's renderers then count the time themselves.
bool OS2_GL_SetSwapInterval(SDL_VideoDevice *_this, int interval)
{
    return interval == 0 ? true : SDL_Unsupported();
}

bool OS2_GL_GetSwapInterval(SDL_VideoDevice *_this, int *interval)
{
    *interval = 0;
    return true;
}

/* The visible parts of the window for os2_mesa_present, six numbers each: x and y in the picture, x and y on the screen,
 * width, height, all from the top left corner.  -1 if they are not known or the window has another size than the picture. */
static int OS2_GL_VisibleParts(SDL_WindowData *data, int *part)
{
    POINTL at = { 0, 0 };   // the bottom left corner of the window
    int    w, h, count = -1;
    HPS    hps;
    HRGN   hrgn;

    OS2_GL_ClientSize(data, &w, &h);
    if (w != data->glWidth || h != data->glHeight ||
        !WinMapWindowPoints(data->hwnd, HWND_DESKTOP, &at, 1)) {
        return -1;
    }
    hps = WinGetPS(data->hwnd);
    if (hps == NULLHANDLE) {
        return -1;
    }

    hrgn = GpiCreateRegion(hps, 0, NULL);
    if (hrgn != NULLHANDLE && hrgn != RGN_ERROR) {
        LONG    kind = WinQueryVisibleRegion(data->hwnd, hrgn);
        RECTL   rects[MAX_PARTS];
        RGNRECT ctl;

        SDL_zero(ctl);
        ctl.ircStart = 1;
        ctl.crc = MAX_PARTS;
        ctl.ulDirection = RECTDIR_LFRT_TOPBOT;
        if (kind == RGN_NULL) {
            count = 0;
        } else if ((kind == RGN_RECT || kind == RGN_COMPLEX) &&
                   GpiQueryRegionRects(hps, hrgn, NULL, &ctl, rects) && ctl.crcReturned < MAX_PARTS) {
            const LONG cx = WinQuerySysValue(HWND_DESKTOP, SV_CXSCREEN);
            const LONG cy = WinQuerySysValue(HWND_DESKTOP, SV_CYSCREEN);
            ULONG i;

            count = 0;
            for (i = 0; i < ctl.crcReturned; i++) {
                // neither outside of the picture nor outside of the screen
                const LONG x0 = SDL_max(SDL_max(rects[i].xLeft, 0), -at.x);
                const LONG y0 = SDL_max(SDL_max(rects[i].yBottom, 0), -at.y);
                const LONG x1 = SDL_min(SDL_min(rects[i].xRight, w), cx - at.x);
                const LONG y1 = SDL_min(SDL_min(rects[i].yTop, h), cy - at.y);

                if (x1 <= x0 || y1 <= y0) {
                    continue;
                }
                *part++ = x0;
                *part++ = h - y1;
                *part++ = at.x + x0;
                *part++ = cy - (at.y + y1);
                *part++ = x1 - x0;
                *part++ = y1 - y0;
                count++;
            }
        }
        GpiDestroyRegion(hps, hrgn);
    }
    WinReleasePS(hps);
    return count;
}

// The picture in memory to the window.  If that has another size meanwhile, the top left corner stays where it is.
static void OS2_GL_DrawPixels(SDL_WindowData *data, HPS hps)
{
    BITMAPINFOHEADER2 bmh;
    POINTL points[4];
    int w, h;

    OS2_GL_ClientSize(data, &w, &h);
    SDL_zero(bmh);
    bmh.cbFix = sizeof(bmh);
    bmh.cx = data->glWidth;
    bmh.cy = data->glHeight;
    bmh.cPlanes = 1;
    bmh.cBitCount = 32;

    points[0].x = 0;                            // on the screen, both corners included
    points[0].y = h - data->glHeight;
    points[1].x = data->glWidth - 1;
    points[1].y = h - 1;
    points[2].x = points[2].y = 0;              // in the picture, the second corner not included
    points[3].x = data->glWidth;
    points[3].y = data->glHeight;
    GpiDrawBits(hps, data->glPixels, (PBITMAPINFO2)&bmh, 4, points, ROP_SRCCOPY, BBO_IGNORE);
}

// 1: the GPU has put the picture into the window, 0: it cannot, -1: not now.  After 0 and -1 it is in memory.
static int OS2_GL_PresentDirect(SDL_WindowData *data)
{
    int parts[6 * MAX_PARTS];
    int result = -1;

    if (WinLockVisRegions(HWND_DESKTOP, TRUE)) {    // no window moves in between
        const int count = OS2_GL_VisibleParts(data, parts);

        OS2_GL_MaskFPU();
        if (count >= 0) {
            result = mesa.Present(parts, count) == 1;
        }
        WinLockVisRegions(HWND_DESKTOP, FALSE);
    }
    if (result < 0) {
        OS2_GL_MaskFPU();
        mesa.Present(NULL, 0);
    }
    return result;
}

bool OS2_GL_SwapWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_WindowData *data = window->internal;
    int way = 0, w, h;
    KEEP_FPU;

    OS2_GL_MaskFPU();
    mesa.Finish();      // the picture gets into memory here, unless the GPU has shown the last one

    // If the GPU has refused, do not ask it for every picture: that would be copied each time then.
    if (mesa.Present && !(data->glRefused && SDL_GetTicks() - data->glRefused < 250)) {
        way = OS2_GL_PresentDirect(data);
        data->glRefused = way == 0 ? SDL_GetTicks() : 0;
    }
    if (way != 1) {
        HPS hps = WinGetPS(data->hwnd);

        if (hps != NULLHANDLE) {
            OS2_GL_DrawPixels(data, hps);
            WinReleasePS(hps);
        }
    }
    data->glInMemory = way != 1;
    data->glShown = true;

    if (!data->minimized) {
        OS2_GL_ClientSize(data, &w, &h);
        if (w != data->glWidth || h != data->glHeight) {
            return OS2_GL_Bind(data, SDL_GL_GetCurrentContext());
        }
    }
    return true;
}

// The window has got another size: the next picture should have it already.
void OS2_GL_WindowResized(SDL_WindowData *data)
{
    SDL_GLContext context;
    KEEP_FPU;

    if (data->glPixels && SDL_GL_GetCurrentWindow() == data->window &&
        (context = SDL_GL_GetCurrentContext()) != NULL) {
        int w, h;

        OS2_GL_ClientSize(data, &w, &h);
        if (w != data->glWidth || h != data->glHeight) {
            OS2_GL_Bind(data, context);
        }
    }
}

// WM_PAINT
void OS2_GL_Paint(SDL_WindowData *data)
{
    RECTL rectl;
    KEEP_FPU;
    HPS   hps = WinBeginPaint(data->hwnd, NULLHANDLE, &rectl);

    if (data->glInMemory) {
        OS2_GL_DrawPixels(data, hps);
    } else if (!data->glShown) {
        WinFillRect(hps, &rectl, CLR_BLACK);
    }
    WinEndPaint(hps);
    if (!data->glInMemory && data->glShown) {
        SDL_SendWindowEvent(data->window, SDL_EVENT_WINDOW_EXPOSED, 0, 0);    // only the program can draw it again
    }
}

void OS2_GL_DestroyWindow(SDL_WindowData *data)
{
    if (data->glPixels) {
        DosFreeMem(data->glPixels);
        data->glPixels = NULL;
    }
}

#endif // SDL_VIDEO_DRIVER_OS2 && SDL_VIDEO_OPENGL
