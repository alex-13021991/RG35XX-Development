#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <errno.h>

struct owlfb_sync_info {
    uint8_t enabled;
    uint8_t disp_id;
    uint16_t reserved;
};

#define OWLFB_WAITFORVSYNC _IOW('O', 57, long long)
#define OWLFB_VSYNC_EVENT_EN _IOW('O', 67, struct owlfb_sync_info)

static int fb = -1;
static int vsync_enabled = 0;
static struct owlfb_sync_info sync_info = {1, 2, 0};

#include <EGL/egl.h>
#include <GLES2/gl2.h>

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

static void show_backend(void)
{
    FILE *f = fopen("/proc/self/maps", "r");
    char line[1024];

    if (!f) return;

    while (fgets(line, sizeof(line), f))
        if (strstr(line, "WSEGL"))
            fputs(line, stdout);

    fclose(f);
}

int main(void)
{
    EGLDisplay d = EGL_NO_DISPLAY;
    EGLSurface s = EGL_NO_SURFACE;
    EGLContext c = EGL_NO_CONTEXT;
    EGLConfig cfg;
    EGLint major, minor, n, w, h;
    int rc = 1;
    unsigned int frames = 0;

    setvbuf(stdout, NULL, _IONBF, 0);

    const EGLint attrs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_NONE
    };

    const EGLint ctx[] = {
        EGL_CONTEXT_CLIENT_VERSION, 2,
        EGL_NONE
    };

    fb = open("/dev/fb0", O_RDWR);
    if (fb < 0) {
        perror("open fb0");
        goto cleanup;
    }

    if (ioctl(fb, OWLFB_VSYNC_EVENT_EN, &sync_info) < 0) {
        perror("VSYNC_EVENT_EN");
        goto cleanup;
    }

    vsync_enabled = 1;
    puts("OWL VSYNC ENABLED");

    puts("eglGetDisplay");
    d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (d == EGL_NO_DISPLAY) goto error;

    puts("eglInitialize");
    if (!eglInitialize(d, &major, &minor))
        goto error;

    printf("EGL: %d.%d\n", major, minor);

    if (!eglBindAPI(EGL_OPENGL_ES_API))
        goto error;

    puts("eglChooseConfig");
    if (!eglChooseConfig(d, attrs, &cfg, 1, &n)
        || n == 0)
        goto error;

    puts("eglCreateWindowSurface");
    s = eglCreateWindowSurface(
        d, cfg, (EGLNativeWindowType)0, NULL);
    if (s == EGL_NO_SURFACE) goto error;

    puts("eglCreateContext");
    c = eglCreateContext(
        d, cfg, EGL_NO_CONTEXT, ctx);
    if (c == EGL_NO_CONTEXT) goto error;

    puts("eglMakeCurrent");
    if (!eglMakeCurrent(d, s, s, c))
        goto error;

    eglQuerySurface(d, s, EGL_WIDTH, &w);
    eglQuerySurface(d, s, EGL_HEIGHT, &h);

    printf("Surface: %dx%d\n", w, h);
    printf("Vendor: %s\n", glGetString(GL_VENDOR));
    printf("Renderer: %s\n", glGetString(GL_RENDERER));
    printf("Version: %s\n", glGetString(GL_VERSION));

    puts("Loaded WSEGL:");
    show_backend();

    if (eglSwapInterval(d, 1))
        puts("SwapInterval 1: OK");
    else
        printf("SwapInterval error: 0x%x\n",
               eglGetError());

    glViewport(0, 0, w, h);

    double start = now();

    while (now() - start < 6.0) {
        double t = now() - start;

        if (t < 2.0)
            glClearColor(1, 0, 0, 1);
        else if (t < 4.0)
            glClearColor(0, 1, 0, 1);
        else
            glClearColor(0, 0, 1, 1);

        glClear(GL_COLOR_BUFFER_BIT);

        long long arg = 0;

        if (ioctl(fb, OWLFB_WAITFORVSYNC, &arg) < 0) {
            perror("WAITFORVSYNC");
            goto cleanup;
        }

        if (!eglSwapBuffers(d, s))
            goto error;

        frames++;
    }

    double elapsed = now() - start;

    printf("Frames: %u\n", frames);
    printf("Time: %.3f s\n", elapsed);
    printf("FPS: %.2f\n", frames / elapsed);

    rc = 0;
    goto cleanup;

error:
    printf("EGL ERROR: 0x%04x\n", eglGetError());
    show_backend();

cleanup:
    puts("Cleanup");

    if (d != EGL_NO_DISPLAY) {
        eglMakeCurrent(d, EGL_NO_SURFACE,
                       EGL_NO_SURFACE, EGL_NO_CONTEXT);

        if (c != EGL_NO_CONTEXT)
            eglDestroyContext(d, c);

        if (s != EGL_NO_SURFACE)
            eglDestroySurface(d, s);

        eglTerminate(d);
    }

    eglReleaseThread();

    if (vsync_enabled) {
        sync_info.enabled = 0;
        if (ioctl(fb, OWLFB_VSYNC_EVENT_EN, &sync_info) < 0)
            perror("VSYNC disable");
    }

    if (fb >= 0)
        close(fb);

    printf("Exit: %d\n", rc);
    return rc;
}
