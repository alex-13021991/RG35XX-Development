/* Experimental RG35XX PowerVR video backend for SDL2. */

#include "../../SDL_internal.h"

#if SDL_VIDEO_DRIVER_POWERVR

#include "../SDL_sysvideo.h"
#include "../SDL_egl_c.h"
#include "../../events/SDL_keyboard_c.h"
#include "../../events/SDL_mouse_c.h"

#if SDL_INPUT_LINUXEV
#include "../../core/linux/SDL_evdev.h"
#endif

#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <stdio.h>
#include <dlfcn.h>
#include <alsa/asoundlib.h>
#include "../../events/SDL_events_c.h"

#define PVR_WIDTH  640
#define PVR_HEIGHT 480

struct owlfb_sync_info {
    uint8_t enabled;
    uint8_t disp_id;
    uint16_t reserved;
};

#define OWLFB_WAITFORVSYNC \
    _IOW('O', 57, long long)

#define OWLFB_VSYNC_EVENT_EN \
    _IOW('O', 67, struct owlfb_sync_info)

typedef struct {
    int fb;
    int controls_fd;
    SDL_bool volume_keys;
    SDL_bool menu_escape;
    SDL_bool menu_quit;
    SDL_bool escape_down;
    int interval;
    SDL_bool vsync_enabled;
    SDL_bool evdev;
    EGLSurface surface;
    SDL_Window *window;
} PVRData;


#define RG35XX_VOLUME_PATH "/sys/class/volume/value"

#define RG35XX_KEY_MENU     0x13c
#define RG35XX_KEY_VOLUP    0x13d
#define RG35XX_KEY_VOLDOWN  0x13e

static int PVR_ReadVolume(void)
{
    FILE *f;
    int value = -1;
    int ok;

    f = fopen(RG35XX_VOLUME_PATH, "r");
    if (!f)
        return -1;

    ok = fscanf(f, "%d", &value);
    fclose(f);

    if (ok != 1 || value < 0 || value > 40)
        return -1;

    return value;
}

