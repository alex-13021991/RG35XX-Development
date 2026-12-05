#!/bin/sh

DIR=/mnt/mmc/CFW/SDL2-PowerVR-dev3

cd "$DIR" || exit 1

exec > "$DIR/controls.log" 2>&1

exec /usr/sbin/powervr-run \
    env SDL_VIDEODRIVER=powervr \
        SDL_AUDIODRIVER=alsa \
        SDL_RG35XX_VOLUME_KEYS=1 \
        SDL_RG35XX_MENU_ESCAPE=1 \
        SDL_RG35XX_MENU_QUIT=0 \
    ./sdl2-device
