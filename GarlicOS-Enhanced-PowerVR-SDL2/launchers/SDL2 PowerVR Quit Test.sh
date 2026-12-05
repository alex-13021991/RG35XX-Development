#!/bin/sh

DIR=/mnt/mmc/CFW/SDL2-PowerVR-dev3

cd "$DIR" || exit 1

exec > "$DIR/quit.log" 2>&1

exec /usr/sbin/powervr-run \
    env SDL_VIDEODRIVER=powervr \
        SDL_RG35XX_VOLUME_KEYS=1 \
        SDL_RG35XX_MENU_ESCAPE=0 \
        SDL_RG35XX_MENU_QUIT=1 \
    ./sdl2-motion
