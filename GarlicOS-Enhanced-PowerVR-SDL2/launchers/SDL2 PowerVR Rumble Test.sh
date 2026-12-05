#!/bin/sh

DIR=/mnt/mmc/CFW/SDL2-PowerVR-dev2

cd "$DIR" || exit 1

exec > "$DIR/rumble.log" 2>&1

exec /usr/sbin/powervr-run ./sdl2-rumble
