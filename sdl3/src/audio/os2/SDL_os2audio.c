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

#ifdef SDL_AUDIO_DRIVER_OS2

// OS/2 DART (Direct Audio RouTines) driver. Based on the SDL2 OS/2 port.

#include "../../core/os2/SDL_os2.h"
#include "SDL_os2audio.h"
#include <float.h>

#define MAX_DART_BUFFER 65536

/* MDM.DLL is loaded at run time: a static import would keep every SDL program from starting where
 * the multimedia system cannot initialize. */
typedef ULONG (APIENTRY *PFNMCISENDCOMMAND)(USHORT, USHORT, ULONG, PVOID, USHORT);
typedef ULONG (APIENTRY *PFNMCIGETERRORSTRING)(ULONG, PSZ, USHORT);
static HMODULE hmodMDM = NULLHANDLE;
static PFNMCISENDCOMMAND pfnMciSendCommand = NULL;
static PFNMCIGETERRORSTRING pfnMciGetErrorString = NULL;

static ULONG OS2AUDIO_GetEnvULong(const char *name, ULONG ulMax, ULONG ulDefault)
{
    const char *envval = SDL_getenv(name);
    char *end = NULL;
    unsigned long value;

    if (!envval) {
        return ulDefault;
    }
    value = SDL_strtoul(envval, &end, 10);
    return (end == envval || value > ulMax) ? ulDefault : (ULONG)value;
}

static bool OS2AUDIO_MCIError(const char *func, ULONG ulResult)
{
    CHAR acBuf[128];

    acBuf[0] = '\0';
    pfnMciGetErrorString(ulResult, (PSZ)acBuf, sizeof(acBuf));
    return SDL_SetError("[%s] %s (rc=%u)", func, acBuf, (unsigned)LOUSHORT(ulResult));
}

// A buffer is done: count it and wake the SDL audio thread.
static void OS2AUDIO_BufferDone(struct SDL_PrivateAudioData *hidden)
{
    if (SDL_AddAtomicInt(&hidden->ready, 1) >= (int)hidden->cMixBuffers) {
        SDL_SetAtomicInt(&hidden->ready, (int)hidden->cMixBuffers);  // SDL fell behind
    }
    DosPostEventSem(hidden->hevBuf);
}

static LONG APIENTRY OS2AUDIO_WriteCallback(ULONG ulStatus, PMCI_MIX_BUFFER pBuffer, ULONG ulFlags)
{
    SDL_AudioDevice *device = (SDL_AudioDevice *)pBuffer->ulUserParm;
    struct SDL_PrivateAudioData *hidden = device->hidden;

    if (hidden->ulState != 1 || ulFlags != MIX_WRITE_COMPLETE) {
        return 0;
    }

    // Queue the buffer again right away, so the stream never stops. SDL refills it before its turn.
    hidden->stMCIMixSetup.pmixWrite(hidden->stMCIMixSetup.ulMixHandle, pBuffer, 1);
    OS2AUDIO_BufferDone(hidden);
    return 1;
}

static LONG APIENTRY OS2AUDIO_ReadCallback(ULONG ulStatus, PMCI_MIX_BUFFER pBuffer, ULONG ulFlags)
{
    SDL_AudioDevice *device = (SDL_AudioDevice *)pBuffer->ulUserParm;
    struct SDL_PrivateAudioData *hidden = device->hidden;

    if (hidden->ulState != 1 || ulFlags != MIX_READ_COMPLETE) {
        return 0;
    }

    if (pBuffer == hidden->aMixBuffers) {
        hidden->stMCIMixSetup.pmixRead(hidden->stMCIMixSetup.ulMixHandle,
                                       hidden->aMixBuffers, hidden->cMixBuffers);
    }
    OS2AUDIO_BufferDone(hidden);
    return 1;
}

