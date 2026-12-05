#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <sys/ioctl.h>

#define MAX_JOYS 8
#define RATE 44100

static SDL_AudioDeviceID audio = 0;

static int test_audio(void)
{
    SDL_AudioSpec want, have;

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) {
        printf("Audio init ERROR: %s\n", SDL_GetError());
        return -1;
    }

    printf("Audio driver: %s\n",
           SDL_GetCurrentAudioDriver());

    SDL_zero(want);

    want.freq = RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 1024;

    audio = SDL_OpenAudioDevice(
        NULL, 0, &want, &have, 0);

    if (!audio) {
        printf("Audio open ERROR: %s\n", SDL_GetError());
        return -1;
    }

    printf("Audio: %d Hz, format 0x%04x, channels %d, samples %d\n",
           have.freq, have.format,
           have.channels, have.samples);

    int frames = RATE * 2;
    Sint16 *pcm = SDL_malloc(frames * 2 * sizeof(Sint16));

    if (!pcm) return -1;

    for (int i = 0; i < frames; i++) {
        double t = (double)i / RATE;
        double hz = t < 1.0 ? 440.0 : 660.0;
        double phase = t - (int)t;
        double gain = 1.0;

        if (phase < 0.02)
            gain = phase / 0.02;

        if (phase > 0.80)
            gain = SDL_max(0.0, (0.85 - phase) / 0.05);

        Sint16 value = (Sint16)(
            SDL_sin(6.283185307 * hz * t)
            * 2400.0 * gain);

        pcm[i * 2] = value;
        pcm[i * 2 + 1] = value;
    }

    int result = SDL_QueueAudio(
        audio, pcm, frames * 2 * sizeof(Sint16));

    SDL_free(pcm);

    if (result < 0) {
        printf("Audio queue ERROR: %s\n", SDL_GetError());
        return -1;
    }

    SDL_PauseAudioDevice(audio, 0);

    puts("Audio playback started: 440 Hz / 660 Hz");

    return 0;
}

