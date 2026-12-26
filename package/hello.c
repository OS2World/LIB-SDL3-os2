/* Open a window, play a short tone, wait for the window to be closed or ESC. */
#include <math.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

int main(int argc, char **argv)
{
    static Sint16 tone[22050];
    const SDL_AudioSpec spec = { SDL_AUDIO_S16, 1, 44100 };
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_AudioStream *stream;
    Uint64 start;
    bool quit = false;
    int i;

    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_CreateWindowAndRenderer("SDL3 on OS/2", 480, 320, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SDL3", SDL_GetError(), NULL);
        return 1;
    }

    /* Sound is optional: the program still runs without it. */
    stream = SDL_InitSubSystem(SDL_INIT_AUDIO) ?
             SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL) : NULL;
    if (stream) {
        for (i = 0; i < 22050; i++) {
            tone[i] = (Sint16)(6000 * sin(i * 6.28318530717958 * 440 / 44100));
        }
        SDL_PutAudioStreamData(stream, tone, sizeof(tone));
        SDL_ResumeAudioStreamDevice(stream);
    } else {
        SDL_Log("no sound: %s", SDL_GetError());
    }

    SDL_Log("SDL %d, video %s, audio %s", SDL_GetVersion(), SDL_GetCurrentVideoDriver(),
            stream ? SDL_GetCurrentAudioDriver() : "none");

    start = SDL_GetTicks();
    while (!quit) {
        SDL_Event event;
        SDL_FRect box = { 20.0f, 20.0f, 100.0f, 60.0f };

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)) {
                quit = true;
            }
        }
        if (argc > 1 && SDL_GetTicks() - start > (Uint64)SDL_atoi(argv[1]) * 1000) {
            quit = true;    /* optional argument: close after that many seconds */
        }
        SDL_SetRenderDrawColor(renderer, 20, 30, 80, 255);
        SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer, 240, 160, 0, 255);
        SDL_RenderFillRect(renderer, &box);
        SDL_RenderDebugText(renderer, 20.0f, 100.0f, "Press ESC to quit");
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    SDL_Quit();
    SDL_Log("done");
    return 0;
}