static int PVR_WriteVolume(int value)
{
    void *lib;
    snd_ctl_t *ctl = NULL;
    snd_ctl_elem_id_t *id = NULL;
    snd_ctl_elem_value_t *v = NULL;
    FILE *f;
    int rc = -1;
    int ok;

#define ALSA_FN(fn) __typeof__(&fn) p_##fn = NULL

    ALSA_FN(snd_ctl_open);
    ALSA_FN(snd_ctl_close);
    ALSA_FN(snd_ctl_elem_id_malloc);
    ALSA_FN(snd_ctl_elem_id_free);
    ALSA_FN(snd_ctl_elem_value_malloc);
    ALSA_FN(snd_ctl_elem_value_free);
    ALSA_FN(snd_ctl_elem_id_set_interface);
    ALSA_FN(snd_ctl_elem_id_set_name);
    ALSA_FN(snd_ctl_elem_value_set_id);
    ALSA_FN(snd_ctl_elem_value_set_integer);
    ALSA_FN(snd_ctl_elem_write);

#undef ALSA_FN

    lib = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
    if (!lib)
        return -1;

#define ALSA_LOAD(fn) \
    do { \
        p_##fn = (__typeof__(p_##fn))dlsym(lib, #fn); \
        if (!p_##fn) goto cleanup; \
    } while (0)

    ALSA_LOAD(snd_ctl_open);
    ALSA_LOAD(snd_ctl_close);
    ALSA_LOAD(snd_ctl_elem_id_malloc);
    ALSA_LOAD(snd_ctl_elem_id_free);
    ALSA_LOAD(snd_ctl_elem_value_malloc);
    ALSA_LOAD(snd_ctl_elem_value_free);
    ALSA_LOAD(snd_ctl_elem_id_set_interface);
    ALSA_LOAD(snd_ctl_elem_id_set_name);
    ALSA_LOAD(snd_ctl_elem_value_set_id);
    ALSA_LOAD(snd_ctl_elem_value_set_integer);
    ALSA_LOAD(snd_ctl_elem_write);

#undef ALSA_LOAD

    if (p_snd_ctl_open(&ctl, "hw:0", 0) < 0)
        goto cleanup;

    if (p_snd_ctl_elem_id_malloc(&id) < 0)
        goto cleanup;

    if (p_snd_ctl_elem_value_malloc(&v) < 0)
        goto cleanup;

    p_snd_ctl_elem_id_set_interface(
        id, SND_CTL_ELEM_IFACE_MIXER);

    p_snd_ctl_elem_id_set_name(id, "DAC PA Volume");

    p_snd_ctl_elem_value_set_id(v, id);
    p_snd_ctl_elem_value_set_integer(v, 0, value);

    if (p_snd_ctl_elem_write(ctl, v) < 0)
        goto cleanup;

    f = fopen(RG35XX_VOLUME_PATH, "w");

    if (!f)
        goto cleanup;

    ok = fprintf(f, "%d\n", value) > 0;

    if (fclose(f) != 0)
        ok = 0;

    if (ok)
        rc = 0;

cleanup:

    if (v) p_snd_ctl_elem_value_free(v);
    if (id) p_snd_ctl_elem_id_free(id);
    if (ctl) p_snd_ctl_close(ctl);

    dlclose(lib);

    return rc;
}

static void PVR_ChangeVolume(int delta)
{
    int old = PVR_ReadVolume();
    int value;

    if (old < 0) {
        SDL_LogWarn(SDL_LOG_CATEGORY_INPUT,
                    "RG35XX: cannot read volume");
        return;
    }

    value = SDL_clamp(old + delta, 0, 40);

    if (value == old)
        return;

    if (PVR_WriteVolume(value) < 0) {
        SDL_LogWarn(SDL_LOG_CATEGORY_INPUT,
                    "RG35XX: volume change failed");
        return;
    }

    SDL_Log("RG35XX volume: %d -> %d", old, value);
}

static SDL_bool PVR_EnvEnabled(
    const char *name, SDL_bool fallback)
{
    const char *value = SDL_getenv(name);

    if (!value)
        return fallback;

    return SDL_strcmp(value, "1") == 0;
}

static void PVR_ControlsInit(PVRData *d)
{
    int i;

    d->volume_keys = PVR_EnvEnabled(
        "SDL_RG35XX_VOLUME_KEYS", SDL_TRUE);

    d->menu_escape = PVR_EnvEnabled(
        "SDL_RG35XX_MENU_ESCAPE", SDL_FALSE);

    d->menu_quit = PVR_EnvEnabled(
        "SDL_RG35XX_MENU_QUIT", SDL_FALSE);

    if (d->menu_quit)
        d->menu_escape = SDL_FALSE;

    if (!d->volume_keys &&
        !d->menu_escape &&
        !d->menu_quit)
        return;

    for (i = 0; i < 32; i++) {
        char path[64];
        char name[128] = {0};
        int fd;

        SDL_snprintf(path, sizeof(path),
                     "/dev/input/event%d", i);

        fd = open(path, O_RDONLY |
                  O_NONBLOCK | O_CLOEXEC);

        if (fd < 0)
            continue;

        if (ioctl(fd, EVIOCGNAME(sizeof(name)), name) >= 0 &&
            SDL_strcmp(name, "RG35XX Gamepad") == 0) {

            d->controls_fd = fd;

            SDL_Log("RG35XX controls: %s", path);

            SDL_Log("RG35XX volume keys: %d, "
                    "MENU Escape: %d, MENU Quit: %d",
                    d->volume_keys,
                    d->menu_escape,
                    d->menu_quit);

            return;
        }

        close(fd);
    }

    SDL_LogWarn(SDL_LOG_CATEGORY_INPUT,
                "RG35XX: special controls unavailable");
}

static void PVR_ControlsQuit(PVRData *d)
{
    if (d->escape_down) {
        SDL_SendKeyboardKey(
            SDL_RELEASED, SDL_SCANCODE_ESCAPE);

        d->escape_down = SDL_FALSE;
    }

    if (d->controls_fd >= 0) {
        close(d->controls_fd);
        d->controls_fd = -1;
    }
}

static void PVR_ControlsPoll(PVRData *d)
{
    struct input_event event;

    if (d->controls_fd < 0)
        return;

    while (read(d->controls_fd, &event, sizeof(event))
           == sizeof(event)) {

        if (event.type != EV_KEY)
            continue;

        if (event.code == RG35XX_KEY_MENU) {

            if (d->menu_quit && event.value == 1) {
                SDL_Log("RG35XX MENU: SDL_QUIT");
                SDL_SendQuit();
            }

            if (d->menu_escape) {
                if (event.value == 1 && !d->escape_down) {
                    SDL_SendKeyboardKey(
                        SDL_PRESSED, SDL_SCANCODE_ESCAPE);

                    d->escape_down = SDL_TRUE;
                }

                if (event.value == 0 && d->escape_down) {
                    SDL_SendKeyboardKey(
                        SDL_RELEASED, SDL_SCANCODE_ESCAPE);

                    d->escape_down = SDL_FALSE;
                }
            }
        }

        if (d->volume_keys && event.value == 1) {
            if (event.code == RG35XX_KEY_VOLUP)
                PVR_ChangeVolume(1);

            if (event.code == RG35XX_KEY_VOLDOWN)
                PVR_ChangeVolume(-1);
        }
    }
}

static int PVR_VideoInit(_THIS)
{
    PVRData *d = _this->driverdata;
    SDL_DisplayMode mode;
    struct fb_var_screeninfo var;
    struct owlfb_sync_info sync = {1, 2, 0};

    d->fb = open("/dev/fb0", O_RDWR | O_CLOEXEC);

    if (d->fb < 0)
        return SDL_SetError("PowerVR: cannot open fb0");

    if (ioctl(d->fb, FBIOGET_VSCREENINFO, &var) < 0 ||
        var.xres != PVR_WIDTH ||
        var.yres != PVR_HEIGHT ||
        var.bits_per_pixel != 32) {
        close(d->fb);
        d->fb = -1;
        return SDL_SetError(
            "PowerVR: launch through powervr-run");
    }

    if (ioctl(d->fb, OWLFB_VSYNC_EVENT_EN, &sync) < 0) {
        close(d->fb);
        d->fb = -1;
        return SDL_SetError(
            "PowerVR: cannot enable OWL VSync");
    }

    d->vsync_enabled = SDL_TRUE;

    SDL_zero(mode);

    mode.format = SDL_PIXELFORMAT_RGB888;
    mode.w = PVR_WIDTH;
    mode.h = PVR_HEIGHT;
    mode.refresh_rate = 60;

    if (SDL_AddBasicVideoDisplay(&mode) < 0) {
        sync.enabled = 0;
        ioctl(d->fb, OWLFB_VSYNC_EVENT_EN, &sync);
        d->vsync_enabled = SDL_FALSE;
        close(d->fb);
        d->fb = -1;
        return -1;
    }

    SDL_AddDisplayMode(&_this->displays[0], &mode);

#if SDL_INPUT_LINUXEV
    d->evdev = (SDL_EVDEV_Init() == 0);
#endif

    PVR_ControlsInit(d);

    SDL_Log("PowerVR: OWL VSync enabled");

    return 0;
}

static void PVR_VideoQuit(_THIS)
{
    PVRData *d = _this->driverdata;
    struct owlfb_sync_info sync = {0, 2, 0};

    PVR_ControlsQuit(d);

#if SDL_INPUT_LINUXEV
    if (d->evdev) {
        SDL_EVDEV_Quit();
        d->evdev = SDL_FALSE;
    }
#endif

    if (d->vsync_enabled) {
        ioctl(d->fb, OWLFB_VSYNC_EVENT_EN, &sync);
        d->vsync_enabled = SDL_FALSE;
    }

    if (d->fb >= 0) {
        close(d->fb);
        d->fb = -1;
    }
}

static int PVR_SetDisplayMode(
    _THIS, SDL_VideoDisplay *display,
    SDL_DisplayMode *mode)
{
    if (mode->w != PVR_WIDTH ||
        mode->h != PVR_HEIGHT)
        return SDL_SetError("PowerVR: 640x480 only");

    return 0;
}

static void PVR_DefaultProfile(
    _THIS, int *mask, int *major, int *minor)
{
    *mask = SDL_GL_CONTEXT_PROFILE_ES;
    *major = 2;
    *minor = 0;
}

static int PVR_LoadLibrary(_THIS, const char *path)
{
    int result;

    SDL_setenv("SDL_VIDEO_GL_DRIVER",
               "libGLESv2.so", 0);

    result = SDL_EGL_LoadLibrary(
        _this,
        path ? path : "libEGL.so",
        EGL_DEFAULT_DISPLAY, 0);

    if (result < 0) {
        SDL_EGL_UnloadLibrary(_this);
        return result;
    }

    _this->egl_data->egl_surfacetype = EGL_WINDOW_BIT;

    return 0;
}

static int PVR_CreateWindow(_THIS, SDL_Window *window)
{
    PVRData *d = _this->driverdata;

    if (d->window)
        return SDL_SetError("PowerVR: one window only");

    if (!(window->flags & SDL_WINDOW_OPENGL))
        return SDL_SetError("PowerVR: GLES window required");

    if (_this->gl_config.profile_mask !=
            SDL_GL_CONTEXT_PROFILE_ES ||
        _this->gl_config.major_version != 2)
        return SDL_SetError("PowerVR: GLES 2.0 required");

    if (!_this->egl_data)
        return SDL_SetError("PowerVR: EGL not initialized");

    _this->gl_config.red_size =
        SDL_max(_this->gl_config.red_size, 8);

    _this->gl_config.green_size =
        SDL_max(_this->gl_config.green_size, 8);

    _this->gl_config.blue_size =
        SDL_max(_this->gl_config.blue_size, 8);

    d->surface = SDL_EGL_CreateSurface(
        _this, (NativeWindowType)0);

    if (d->surface == EGL_NO_SURFACE)
        return SDL_SetError(
            "PowerVR: EGL window surface creation failed");

    d->window = window;

    window->w = PVR_WIDTH;
    window->h = PVR_HEIGHT;
    window->flags |= SDL_WINDOW_FULLSCREEN;

    SDL_SetKeyboardFocus(window);
    SDL_SetMouseFocus(window);

    return 0;
}

static void PVR_DestroyWindow(
    _THIS, SDL_Window *window)
{
    PVRData *d = _this->driverdata;

    if (d->window == window) {
        SDL_EGL_DestroySurface(_this, d->surface);
        d->surface = EGL_NO_SURFACE;
        d->window = NULL;
    }
}

static SDL_GLContext PVR_CreateContext(
    _THIS, SDL_Window *window)
{
    PVRData *d = _this->driverdata;

    return SDL_EGL_CreateContext(_this, d->surface);
}

static int PVR_MakeCurrent(
    _THIS, SDL_Window *window, SDL_GLContext context)
{
    PVRData *d = _this->driverdata;

    return SDL_EGL_MakeCurrent(
        _this,
        window ? d->surface : EGL_NO_SURFACE,
        context);
}

static int PVR_SetSwapInterval(_THIS, int interval)
{
    PVRData *d = _this->driverdata;

    if (interval != 0 && interval != 1)
        return SDL_SetError(
            "PowerVR: swap interval must be 0 or 1");

    if (SDL_EGL_SetSwapInterval(_this, interval) < 0)
        return -1;

    d->interval = interval;

    return 0;
}

static int PVR_GetSwapInterval(_THIS)
{
    PVRData *d = _this->driverdata;
    return d->interval;
}

static int PVR_SwapWindow(_THIS, SDL_Window *window)
{
    PVRData *d = _this->driverdata;

    if (d->interval == 1) {
        long long arg = 0;
        int result;

        do {
            result = ioctl(
                d->fb, OWLFB_WAITFORVSYNC, &arg);
        } while (result < 0 && errno == EINTR);

        if (result < 0)
            return SDL_SetError(
                "PowerVR: OWL VSync wait failed");
    }

    return SDL_EGL_SwapBuffers(_this, d->surface);
}

static void PVR_GetDrawableSize(
    _THIS, SDL_Window *window, int *w, int *h)
{
    *w = PVR_WIDTH;
    *h = PVR_HEIGHT;
}

static void PVR_PumpEvents(_THIS)
{
    PVRData *d = _this->driverdata;

#if SDL_INPUT_LINUXEV
    if (d->evdev)
        SDL_EVDEV_Poll();
#endif

    PVR_ControlsPoll(d);
}

static void PVR_Free(SDL_VideoDevice *device)
{
    SDL_free(device->driverdata);
    SDL_free(device);
}

static SDL_VideoDevice *PVR_CreateDevice(void)
{
    SDL_VideoDevice *v;
    PVRData *d;

    v = SDL_calloc(1, sizeof(*v));

    if (!v) {
        SDL_OutOfMemory();
        return NULL;
    }

    d = SDL_calloc(1, sizeof(*d));

    if (!d) {
        SDL_free(v);
        SDL_OutOfMemory();
        return NULL;
    }

    d->fb = -1;
    d->controls_fd = -1;
    d->surface = EGL_NO_SURFACE;

    v->driverdata = d;

    v->VideoInit = PVR_VideoInit;
    v->VideoQuit = PVR_VideoQuit;
    v->SetDisplayMode = PVR_SetDisplayMode;
    v->CreateSDLWindow = PVR_CreateWindow;
    v->DestroyWindow = PVR_DestroyWindow;
    v->PumpEvents = PVR_PumpEvents;

    v->GL_DefaultProfileConfig = PVR_DefaultProfile;
    v->GL_LoadLibrary = PVR_LoadLibrary;
    v->GL_UnloadLibrary = SDL_EGL_UnloadLibrary;
    v->GL_GetProcAddress = SDL_EGL_GetProcAddress;
    v->GL_CreateContext = PVR_CreateContext;
    v->GL_MakeCurrent = PVR_MakeCurrent;
    v->GL_DeleteContext = SDL_EGL_DeleteContext;
    v->GL_SetSwapInterval = PVR_SetSwapInterval;
    v->GL_GetSwapInterval = PVR_GetSwapInterval;
    v->GL_SwapWindow = PVR_SwapWindow;
    v->GL_GetDrawableSize = PVR_GetDrawableSize;

    v->free = PVR_Free;

    return v;
}

VideoBootStrap POWERVR_bootstrap = {
    "powervr",
    "RG35XX PowerVR Direct EGL",
    PVR_CreateDevice
};

#endif