static void OS2AUDIO_EnumDevices(SDL_AudioDevice **default_playback, SDL_AudioDevice **default_recording)
{
    MCI_SYSINFO_PARMS     stSysInfo;
    MCI_SYSINFO_LOGDEVICE stLogDevice;
    MCI_GETDEVCAPS_PARMS  stDevCaps;
    MCI_OPEN_PARMS        stOpen;
    MCI_GENERIC_PARMS     stGeneric;
    CHAR acBuf[256];
    ULONG ulDevices, ulNumber;

    SDL_zero(stSysInfo);
    acBuf[0] = '\0';
    stSysInfo.pszReturn    = (PSZ)acBuf;
    stSysInfo.ulRetSize    = sizeof(acBuf);
    stSysInfo.usDeviceType = MCI_DEVTYPE_AUDIO_AMPMIX;
    if (LOUSHORT(pfnMciSendCommand(0, MCI_SYSINFO, MCI_WAIT | MCI_SYSINFO_QUANTITY, &stSysInfo, 0)) != MCIERR_SUCCESS) {
        return;
    }
    ulDevices = SDL_strtoul(acBuf, NULL, 10);

    for (ulNumber = 1; ulNumber <= ulDevices; ulNumber++) {
        SDL_AudioDevice *device;
        char *name;

        // Install name of the device
        stSysInfo.ulNumber     = ulNumber;
        stSysInfo.pszReturn    = (PSZ)acBuf;
        stSysInfo.ulRetSize    = sizeof(acBuf);
        stSysInfo.usDeviceType = MCI_DEVTYPE_AUDIO_AMPMIX;
        if (LOUSHORT(pfnMciSendCommand(0, MCI_SYSINFO, MCI_WAIT | MCI_SYSINFO_INSTALLNAME, &stSysInfo, 0)) != MCIERR_SUCCESS) {
            continue;
        }

        // Product description
        SDL_zero(stLogDevice);
        SDL_strlcpy((char *)stLogDevice.szInstallName, acBuf, MAX_DEVICE_NAME);
        stSysInfo.ulItem = MCI_SYSINFO_QUERY_DRIVER;
        stSysInfo.pSysInfoParm = &stLogDevice;
        if (LOUSHORT(pfnMciSendCommand(0, MCI_SYSINFO, MCI_WAIT | MCI_SYSINFO_ITEM, &stSysInfo, 0)) != MCIERR_SUCCESS) {
            continue;
        }

        name = OS2_SysToUTF8((char *)stLogDevice.szProductInfo);
        device = SDL_AddAudioDevice(false, name ? name : (char *)stLogDevice.szProductInfo, NULL, (void *)ulNumber);
        if (!*default_playback) {
            *default_playback = device;
        }

        // Only the waveaudio device tied to the amp mixer can tell whether it records.
        SDL_zero(stOpen);
        stOpen.pszDeviceType = (PSZ)MAKEULONG(MCI_DEVTYPE_WAVEFORM_AUDIO, LOUSHORT(ulNumber));
        if (LOUSHORT(pfnMciSendCommand(0, MCI_OPEN, MCI_WAIT | MCI_OPEN_TYPE_ID | MCI_OPEN_SHAREABLE, &stOpen, 0)) == MCIERR_SUCCESS) {
            SDL_zero(stDevCaps);
            stDevCaps.ulItem = MCI_GETDEVCAPS_CAN_RECORD;
            if (LOUSHORT(pfnMciSendCommand(stOpen.usDeviceID, MCI_GETDEVCAPS, MCI_WAIT | MCI_GETDEVCAPS_ITEM, &stDevCaps, 0)) == MCIERR_SUCCESS &&
                stDevCaps.ulReturn) {
                device = SDL_AddAudioDevice(true, name ? name : (char *)stLogDevice.szProductInfo, NULL, (void *)(ulNumber | 0x80000000));
                if (!*default_recording) {
                    *default_recording = device;
                }
            }
            SDL_zero(stGeneric);
            pfnMciSendCommand(stOpen.usDeviceID, MCI_CLOSE, MCI_WAIT, &stGeneric, 0);
        }
        SDL_free(name);
    }
}