int main(void)
{
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;

    SDL_Joystick *joy[MAX_JOYS] = {0};
    SDL_GameController *pad[MAX_JOYS] = {0};

    int raw = -1;
    int rc = 1;
    int audio_ok = 0;
    int input_ok = 0;
    int activity = 0;

    setvbuf(stdout, NULL, _IONBF, 0);

    puts("=== SDL2 PowerVR Device Test ===");

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) < 0)
        goto error;

    printf("Video driver: %s\n",
           SDL_GetCurrentVideoDriver());

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);

    window = SDL_CreateWindow(
        "Device Test", 0, 0, 640, 480,
        SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);

    if (!window) goto error;

    renderer = SDL_CreateRenderer(
        window, -1,
        SDL_RENDERER_ACCELERATED |
        SDL_RENDERER_PRESENTVSYNC);

    if (!renderer) goto error;

    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) == 0) {
        int count = SDL_NumJoysticks();

        printf("Joysticks detected: %d\n", count);

        for (int i = 0; i < count && i < MAX_JOYS; i++) {
            char guid[64];

            joy[i] = SDL_JoystickOpen(i);

            if (!joy[i]) {
                printf("Joystick %d ERROR: %s\n",
                       i, SDL_GetError());
                continue;
            }

            input_ok = 1;

            SDL_JoystickGetGUIDString(
                SDL_JoystickGetGUID(joy[i]),
                guid, sizeof(guid));

            printf("\nJoystick %d: %s\n",
                   i, SDL_JoystickName(joy[i]));

            printf("GUID: %s\n", guid);
            printf("Axes: %d\n",
                   SDL_JoystickNumAxes(joy[i]));
            printf("Buttons: %d\n",
                   SDL_JoystickNumButtons(joy[i]));
            printf("Hats: %d\n",
                   SDL_JoystickNumHats(joy[i]));
            printf("Rumble: %s\n",
                   SDL_JoystickHasRumble(joy[i])
                   ? "YES" : "NO");

            printf("GameController: %s\n",
                   SDL_IsGameController(i)
                   ? "YES" : "NO");

            if (SDL_IsGameController(i)) {
                pad[i] = SDL_GameControllerOpen(i);

                if (pad[i]) {
                    char *mapping =
                        SDL_GameControllerMapping(pad[i]);

                    if (mapping) {
                        printf("Mapping: %s\n", mapping);
                        SDL_free(mapping);
                    }
                }
            }
        }
    } else {
        printf("Joystick init ERROR: %s\n", SDL_GetError());
    }

    raw = open("/dev/input/event1",
               O_RDONLY | O_NONBLOCK);

    if (raw >= 0) {
        char name[128] = {0};

        if (ioctl(raw, EVIOCGNAME(sizeof(name)), name) < 0 ||
            strcmp(name, "RG35XX Gamepad") != 0) {
            close(raw);
            raw = -1;
            puts("RAW EVDEV: unexpected device");
        } else {
            printf("RAW EVDEV: %s\n", name);
        }
    } else {
        perror("RAW EVDEV");
    }

    audio_ok = test_audio() == 0;

    puts("\nPress all buttons during the next 40 seconds.");

    Uint32 start = SDL_GetTicks();

    while (SDL_GetTicks() - start < 40000) {
        SDL_Event e;

        while (SDL_PollEvent(&e)) {
            switch (e.type) {
                case SDL_JOYBUTTONDOWN:
                case SDL_JOYBUTTONUP:
                    printf("SDL JOY button=%u state=%u\n",
                           e.jbutton.button,
                           e.jbutton.state);
                    activity++;
                    break;

                case SDL_JOYAXISMOTION:
                    printf("SDL JOY axis=%u value=%d\n",
                           e.jaxis.axis,
                           e.jaxis.value);
                    activity++;
                    break;

                case SDL_JOYHATMOTION:
                    printf("SDL JOY hat=%u value=%u\n",
                           e.jhat.hat,
                           e.jhat.value);
                    activity++;
                    break;

                case SDL_CONTROLLERBUTTONDOWN:
                case SDL_CONTROLLERBUTTONUP:
                    printf("SDL PAD button=%u state=%u\n",
                           e.cbutton.button,
                           e.cbutton.state);
                    break;

                case SDL_CONTROLLERAXISMOTION:
                    printf("SDL PAD axis=%u value=%d\n",
                           e.caxis.axis,
                           e.caxis.value);
                    break;

                case SDL_KEYDOWN:
                case SDL_KEYUP:
                    printf("SDL KEY %s state=%u\n",
                           SDL_GetKeyName(e.key.keysym.sym),
                           e.key.state);
                    break;
            }
        }

        if (raw >= 0) {
            struct input_event ev;

            while (read(raw, &ev, sizeof(ev)) == sizeof(ev)) {
                if (ev.type == EV_KEY || ev.type == EV_ABS) {
                    printf("RAW type=%u code=0x%03x value=%d\n",
                           ev.type, ev.code, ev.value);
                }
            }
        }

        SDL_SetRenderDrawColor(
            renderer,
            activity % 2 ? 35 : 12,
            input_ok ? 90 : 10,
            audio_ok ? 160 : 10,
            255);

        SDL_RenderClear(renderer);

        SDL_Rect bar = {
            0, 450,
            (int)((SDL_GetTicks() - start) * 640 / 40000),
            30
        };

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(renderer, &bar);
        SDL_RenderPresent(renderer);
        SDL_Delay(10);
    }

    puts("\n=== Summary ===");

    printf("SDL joystick events: %d\n", activity);
    printf("Joystick opened: %s\n", input_ok ? "YES" : "NO");
    printf("Audio opened and queued: %s\n",
           audio_ok ? "YES" : "NO");

    if (audio)
        printf("Audio bytes remaining: %u\n",
               SDL_GetQueuedAudioSize(audio));

    rc = (input_ok && audio_ok) ? 0 : 2;
    goto cleanup;

error:
    printf("SDL ERROR: %s\n", SDL_GetError());

cleanup:
    if (audio) SDL_CloseAudioDevice(audio);
    if (raw >= 0) close(raw);

    for (int i = 0; i < MAX_JOYS; i++) {
        if (pad[i]) SDL_GameControllerClose(pad[i]);
        if (joy[i]) SDL_JoystickClose(joy[i]);
    }

    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);

    SDL_Quit();

    printf("Exit: %d\n", rc);

    return rc;
}
