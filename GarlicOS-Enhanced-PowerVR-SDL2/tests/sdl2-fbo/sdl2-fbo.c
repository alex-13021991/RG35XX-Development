#include <SDL.h>
#include <stdio.h>
#include <string.h>

#define W 640
#define H 480
#define T 64
#define SPRITES 256

#define CHECK(x) do { if ((x) < 0) goto error; } while (0)

int main(void)
{
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Texture *sprite = NULL;
    SDL_Texture *target[2] = {NULL, NULL};
    SDL_RendererInfo info;

    Uint8 pixels[T * T * 4];
    const int passes[] = {1, 2, 4, 8};

    int driver = -1;
    int rc = 1;

    setvbuf(stdout, NULL, _IONBF, 0);

    puts("=== SDL2 PowerVR FBO Test ===");

    CHECK(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));

    printf("Video driver: %s\n",
           SDL_GetCurrentVideoDriver());

    if (strcmp(SDL_GetCurrentVideoDriver(), "powervr")) {
        SDL_SetError("Incorrect video driver");
        goto error;
    }

    for (int i = 0; i < SDL_GetNumRenderDrivers(); i++) {
        if (SDL_GetRenderDriverInfo(i, &info) == 0 &&
            strcmp(info.name, "opengles2") == 0) {
            driver = i;
            break;
        }
    }

    if (driver < 0) {
        SDL_SetError("GLES2 renderer not found");
        goto error;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);

    window = SDL_CreateWindow(
        "PowerVR FBO Test",
        0, 0, W, H,
        SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);

    if (!window) goto error;

    renderer = SDL_CreateRenderer(
        window, driver,
        SDL_RENDERER_ACCELERATED |
        SDL_RENDERER_PRESENTVSYNC |
        SDL_RENDERER_TARGETTEXTURE);

    if (!renderer) goto error;

    CHECK(SDL_GetRendererInfo(renderer, &info));

    printf("Renderer: %s\n", info.name);
    printf("Accelerated: %s\n",
           info.flags & SDL_RENDERER_ACCELERATED
           ? "YES" : "NO");

    printf("Render targets: %s\n",
           SDL_RenderTargetSupported(renderer)
           ? "YES" : "NO");

    printf("Swap interval: %d\n",
           SDL_GL_GetSwapInterval());

    if (strcmp(info.name, "opengles2") ||
        !(info.flags & SDL_RENDERER_ACCELERATED) ||
        !SDL_RenderTargetSupported(renderer)) {
        SDL_SetError("Hardware render targets required");
        goto error;
    }

    for (int y = 0; y < T; y++) {
        for (int x = 0; x < T; x++) {
            int p = (y * T + x) * 4;
            int dx = x - 32;
            int dy = y - 32;

            pixels[p + 0] = x * 4;
            pixels[p + 1] = y * 4;
            pixels[p + 2] = 255;
            pixels[p + 3] =
                dx * dx + dy * dy < 900 ? 180 : 0;
        }
    }

    sprite = SDL_CreateTexture(
        renderer, SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STATIC, T, T);

    if (!sprite) goto error;

    CHECK(SDL_UpdateTexture(
        sprite, NULL, pixels, T * 4));

    CHECK(SDL_SetTextureBlendMode(
        sprite, SDL_BLENDMODE_BLEND));

    for (int i = 0; i < 2; i++) {
        target[i] = SDL_CreateTexture(
            renderer,
            SDL_PIXELFORMAT_RGBA8888,
            SDL_TEXTUREACCESS_TARGET, W, H);

        if (!target[i]) goto error;

        CHECK(SDL_SetTextureBlendMode(
            target[i], SDL_BLENDMODE_NONE));

        CHECK(SDL_SetRenderTarget(
            renderer, target[i]));

        printf("FBO %d: %dx%d OK\n", i, W, H);
    }

    CHECK(SDL_SetRenderTarget(renderer, NULL));

    for (int stage = 0; stage < 4; stage++) {
        Uint64 freq = SDL_GetPerformanceFrequency();
        Uint64 start = SDL_GetPerformanceCounter();
        unsigned int frames = 0;
        double elapsed;

        printf("\n=== Stage %d ===\n", stage + 1);
        printf("Sprites: %d\n", SPRITES);
        printf("Intermediate passes: %d\n",
               passes[stage]);

        while (1) {
            SDL_Event event;
            int current = 0;

            elapsed =
                (double)(SDL_GetPerformanceCounter() - start)
                / freq;

            if (elapsed >= 5.0) break;

            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_QUIT)
                    goto finished;
            }

            /* Render scene into texture A. */

            CHECK(SDL_SetRenderTarget(
                renderer, target[0]));

            CHECK(SDL_SetRenderDrawColor(
                renderer, 12, 12, 20, 255));

            CHECK(SDL_RenderClear(renderer));

            for (int i = 0; i < SPRITES; i++) {
                SDL_Rect dst = {
                    (i * 37 + (int)(elapsed * 100)) % (W - 32),
                    (i * 53 + (int)(elapsed * 70)) % (H - 32),
                    32, 32
                };

                CHECK(SDL_RenderCopy(
                    renderer, sprite, NULL, &dst));
            }

            /* Alternate between two FBO textures. */

            for (int pass = 0;
                 pass < passes[stage]; pass++) {

                int next = 1 - current;

                CHECK(SDL_SetRenderTarget(
                    renderer, target[next]));

                CHECK(SDL_RenderCopy(
                    renderer, target[current],
                    NULL, NULL));

                current = next;
            }

            /* Final pass to LCD. */

            CHECK(SDL_SetRenderTarget(renderer, NULL));

            CHECK(SDL_SetRenderDrawColor(
                renderer, 0, 0, 0, 255));

            CHECK(SDL_RenderClear(renderer));

            CHECK(SDL_RenderCopy(
                renderer, target[current],
                NULL, NULL));

            /* Visual indicator of current stage. */

            SDL_Rect bar = {
                0, 0, (stage + 1) * 160, 8
            };

            CHECK(SDL_SetRenderDrawColor(
                renderer, 0, 220, 80, 255));

            CHECK(SDL_RenderFillRect(renderer, &bar));

            SDL_ClearError();

            SDL_RenderPresent(renderer);

            if (*SDL_GetError())
                goto error;

            frames++;
        }

        elapsed =
            (double)(SDL_GetPerformanceCounter() - start)
            / freq;

        printf("Frames: %u\n", frames);
        printf("Time: %.3f s\n", elapsed);
        printf("FPS: %.2f\n", frames / elapsed);

        printf("Fullscreen copies/sec: %.0f\n",
               (passes[stage] + 1) *
               frames / elapsed);
    }

finished:

    rc = 0;
    goto cleanup;

error:

    printf("SDL ERROR: %s\n", SDL_GetError());

cleanup:

    if (renderer)
        SDL_SetRenderTarget(renderer, NULL);

    if (target[0]) SDL_DestroyTexture(target[0]);
    if (target[1]) SDL_DestroyTexture(target[1]);
    if (sprite) SDL_DestroyTexture(sprite);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);

    SDL_Quit();

    printf("Exit: %d\n", rc);

    return rc;
}