// Wait until a buffer can be filled or drained.
static bool OS2AUDIO_Wait(struct SDL_PrivateAudioData *hidden)
{
    ULONG ulCount;

    while (hidden->ulState == 1) {
        DosResetEventSem(hidden->hevBuf, &ulCount);
        if (SDL_GetAtomicInt(&hidden->ready) > 0) {
            break;
        }
        if (DosWaitEventSem(hidden->hevBuf, 5000) != NO_ERROR) {
            debug_os2("DART buffer wait timed out");
            break;
        }
    }
    return true;
}

static bool OS2AUDIO_WaitDevice(SDL_AudioDevice *device)
{
    return OS2AUDIO_Wait(device->hidden);
}

static Uint8 *OS2AUDIO_GetDeviceBuf(SDL_AudioDevice *device, int *buffer_size)
{
    struct SDL_PrivateAudioData *hidden = device->hidden;

    return (Uint8 *)hidden->aMixBuffers[hidden->iNext].pBuffer;
}

static bool OS2AUDIO_PlayDevice(SDL_AudioDevice *device, const Uint8 *buffer, int buflen)
{
    struct SDL_PrivateAudioData *hidden = device->hidden;

    hidden->iNext = (hidden->iNext + 1) % hidden->cMixBuffers;

    if (hidden->ulState == 0) {
        if (hidden->iNext == 0) {   // every buffer is filled: start the amp mixer
            ULONG ulRC;

            SDL_SetAtomicInt(&hidden->ready, 0);
            hidden->ulState = 1;
            ulRC = hidden->stMCIMixSetup.pmixWrite(hidden->stMCIMixSetup.ulMixHandle,
                                                   hidden->aMixBuffers, hidden->cMixBuffers);
            if (ulRC != MCIERR_SUCCESS) {
                return OS2AUDIO_MCIError("mixWrite", ulRC);
            }
        }
    } else if (SDL_AddAtomicInt(&hidden->ready, -1) <= 0) {
        SDL_SetAtomicInt(&hidden->ready, 0);
    }
    return true;
}

static bool OS2AUDIO_WaitRecordingDevice(SDL_AudioDevice *device)
{
    struct SDL_PrivateAudioData *hidden = device->hidden;

    if (hidden->ulState == 0) {
        ULONG ulRC;

        hidden->ulState = 1;
        ulRC = hidden->stMCIMixSetup.pmixRead(hidden->stMCIMixSetup.ulMixHandle,
                                              hidden->aMixBuffers, hidden->cMixBuffers);
        if (ulRC != MCIERR_SUCCESS) {
            return OS2AUDIO_MCIError("mixRead", ulRC);
        }
    }
    return OS2AUDIO_Wait(hidden);
}

static int OS2AUDIO_RecordDevice(SDL_AudioDevice *device, void *buffer, int buflen)
{
    struct SDL_PrivateAudioData *hidden = device->hidden;
    PMCI_MIX_BUFFER pMixBuffer;
    int len;

    if (SDL_GetAtomicInt(&hidden->ready) <= 0) {
        return 0;
    }
    pMixBuffer = &hidden->aMixBuffers[hidden->iNext];
    len = SDL_min((int)pMixBuffer->ulBufferLength, buflen);
    SDL_memcpy(buffer, pMixBuffer->pBuffer, len);
    hidden->iNext = (hidden->iNext + 1) % hidden->cMixBuffers;
    SDL_AddAtomicInt(&hidden->ready, -1);
    return len;
}

static void OS2AUDIO_FlushRecording(SDL_AudioDevice *device)
{
    struct SDL_PrivateAudioData *hidden = device->hidden;

    while (SDL_GetAtomicInt(&hidden->ready) > 0) {
        hidden->iNext = (hidden->iNext + 1) % hidden->cMixBuffers;
        SDL_AddAtomicInt(&hidden->ready, -1);
    }
}

