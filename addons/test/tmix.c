#include <stdlib.h>
#include <SDL3_mixer/SDL_mixer.h>
#include "common.h"

static void decode(MIX_Mixer *mixer, const char *file, int required)
{
    MIX_Audio *a = MIX_LoadAudio(mixer, file, true);
    SDL_AudioSpec spec = { SDL_AUDIO_UNKNOWN, 0, 0 };
    Sint64 frames = 0;
    if (!a && !required) { printf("  skip %s: %s\n", file, SDL_GetError()); return; }
    if (a) { frames = MIX_GetAudioDuration(a); MIX_GetAudioFormat(a, &spec); }
    CHECK(a && frames > 1000, "decode %-11s %d Hz %d ch %ld ms", file, spec.freq, spec.channels,
          (long)(a ? MIX_AudioFramesToMS(a, frames) : 0));
    MIX_DestroyAudio(a);
}

/* tracker module: must go through libxmp and render something audible */
static void module(const char *file)
{
    static const SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, 44100 };
    static Sint16 buf[4096];
    MIX_Mixer *m = MIX_CreateMixer(&spec);
    MIX_Audio *a = MIX_LoadAudio(m, file, false);
    MIX_Track *t = MIX_CreateTrack(m);
    const char *type = NULL;
    long ms = 0, peak = 0, bytes = 0, last = 0, rendered = 0;
    int i, n;
    Uint64 t0 = SDL_GetTicks();
    if (a) {
        type = SDL_GetStringProperty(MIX_GetAudioProperties(a), "SDL_mixer.metadata.xmp.type", NULL);
        ms = (long)MIX_AudioFramesToMS(a, MIX_GetAudioDuration(a));
        MIX_SetTrackAudio(t, a);
        MIX_PlayTrack(t, 0);
        for (n = 0; n < 215; n++) {     /* about 10 seconds */
            int got = MIX_Generate(m, buf, sizeof(buf));
            if (got <= 0) break;
            bytes += got;
            for (i = 0; i < 4096; i++) { if (abs(buf[i]) > peak) peak = abs(buf[i]); if (n >= 193 && abs(buf[i]) > last) last = abs(buf[i]); }
        }
    }
    rendered = (long)(SDL_GetTicks() - t0);
    printf("       %ld bytes (10 s = 1764000), peak in the last second %ld, position %ld frames\n", bytes, last,
           (long)MIX_GetTrackPlaybackPosition(t));
    CHECK(a && type && peak > 1000 && last > 500 && bytes >= 1760000, "module %s: %s, %ld ms, peak %ld, 10 s rendered in %ld ms", file,
          type ? type : SDL_GetError(), ms, peak, rendered);
    MIX_DestroyTrack(t);
    MIX_DestroyAudio(a);
    MIX_DestroyMixer(m);
}

int main(void)
{
    MIX_Mixer *mixer;
    MIX_Audio *a;
    MIX_Track *track;
    Uint64 t0;
    int i;

    setvbuf(stdout, NULL, _IONBF, 0);
    CHECK(MIX_Init(), "MIX_Init");
    printf("SDL_mixer %d, decoders:", MIX_Version());
    for (i = 0; i < MIX_GetNumAudioDecoders(); i++) printf(" %s", MIX_GetAudioDecoder(i));
    printf("\n");
    mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    CHECK(mixer != NULL, "open mixer on the sound device");
    if (!mixer) return RESULT();
    decode(mixer, "splash.wav", 1);
    decode(mixer, "music.mp3", 1);
    decode(mixer, "splash.flac", 1);
    decode(mixer, "test.ogg", 0);
    {
        int count = 0;
        char **files = SDL_GlobDirectory("mods", NULL, 0, &count);
        /* optional: put your own .mod/.xm files in mods\ */
        if (count == 0) printf("  skip modules: no files in mods\n");
        else CHECK(1, "%d module files", count);
        for (i = 0; i < count; i++) {
            char path[300];
            snprintf(path, sizeof(path), "mods/%s", files[i]);
            module(path);
        }
        SDL_free(files);
        if (count > 0) {
        char path[300];
        char **f = SDL_GlobDirectory("mods", NULL, 0, NULL);
        snprintf(path, sizeof(path), "mods/%s", f[0]);
        SDL_free(f);
        a = MIX_LoadAudio(mixer, path, false);
        track = MIX_CreateTrack(mixer);
        CHECK(a && MIX_SetTrackAudio(track, a) && MIX_PlayTrack(track, 0), "play a module on the sound device");
        SDL_Delay(4000);
        CHECK(MIX_TrackPlaying(track) && MIX_GetTrackPlaybackPosition(track) > 44100, "still playing after 4 s, %ld frames in",
              (long)MIX_GetTrackPlaybackPosition(track));
        MIX_DestroyTrack(track);
        MIX_DestroyAudio(a);
        }
    }
    a = MIX_LoadAudio(mixer, "splash.wav", true);
    track = MIX_CreateTrack(mixer);
    CHECK(a && track && MIX_SetTrackAudio(track, a) && MIX_PlayTrack(track, 0), "play a track");
    t0 = SDL_GetTicks();
    while (MIX_TrackPlaying(track) && SDL_GetTicks() - t0 < 15000) SDL_Delay(50);
    if (a) {
        long want = (long)MIX_AudioFramesToMS(a, MIX_GetAudioDuration(a));
        long got = (long)(SDL_GetTicks() - t0);
        CHECK(got > want / 2 && got < want * 2 + 500, "track finished in %ld ms (sound is %ld ms)", got, want);
    }
    MIX_DestroyTrack(track);
    MIX_DestroyAudio(a);
    MIX_DestroyMixer(mixer);
    MIX_Quit();
    return RESULT();
}
