#!/usr/bin/env python3

from pathlib import Path
import difflib

P = Path(__file__).resolve().parent.parent

name = "src/video/powervr/SDL_powervrvideo.c"
source = P / "sources/SDL2-2.28.4" / name
backend = P / "backend/SDL_powervrvideo.c"

old = backend.read_text()
assert old == source.read_text()

new = old

def replace(a, b):
    global new
    if new.count(a) != 1:
        raise RuntimeError("Unexpected source: " + a)
    new = new.replace(a, b, 1)

replace(
    '#include <linux/fb.h>',
    '''#include <linux/fb.h>
#include <linux/input.h>
#include <stdio.h>
#include <dlfcn.h>
#include <alsa/asoundlib.h>
#include "../../events/SDL_events_c.h"'''
)

replace(
    '    int fb;\n',
    '''    int fb;
    int controls_fd;
    SDL_bool volume_keys;
    SDL_bool menu_escape;
    SDL_bool menu_quit;
    SDL_bool escape_down;
'''
)

helper = r'''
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

'''

replace(
    'static int PVR_VideoInit(_THIS)',
    helper + 'static int PVR_VideoInit(_THIS)'
)

replace(
    '    SDL_Log("PowerVR: OWL VSync enabled");',
    '''    PVR_ControlsInit(d);

    SDL_Log("PowerVR: OWL VSync enabled");'''
)

replace(
    '    struct owlfb_sync_info sync = {0, 2, 0};',
    '''    struct owlfb_sync_info sync = {0, 2, 0};

    PVR_ControlsQuit(d);'''
)

replace(
    '''static void PVR_PumpEvents(_THIS)
{
#if SDL_INPUT_LINUXEV
    PVRData *d = _this->driverdata;

    if (d->evdev)
        SDL_EVDEV_Poll();
#endif
}''',
    '''static void PVR_PumpEvents(_THIS)
{
    PVRData *d = _this->driverdata;

#if SDL_INPUT_LINUXEV
    if (d->evdev)
        SDL_EVDEV_Poll();
#endif

    PVR_ControlsPoll(d);
}'''
)

replace(
    '    d->fb = -1;\n    d->surface = EGL_NO_SURFACE;',
    '''    d->fb = -1;
    d->controls_fd = -1;
    d->surface = EGL_NO_SURFACE;'''
)

patch = "".join(difflib.unified_diff(
    old.splitlines(True),
    new.splitlines(True),
    fromfile="a/" + name,
    tofile="b/" + name
))

out = P / "patches/0003-rg35xx-controls.patch"

out.write_text(patch)

print("PATCH CREATED:", out)