static void OS2AUDIO_CloseMCI(SDL_AudioDevice *device)
{
    struct SDL_PrivateAudioData *hidden = device->hidden;
    MCI_GENERIC_PARMS stGeneric;

    if (!hidden) {
        return;
    }

    hidden->ulState = 2;

    if (hidden->usDeviceId != (USHORT)~0) {
        SDL_zero(stGeneric);
        pfnMciSendCommand(hidden->usDeviceId, MCI_STOP, MCI_WAIT, &stGeneric, 0);

        if (hidden->stMCIMixSetup.ulBitsPerSample != 0) {
            pfnMciSendCommand(hidden->usDeviceId, MCI_MIXSETUP, MCI_WAIT | MCI_MIXSETUP_DEINIT,
                           &hidden->stMCIMixSetup, 0);
        }
        if (hidden->cMixBuffers != 0) {
            MCI_BUFFER_PARMS stBuffer;

            SDL_zero(stBuffer);
            stBuffer.ulBufferSize = hidden->aMixBuffers[0].ulBufferLength;
            stBuffer.ulNumBuffers = hidden->cMixBuffers;
            stBuffer.pBufList     = hidden->aMixBuffers;
            pfnMciSendCommand(hidden->usDeviceId, MCI_BUFFER, MCI_WAIT | MCI_DEALLOCATE_MEMORY, &stBuffer, 0);
        }
        pfnMciSendCommand(hidden->usDeviceId, MCI_CLOSE, MCI_WAIT, &stGeneric, 0);
    }

    if (hidden->hevBuf != NULLHANDLE) {
        DosCloseEventSem(hidden->hevBuf);
    }
    SDL_free(hidden);
    device->hidden = NULL;
}

