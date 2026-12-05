#!/usr/bin/env bash

set -euo pipefail

P="$(cd "$(dirname "$0")/.." && pwd)"

SDK="${SDK:-$HOME/RG35XX/RG35XX-SDK/arm-buildroot-linux-gnueabihf_sdk-buildroot}"

CC="$SDK/bin/arm-buildroot-linux-gnueabihf-gcc"

D="$P/dist/SDL2-PowerVR-Test"

mkdir -p "$D/lib"

"$CC" \
    -O2 -Wall \
    -mcpu=cortex-a9 \
    -mfpu=neon \
    -mfloat-abi=hard \
    -I"$P/dist/include/SDL2" \
    "$P/tests/sdl2-sprite/sdl2-sprite.c" \
    -L"$P/dist/lib" \
    -Wl,-rpath,'$ORIGIN/lib' \
    -lSDL2 \
    -o "$D/sdl2-sprite"

file "$D/sdl2-sprite"

echo "=== SPRITE TEST BUILD COMPLETED ==="
