#include <SDL.h>
#include <stdio.h>
#include <string.h>

#define WIDTH 640
#define HEIGHT 480
#define TEX_SIZE 64

#define CHECK(x) do { if ((x) < 0) goto error; } while (0)

int main(void)
{
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Texture *texture = NULL;
    SDL_RendererInfo info;

    Uint8 pixels[TEX_SIZE * TEX_SIZE * 4];
    const int counts[] = {64, 256, 512, 1024};

    int rc = 1;
    int driver = -1;

    setvbuf(stdout, NULL, _IONBF, 0);

    puts("=== SDL2 PowerVR Sprite Test ===");

    CHECK(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));

    printf("Video driver: %s\n", SDL_GetCurrentVideoDriver());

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
        SDL_SetError("OpenGLES2 renderer not found");
        goto error;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);

    window = SDL_CreateWindow(
        "PowerVR Sprite Test",
        0, 0, WIDTH, HEIGHT,
        SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);

    if (!window) goto error;

    renderer = SDL_CreateRenderer(
        window, driver,
        SDL_RENDERER_ACCELERATED |
        SDL_RENDERER_PRESENTVSYNC);

    if (!renderer) goto error;

    CHECK(SDL_GetRendererInfo(renderer, &info));

    printf("Renderer: %s\n", info.name);
    printf("Accelerated: %s\n",
           info.flags & SDL_RENDERER_ACCELERATED ? "YES" : "NO");
    printf("VSync: %s\n",
           info.flags & SDL_RENDERER_PRESENTVSYNC ? "YES" : "NO");
    printf("Swap interval: %d\n", SDL_GL_GetSwapInterval());
    printf("Max texture: %dx%d\n",
           info.max_texture_width, info.max_texture_height);

    if (strcmp(info.name, "opengles2") ||
        !(info.flags & SDL_RENDERER_ACCELERATED)) {
        SDL_SetError("Hardware GLES2 renderer required");
        goto error;
    }

    for (int y = 0; y < TEX_SIZE; y++) {
        for (int x = 0; x < TEX_SIZE; x++) {
            int p = (y * TEX_SIZE + x) * 4;
            int dx = x - 32;
            int dy = y - 32;

            pixels[p + 0] = x * 4;
            pixels[p + 1] = y * 4;
            pixels[p + 2] = 255;
            pixels[p + 3] =
                dx * dx + dy * dy < 900 ? 180 : 0;
        }
    }

    texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STATIC,
        TEX_SIZE, TEX_SIZE);

    if (!texture) goto error;

    CHECK(SDL_UpdateTexture(texture, NULL,
                            pixels, TEX_SIZE * 4));

    CHECK(SDL_SetTextureBlendMode(
        texture, SDL_BLENDMODE_BLEND));

    puts("Texture creation: OK");

    for (int stage = 0; stage < 4; stage++) {
        int count = counts[stage];
        Uint64 freq = SDL_GetPerformanceFrequency();
        Uint64 start = SDL_GetPerformanceCounter();
        unsigned int frames = 0;
        double elapsed;

        printf("\n=== Stage %d: %d sprites ===\n",
               stage + 1, count);

        while (1) {
            SDL_Event event;

            elapsed =
                (double)(SDL_GetPerformanceCounter() - start)
                / freq;

            if (elapsed >= 5.0) break;

            while (SDL_PollEvent(&event)) {
                if (event.type == SDL_QUIT)
                    goto finished;
            }

            CHECK(SDL_SetRenderDrawColor(
                renderer, 12, 12, 20, 255));

            CHECK(SDL_RenderClear(renderer));

            for (int i = 0; i < count; i++) {
                SDL_Rect dst;

                dst.w = 32;
                dst.h = 32;

                dst.x = (i * 37 + (int)(elapsed * 100))
                        % (WIDTH - dst.w);

                dst.y = (i * 53 + (int)(elapsed * 70))
                        % (HEIGHT - dst.h);

                CHECK(SDL_RenderCopy(
                    renderer, texture, NULL, &dst));
            }

            SDL_ClearError();
            SDL_RenderPresent(renderer);

            if (*SDL_GetError())
                goto error;

            frames++;
        }

        elapsed =
            (double)(SDL_GetPerformanceCounter() - start)
            / freq;

        printf("Sprites: %d\n", count);
        printf("Frames: %u\n", frames);
        printf("Time: %.3f s\n", elapsed);
        printf("FPS: %.2f\n", frames / elapsed);
        printf("Sprites/sec: %.0f\n",
               count * (double)frames / elapsed);
    }

finished:

    rc = 0;
    goto cleanup;

error:

    printf("SDL ERROR: %s\n", SDL_GetError());

cleanup:

    if (texture) SDL_DestroyTexture(texture);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);

    SDL_Quit();

    printf("Exit: %d\n", rc);

    return rc;
}