static bool OS2AUDIO_OpenMCI(SDL_AudioDevice *device)
{
    struct SDL_PrivateAudioData *hidden;
    MCI_AMP_OPEN_PARMS stAmpOpen;
    MCI_BUFFER_PARMS stBuffer;
    ULONG ulRC, ulIdx;
    ULONG ulNumber = (ULONG)device->handle & 0x7FFFFFFF;
    int framesize, max_frames;

    hidden = (struct SDL_PrivateAudioData *)SDL_calloc(1, sizeof(*hidden));
    if (!hidden) {
        return false;
    }
    device->hidden = hidden;
    hidden->usDeviceId = (USHORT)~0;

    ulRC = DosCreateEventSem(NULL, &hidden->hevBuf, 0, FALSE);
    if (ulRC != NO_ERROR) {
        return SDL_SetError("DosCreateEventSem() failed, rc=%u", (unsigned)ulRC);
    }

    SDL_zero(stAmpOpen);
    stAmpOpen.pszDeviceType = (PSZ)MAKEULONG(MCI_DEVTYPE_AUDIO_AMPMIX, LOUSHORT(ulNumber));
    ulRC = pfnMciSendCommand(0, MCI_OPEN,
                          OS2AUDIO_GetEnvULong("SDL_AUDIO_SHARE", 1, 0) ?
                          MCI_WAIT | MCI_OPEN_TYPE_ID | MCI_OPEN_SHAREABLE :
                          MCI_WAIT | MCI_OPEN_TYPE_ID,
                          &stAmpOpen, 0);
    if (LOUSHORT(ulRC) != MCIERR_SUCCESS) {
        return OS2AUDIO_MCIError("MCI_OPEN", ulRC);
    }
    hidden->usDeviceId = stAmpOpen.usDeviceID;

    if (device->recording) {
        MCI_CONNECTOR_PARMS stConnector;
        MCI_AMP_SET_PARMS stAmpSet;
        ULONG fLineIn = OS2AUDIO_GetEnvULong("SDL_AUDIO_LINEIN", 1, 0);

        SDL_zero(stConnector);
        stConnector.ulConnectorType = fLineIn ? MCI_LINE_IN_CONNECTOR : MCI_MICROPHONE_CONNECTOR;
        pfnMciSendCommand(hidden->usDeviceId, MCI_CONNECTOR,
                       MCI_WAIT | MCI_ENABLE_CONNECTOR | MCI_CONNECTOR_TYPE, &stConnector, 0);

        // Do not monitor the input on the speakers
        SDL_zero(stAmpSet);
        stAmpSet.ulItem = MCI_AMP_SET_MONITOR;
        pfnMciSendCommand(hidden->usDeviceId, MCI_SET, MCI_WAIT | MCI_SET_OFF | MCI_SET_ITEM, &stAmpSet, 0);

        stAmpSet.ulLevel = OS2AUDIO_GetEnvULong("SDL_AUDIO_RECVOL", 100, 90);
        stAmpSet.ulItem  = MCI_AMP_SET_AUDIO;
        stAmpSet.ulAudio = MCI_SET_AUDIO_ALL;
        stAmpSet.ulValue = fLineIn ? MCI_LINE_IN_CONNECTOR : MCI_MICROPHONE_CONNECTOR;
        pfnMciSendCommand(hidden->usDeviceId, MCI_SET,
                       MCI_WAIT | MCI_SET_AUDIO | MCI_AMP_SET_GAIN, &stAmpSet, 0);
    }

    // DART takes 8 or 16 bit PCM, mono or stereo. SDL converts for everything else.
    if (device->spec.format != SDL_AUDIO_U8) {
        device->spec.format = SDL_AUDIO_S16LE;
    }
    device->spec.channels = (device->spec.channels > 1) ? 2 : 1;
    device->spec.freq = SDL_clamp(device->spec.freq, 8000, 48000);

    hidden->stMCIMixSetup.ulFormatTag     = MCI_WAVE_FORMAT_PCM;
    hidden->stMCIMixSetup.ulBitsPerSample = SDL_AUDIO_BITSIZE(device->spec.format);
    hidden->stMCIMixSetup.ulSamplesPerSec = device->spec.freq;
    hidden->stMCIMixSetup.ulChannels      = device->spec.channels;
    hidden->stMCIMixSetup.ulDeviceType    = MCI_DEVTYPE_WAVEFORM_AUDIO;
    if (device->recording) {
        hidden->stMCIMixSetup.ulFormatMode = MCI_RECORD;
        hidden->stMCIMixSetup.pmixEvent    = OS2AUDIO_ReadCallback;
    } else {
        hidden->stMCIMixSetup.ulFormatMode = MCI_PLAY;
        hidden->stMCIMixSetup.pmixEvent    = OS2AUDIO_WriteCallback;
    }

    ulRC = pfnMciSendCommand(hidden->usDeviceId, MCI_MIXSETUP, MCI_WAIT | MCI_MIXSETUP_INIT,
                          &hidden->stMCIMixSetup, 0);
    if (LOUSHORT(ulRC) != MCIERR_SUCCESS && device->spec.freq > 44100) {
        device->spec.freq = 44100;
        hidden->stMCIMixSetup.ulSamplesPerSec = 44100;
        ulRC = pfnMciSendCommand(hidden->usDeviceId, MCI_MIXSETUP, MCI_WAIT | MCI_MIXSETUP_INIT,
                              &hidden->stMCIMixSetup, 0);
    }
    if (LOUSHORT(ulRC) != MCIERR_SUCCESS) {
        hidden->stMCIMixSetup.ulBitsPerSample = 0;
        return OS2AUDIO_MCIError("MCI_MIXSETUP", ulRC);
    }

    framesize = SDL_AUDIO_FRAMESIZE(device->spec);
    max_frames = (MAX_DART_BUFFER / 2) / framesize;
    device->sample_frames = SDL_clamp(device->sample_frames, 128, max_frames);
    SDL_UpdatedAudioDeviceFormat(device);

    SDL_zero(stBuffer);
    stBuffer.ulBufferSize = device->buffer_size;
    stBuffer.ulNumBuffers = NUM_BUFFERS;
    stBuffer.pBufList     = hidden->aMixBuffers;
    ulRC = pfnMciSendCommand(hidden->usDeviceId, MCI_BUFFER, MCI_WAIT | MCI_ALLOCATE_MEMORY, &stBuffer, 0);
    if (LOUSHORT(ulRC) != MCIERR_SUCCESS) {
        return OS2AUDIO_MCIError("MCI_BUFFER", ulRC);
    }
    hidden->cMixBuffers = stBuffer.ulNumBuffers;
    if (stBuffer.ulBufferSize != (ULONG)device->buffer_size) {
        device->sample_frames = stBuffer.ulBufferSize / framesize;
        SDL_UpdatedAudioDeviceFormat(device);
    }

    for (ulIdx = 0; ulIdx < hidden->cMixBuffers; ulIdx++) {
        hidden->aMixBuffers[ulIdx].ulFlags        = 0;
        hidden->aMixBuffers[ulIdx].ulBufferLength = device->buffer_size;
        hidden->aMixBuffers[ulIdx].ulUserParm     = (ULONG)device;
        SDL_memset(hidden->aMixBuffers[ulIdx].pBuffer, device->silence_value, device->buffer_size);
    }

    return true;
}

