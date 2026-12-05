#include <SDL.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    SDL_Joystick *joy = NULL;
    int rc = 1;

    setvbuf(stdout, NULL, _IONBF, 0);

    puts("=== RG35XX SDL2 Rumble Test ===");

    if (SDL_Init(SDL_INIT_JOYSTICK | SDL_INIT_TIMER) < 0)
        goto error;

    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        const char *name = SDL_JoystickNameForIndex(i);

        if (name && strcmp(name, "RG35XX Gamepad") == 0) {
            joy = SDL_JoystickOpen(i);
            break;
        }
    }

    if (!joy) {
        SDL_SetError("RG35XX Gamepad not found");
        goto error;
    }

    printf("Joystick: %s\n", SDL_JoystickName(joy));

    printf("Rumble supported: %s\n",
           SDL_JoystickHasRumble(joy) ? "YES" : "NO");

    if (!SDL_JoystickHasRumble(joy))
        goto cleanup;

    puts("Pulse: 30%, 250 ms");

    if (SDL_JoystickRumble(joy, 19661, 19661, 250) < 0)
        goto error;

    Uint32 start = SDL_GetTicks();

    while (SDL_GetTicks() - start < 1000) {
        SDL_JoystickUpdate();
        SDL_Delay(10);
    }

    if (SDL_JoystickRumble(joy, 0, 0, 0) < 0)
        goto error;

    puts("Motor stopped");

    rc = 0;
    goto cleanup;

error:
    printf("SDL ERROR: %s\n", SDL_GetError());

cleanup:
    if (joy) {
        SDL_JoystickRumble(joy, 0, 0, 0);
        SDL_JoystickClose(joy);
    }

    SDL_Quit();

    printf("Exit: %d\n", rc);
    return rc;
}
