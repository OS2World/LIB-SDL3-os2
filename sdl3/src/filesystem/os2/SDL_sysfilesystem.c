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

#ifdef SDL_FILESYSTEM_OS2

// System dependent filesystem routines (OS/2). Based on the SDL2 OS/2 port.
// Directory enumeration, stat, rename, copy ... come from filesystem/posix (kLIBC).

#include "../SDL_sysfilesystem.h"
#include "../../core/os2/SDL_os2.h"

#define INCL_DOSFILEMGR
#define INCL_DOSPROCESS
#define INCL_DOSMODULEMGR
#define INCL_DOSERRORS
#include <os2.h>

static bool GetExePath(char *buf, size_t buflen)
{
    PTIB tib;
    PPIB pib;
    ULONG ulRC = DosGetInfoBlocks(&tib, &pib);

    if (ulRC != NO_ERROR) {
        return SDL_SetError("Can't get process information block (E%u)", (unsigned)ulRC);
    }
    ulRC = DosQueryModuleName(pib->pib_hmte, (ULONG)buflen, buf);
    if (ulRC != NO_ERROR) {
        return SDL_SetError("Can't query the module name (E%u)", (unsigned)ulRC);
    }
    return true;
}

char *SDL_SYS_GetBasePath(void)
{
    CHAR acBuf[CCHMAXPATH];
    char *pcEnd;

    if (!GetExePath(acBuf, sizeof(acBuf))) {
        return NULL;
    }

    pcEnd = SDL_strrchr(acBuf, '\\');
    if (pcEnd) {
        pcEnd[1] = '\0';
    } else if (acBuf[1] == ':') { // e.g. "C:FOO"
        acBuf[2] = '\0';
    } else {
        SDL_SetError("No path in module name");
        return NULL;
    }

    return OS2_SysToUTF8(acBuf);
}

char *SDL_SYS_GetExeName(void)
{
    CHAR acBuf[CCHMAXPATH];
    const char *name;

    if (!GetExePath(acBuf, sizeof(acBuf))) {
        return NULL;
    }
    name = SDL_strrchr(acBuf, '\\');
    name = name ? name + 1 : acBuf;
    return OS2_SysToUTF8(name);
}

char *SDL_SYS_GetPrefPath(const char *org, const char *app)
{
    const char *pszPath;
    char acBuf[CCHMAXPATH];
    char *pszOrg = NULL, *pszApp;
    int lPos;

    pszPath = SDL_getenv("HOME");
    if (!pszPath) {
        pszPath = SDL_getenv("ETC");
        if (!pszPath) {
            SDL_SetError("HOME or ETC environment not set");
            return NULL;
        }
    }

    if (!org || !*org) {
        lPos = SDL_snprintf(acBuf, sizeof(acBuf) - 1, "%s", pszPath);
    } else {
        pszOrg = OS2_UTF8ToSys(org);
        if (!pszOrg) {
            return NULL;
        }
        lPos = SDL_snprintf(acBuf, sizeof(acBuf) - 1, "%s\\%s", pszPath, pszOrg);
        SDL_free(pszOrg);
    }
    if (lPos < 0 || lPos >= (int)sizeof(acBuf) - 1) {
        SDL_SetError("Preference path is too long");
        return NULL;
    }
    DosCreateDir(acBuf, NULL);

    pszApp = OS2_UTF8ToSys(app);
    if (!pszApp) {
        return NULL;
    }
    {
        const int n = SDL_snprintf(&acBuf[lPos], sizeof(acBuf) - lPos - 2, "\\%s", pszApp);
        SDL_free(pszApp);
        if (n < 0 || n >= (int)sizeof(acBuf) - lPos - 2) {
            SDL_SetError("Preference path is too long");
            return NULL;
        }
        lPos += n;
    }
    DosCreateDir(acBuf, NULL);
    acBuf[lPos] = '\\';
    acBuf[lPos + 1] = '\0';

    return OS2_SysToUTF8(acBuf);
}

char *SDL_SYS_GetUserFolder(SDL_Folder folder)
{
    const char *home;
    char *result;
    size_t len;

    // OS/2 has no per-user "Documents", "Music" ... folders: only HOME is meaningful.
    if (folder != SDL_FOLDER_HOME) {
        SDL_SetError("OS/2 has no standard user folder for this request");
        return NULL;
    }
    home = SDL_getenv("HOME");
    if (!home) {
        SDL_SetError("No HOME environment variable available");
        return NULL;
    }
    len = SDL_strlen(home);
    result = (char *)SDL_malloc(len + 2);
    if (result) {
        SDL_memcpy(result, home, len);
        if (len == 0 || (result[len - 1] != '\\' && result[len - 1] != '/')) {
            result[len++] = '\\';
        }
        result[len] = '\0';
    }
    return result;
}

#endif // SDL_FILESYSTEM_OS2