static bool OS2AUDIO_LoadMDM(void)
{
    CHAR acError[260];
    PFN pfnSend = NULL, pfnError = NULL;

    if (pfnMciSendCommand) {
        return true;
    }
    // Without MMBASE the multimedia system crashes while initializing, and stays broken until a reboot.
    if (!SDL_getenv("MMBASE")) {
        return SDL_SetError("MMBASE is not set: the multimedia system is not available");
    }
    if (DosLoadModule((PSZ)acError, sizeof(acError), "MDM", &hmodMDM) != NO_ERROR) {
        return SDL_SetError("Cannot load MDM.DLL");
    }
    if (DosQueryProcAddr(hmodMDM, 0, "mciSendCommand", &pfnSend) != NO_ERROR ||
        DosQueryProcAddr(hmodMDM, 0, "mciGetErrorString", &pfnError) != NO_ERROR) {
        DosFreeModule(hmodMDM);
        hmodMDM = NULLHANDLE;
        return SDL_SetError("MDM.DLL entry points not found");
    }
    pfnMciSendCommand = (PFNMCISENDCOMMAND)pfnSend;
    pfnMciGetErrorString = (PFNMCIGETERRORSTRING)pfnError;
    return true;
}

/* Loading and calling the multimedia system may change the x87 control word of
 * the calling thread, which belongs to the application: put it back. */
static void OS2AUDIO_DetectDevices(SDL_AudioDevice **default_playback, SDL_AudioDevice **default_recording)
{
    const unsigned int fpucw = _control87(0, 0);

    OS2AUDIO_EnumDevices(default_playback, default_recording);
    _control87(fpucw, 0xFFFF);
}

static bool OS2AUDIO_OpenDevice(SDL_AudioDevice *device)
{
    const unsigned int fpucw = _control87(0, 0);
    const bool result = OS2AUDIO_OpenMCI(device);

    _control87(fpucw, 0xFFFF);
    return result;
}

static void OS2AUDIO_CloseDevice(SDL_AudioDevice *device)
{
    const unsigned int fpucw = _control87(0, 0);

    OS2AUDIO_CloseMCI(device);
    _control87(fpucw, 0xFFFF);
}

static bool OS2AUDIO_Init(SDL_AudioDriverImpl *impl)
{
    const unsigned int fpucw = _control87(0, 0);
    const bool loaded = OS2AUDIO_LoadMDM();

    _control87(fpucw, 0xFFFF);
    if (!loaded) {
        return false;
    }

    impl->DetectDevices       = OS2AUDIO_DetectDevices;
    impl->OpenDevice          = OS2AUDIO_OpenDevice;
    impl->WaitDevice          = OS2AUDIO_WaitDevice;
    impl->GetDeviceBuf        = OS2AUDIO_GetDeviceBuf;
    impl->PlayDevice          = OS2AUDIO_PlayDevice;
    impl->WaitRecordingDevice = OS2AUDIO_WaitRecordingDevice;
    impl->RecordDevice        = OS2AUDIO_RecordDevice;
    impl->FlushRecording      = OS2AUDIO_FlushRecording;
    impl->CloseDevice         = OS2AUDIO_CloseDevice;
    impl->HasRecordingSupport = true;

    return true;
}

AudioBootStrap OS2AUDIO_bootstrap = {
    "dart", "OS/2 DART", OS2AUDIO_Init, false, false
};

#endif // SDL_AUDIO_DRIVER_OS2
