/* Phase 3 test: list audio devices, play a 440 Hz tone, optionally record. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <SDL3/SDL.h>

int main(int argc, char **argv)
{
    SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, 44100 }, got;
    SDL_AudioDeviceID *ids;
    SDL_AudioStream *st;
    static Sint16 wave[44100 * 2];
    int i, n = 0, frames = 0, total, secs = 3;
    Uint64 t0, t1;

    setvbuf(stdout, NULL, _IONBF, 0);
    if (!SDL_Init(SDL_INIT_AUDIO)) { printf("SDL_Init failed: %s\n", SDL_GetError()); return 1; }
    printf("audio driver: %s\n", SDL_GetCurrentAudioDriver());
    ids = SDL_GetAudioPlaybackDevices(&n);
    for (i = 0; i < n; i++) printf("playback %d: %s\n", i, SDL_GetAudioDeviceName(ids[i]));
    SDL_free(ids);
    ids = SDL_GetAudioRecordingDevices(&n);
    for (i = 0; i < n; i++) printf("recording %d: %s\n", i, SDL_GetAudioDeviceName(ids[i]));
    SDL_free(ids);

    st = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (!st) { printf("open playback failed: %s\n", SDL_GetError()); return 2; }
    SDL_GetAudioDeviceFormat(SDL_GetAudioStreamDevice(st), &got, &frames);
    printf("device: %s %d Hz %d ch, %d frames\n", SDL_GetAudioFormatName(got.format), got.freq, got.channels, frames);
    for (i = 0; i < 44100; i++) {
        Sint16 v = (Sint16)(8000 * sin(i * 2.0 * 3.14159265358979 * 440 / 44100));
        wave[i * 2] = wave[i * 2 + 1] = v;
    }
    for (i = 0; i < secs; i++) SDL_PutAudioStreamData(st, wave, sizeof(wave));
    SDL_FlushAudioStream(st);
    total = SDL_GetAudioStreamQueued(st);
    printf("queued %d bytes (%d s)\n", total, secs);
    t0 = SDL_GetTicks();
    SDL_ResumeAudioStreamDevice(st);
    while (SDL_GetAudioStreamQueued(st) > 0 && SDL_GetTicks() - t0 < 15000) {
        SDL_Delay(250);
        printf("  t=%d ms queued=%d\n", (int)(SDL_GetTicks() - t0), SDL_GetAudioStreamQueued(st));
    }
    t1 = SDL_GetTicks();
    printf("drained in %d ms (expected about %d), left=%d\n", (int)(t1 - t0), secs * 1000, SDL_GetAudioStreamQueued(st));
    SDL_Delay(300);
    SDL_DestroyAudioStream(st);
    printf("playback closed\n");

    if (argc > 1 && !strcmp(argv[1], "rec")) {
        static char buf[65536];
        int got_bytes = 0, r;
        st = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_RECORDING, &spec, NULL, NULL);
        if (!st) { printf("open recording failed: %s\n", SDL_GetError()); }
        else {
            SDL_ResumeAudioStreamDevice(st);
            t0 = SDL_GetTicks();
            while (SDL_GetTicks() - t0 < 3000) {
                r = SDL_GetAudioStreamData(st, buf, sizeof(buf));
                if (r > 0) got_bytes += r;
                SDL_Delay(50);
            }
            printf("recorded %d bytes in 3 s (expected about %d)\n", got_bytes, 44100 * 4 * 3);
            SDL_DestroyAudioStream(st);
        }
    }
    SDL_Quit();
    printf("RESULT: DONE\n");
    return 0;
}
