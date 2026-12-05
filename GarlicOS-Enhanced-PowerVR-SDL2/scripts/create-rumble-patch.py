#!/usr/bin/env python3

from pathlib import Path
import difflib

P = Path(__file__).resolve().parent.parent

name = "src/joystick/linux/SDL_sysjoystick.c"
source = P / "sources/SDL2-2.28.4" / name

old = source.read_text()
new = old

def replace(a, b):
    global new
    if new.count(a) != 1:
        raise RuntimeError("Unexpected source: " + a)
    new = new.replace(a, b, 1)

anchor = (
    "static int LINUX_JoystickRumble("
    "SDL_Joystick *joystick, "
    "Uint16 low_frequency_rumble, "
    "Uint16 high_frequency_rumble)\n{"
)

helper = r'''
#if SDL_VIDEO_DRIVER_POWERVR

#define RG35XX_MOTOR_PATH \
    "/sys/class/power_supply/battery/moto"

static SDL_bool RG35XX_IsGamepad(SDL_Joystick *joystick)
{
    return joystick->name &&
           SDL_strcmp(joystick->name, "RG35XX Gamepad") == 0;
}

static int RG35XX_SetMotor(unsigned int strength)
{
    char buf[16];
    int fd;
    int len;
    ssize_t written;

    fd = open(RG35XX_MOTOR_PATH, O_WRONLY | O_CLOEXEC);

    if (fd < 0)
        return SDL_SetError("RG35XX motor: %s",
                            strerror(errno));

    len = SDL_snprintf(buf, sizeof(buf), "%u\n", strength);

    do {
        written = write(fd, buf, len);
    } while (written < 0 && errno == EINTR);

    close(fd);

    if (written != len)
        return SDL_SetError("RG35XX motor write failed");

    return 0;
}

#endif

'''

replace(anchor, helper + anchor)

replace(
    anchor + "\n    struct input_event event;",
    anchor + "\n    struct input_event event;\n"
    """
#if SDL_VIDEO_DRIVER_POWERVR
    if (RG35XX_IsGamepad(joystick)) {
        unsigned int strength =
            ((unsigned int)SDL_max(low_frequency_rumble,
                                   high_frequency_rumble)
             * 100u) / 65535u;

        return RG35XX_SetMotor(strength);
    }
#endif
"""
)

anchor = (
    "static Uint32 LINUX_JoystickGetCapabilities("
    "SDL_Joystick *joystick)\n"
    "{\n"
    "    Uint32 result = 0;"
)

replace(
    anchor,
    anchor + """
#if SDL_VIDEO_DRIVER_POWERVR
    if (RG35XX_IsGamepad(joystick) &&
        access(RG35XX_MOTOR_PATH, W_OK) == 0)
        result |= SDL_JOYCAP_RUMBLE;
#endif
"""
)

anchor = (
    "static void LINUX_JoystickClose("
    "SDL_Joystick *joystick)\n{"
)

replace(
    anchor,
    anchor + """
#if SDL_VIDEO_DRIVER_POWERVR
    if (RG35XX_IsGamepad(joystick) &&
        access(RG35XX_MOTOR_PATH, W_OK) == 0)
        RG35XX_SetMotor(0);
#endif
"""
)

patch = "".join(difflib.unified_diff(
    old.splitlines(True),
    new.splitlines(True),
    fromfile="a/" + name,
    tofile="b/" + name
))

out = P / "patches/0002-rg35xx-rumble.patch"
out.write_text(patch)

print("PATCH CREATED:", out)
