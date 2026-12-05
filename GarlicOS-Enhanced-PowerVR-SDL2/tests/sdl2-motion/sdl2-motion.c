#include <SDL.h>
#include <SDL_opengles2.h>
#include <stdio.h>
#include <string.h>

static void show_libraries(void)
{
    FILE *f = fopen("/proc/self/maps", "r");
    char line[1024];

    if (!f) return;

    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "WSEGL") ||
            strstr(line, "libSDL2") ||
            strstr(line, "libEGL"))
            fputs(line, stdout);
    }

    fclose(f);
}

int main(void)
{
    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    SDL_version version;
    int rc = 1;
    int w = 0, h = 0;
    unsigned int frames = 0;
    Uint64 start, freq;
    double elapsed;

    const GLubyte *(*get_string)(GLenum);
    void (*clear_color)(GLfloat, GLfloat, GLfloat, GLfloat);
    void (*clear)(GLbitfield);
    void (*viewport)(GLint, GLint, GLsizei, GLsizei);
    void (*enable)(GLenum);
    void (*disable)(GLenum);
    void (*scissor)(GLint, GLint, GLsizei, GLsizei);

    setvbuf(stdout, NULL, _IONBF, 0);

    puts("=== SDL2 PowerVR Motion Test ===");

    SDL_GetVersion(&version);

    printf("SDL2: %u.%u.%u\n",
           version.major, version.minor, version.patch);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) < 0)
        goto error;

    printf("Video driver: %s\n",
           SDL_GetCurrentVideoDriver());

    if (strcmp(SDL_GetCurrentVideoDriver(), "powervr"))
        goto error;

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_ES);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    window = SDL_CreateWindow(
        "PowerVR Motion Test",
        0, 0, 640, 480,
        SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN);

    if (!window) goto error;

    context = SDL_GL_CreateContext(window);

    if (!context) goto error;

    if (SDL_GL_SetSwapInterval(1) < 0)
        goto error;

    printf("Swap interval: %d\n",
           SDL_GL_GetSwapInterval());

    SDL_GL_GetDrawableSize(window, &w, &h);

    printf("Drawable: %dx%d\n", w, h);

    get_string = SDL_GL_GetProcAddress("glGetString");
    clear_color = SDL_GL_GetProcAddress("glClearColor");
    clear = SDL_GL_GetProcAddress("glClear");
    viewport = SDL_GL_GetProcAddress("glViewport");
    enable = SDL_GL_GetProcAddress("glEnable");
    disable = SDL_GL_GetProcAddress("glDisable");
    scissor = SDL_GL_GetProcAddress("glScissor");

    if (!get_string || !clear_color || !clear ||
        !viewport || !enable || !disable || !scissor) {
        puts("ERROR: GLES2 functions missing");
        goto cleanup;
    }

    printf("Vendor: %s\n", get_string(GL_VENDOR));
    printf("Renderer: %s\n", get_string(GL_RENDERER));
    printf("Version: %s\n", get_string(GL_VERSION));

    show_libraries();

    viewport(0, 0, w, h);

    freq = SDL_GetPerformanceFrequency();
    start = SDL_GetPerformanceCounter();

    while (1) {
        SDL_Event event;
        double t;
        int x;

        t = (double)(SDL_GetPerformanceCounter() - start)
            / freq;

        if (t >= 15.0) break;

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT)
                goto finished;

            if (event.type == SDL_KEYDOWN &&
                event.key.keysym.sym == SDLK_ESCAPE)
                goto finished;
        }

        disable(GL_SCISSOR_TEST);

        if (t < 2.0) {
            clear_color(1, 0, 0, 1);
            clear(GL_COLOR_BUFFER_BIT);
        } else if (t < 4.0) {
            clear_color(0, 1, 0, 1);
            clear(GL_COLOR_BUFFER_BIT);
        } else if (t < 6.0) {
            clear_color(0, 0, 1, 1);
            clear(GL_COLOR_BUFFER_BIT);
        } else {
            clear_color(0.06f, 0.06f, 0.06f, 1);
            clear(GL_COLOR_BUFFER_BIT);

            enable(GL_SCISSOR_TEST);

            clear_color(0.25f, 0.25f, 0.25f, 1);

            for (int i = 0; i < w; i += 64) {
                scissor(i, 0, 1, h);
                clear(GL_COLOR_BUFFER_BIT);
            }

            for (int i = 0; i < h; i += 60) {
                scissor(0, i, w, 1);
                clear(GL_COLOR_BUFFER_BIT);
            }

            x = (int)((t - 6.0) * 360)
                % (2 * (w - 96));

            if (x > w - 96)
                x = 2 * (w - 96) - x;

            clear_color(1, 1, 1, 1);
            scissor(x, 80, 96, h - 160);
            clear(GL_COLOR_BUFFER_BIT);

            disable(GL_SCISSOR_TEST);
        }

        SDL_ClearError();
        SDL_GL_SwapWindow(window);

        if (*SDL_GetError())
            goto error;

        frames++;
    }

finished:

    elapsed = (double)(SDL_GetPerformanceCounter() - start)
              / freq;

    printf("Frames: %u\n", frames);
    printf("Time: %.3f s\n", elapsed);

    if (elapsed > 0)
        printf("FPS: %.2f\n", frames / elapsed);

    rc = 0;
    goto cleanup;

error:
    printf("SDL ERROR: %s\n", SDL_GetError());

cleanup:
    if (context) SDL_GL_DeleteContext(context);
    if (window) SDL_DestroyWindow(window);

    SDL_Quit();

    printf("Exit: %d\n", rc);

    return rc;
}
