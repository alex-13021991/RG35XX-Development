#!/bin/sh

DIR=/mnt/mmc/CFW/SDL2-PowerVR-dev3

cd "$DIR" || exit 1

exec > "$DIR/regression.log" 2>&1

echo "=== SDL2 PowerVR dev3 Regression Test ==="

sha256sum lib/libSDL2-2.0.so.0

for TEST in sdl2-motion sdl2-sprite sdl2-fbo sdl2-device
do
    echo
    echo "=== START: $TEST ==="

    /usr/sbin/powervr-run \
        env SDL_VIDEODRIVER=powervr \
            SDL_AUDIODRIVER=alsa \
        "./$TEST"

    RC=$?

    echo "=== RESULT: $TEST = $RC ==="

    [ "$RC" -eq 0 ] || exit "$RC"
done

echo "=== ALL REGRESSION TESTS PASSED ==="
