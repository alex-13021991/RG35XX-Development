#!/bin/sh

DIR=/mnt/mmc/CFW/SDL2-PowerVR-Test

cd "$DIR" || exit 1

exec > "$DIR/device.log" 2>&1

exec /usr/sbin/powervr-run \
    env SDL_VIDEODRIVER=powervr \
        SDL_AUDIODRIVER=alsa \
    ./sdl2-device
