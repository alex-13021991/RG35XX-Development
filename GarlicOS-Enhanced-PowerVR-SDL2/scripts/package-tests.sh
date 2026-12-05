#!/usr/bin/env bash

set -euo pipefail

P="$(cd "$(dirname "$0")/.." && pwd)"

F="${FIRMWARE_TREE:-$HOME/RG35XX/RG35XX-FirmWare/GarlicOS-Enhanced}"

DATA="$F/partitions/p4"
OUT="$P/releases"

TMP="$(mktemp -d)"

trap 'rm -rf -- "$TMP"' EXIT

mkdir -p "$OUT"

# Direct PowerVR tests

A="$TMP/direct"

mkdir -p "$A/CFW/PowerVR-Direct-Test"
mkdir -p "$A/Roms/APPS"

for BIN in egl-direct egl-direct-vsync egl-direct-motion
do
    install -m 755 \
        "$DATA/CFW/PowerVR-Direct-Test/$BIN" \
        "$A/CFW/PowerVR-Direct-Test/$BIN"
done

install -m 644 \
    "$DATA/CFW/PowerVR-Direct-Test/powervr.ini" \
    "$A/CFW/PowerVR-Direct-Test/powervr.ini"

install -m 755 \
    "$DATA/Roms/APPS/PowerVR Motion Test.sh" \
    "$A/Roms/APPS/PowerVR Motion Test.sh"

# Additional launchers for direct EGL tests

for TYPE in egl-direct egl-direct-vsync
do
    case "$TYPE" in
        egl-direct)
            NAME="PowerVR EGL Test.sh"
            ;;
        egl-direct-vsync)
            NAME="PowerVR VSync Test.sh"
            ;;
    esac

    cat > "$A/Roms/APPS/$NAME" <<SH
#!/bin/sh

DIR=/mnt/mmc/CFW/PowerVR-Direct-Test

cd "\$DIR" || exit 1

exec > "\$DIR/$TYPE.log" 2>&1

exec /usr/sbin/powervr-run ./$TYPE
SH

    chmod 755 "$A/Roms/APPS/$NAME"
done

# SDL2 PowerVR test

B="$TMP/sdl2"

mkdir -p "$B/CFW/SDL2-PowerVR-Test/lib"
mkdir -p "$B/Roms/APPS"

D="$P/dist/SDL2-PowerVR-Test"

install -m 755 \
    "$D/sdl2-motion" \
    "$B/CFW/SDL2-PowerVR-Test/sdl2-motion"

install -m 755 \
    "$D/lib/libSDL2-2.0.so.0" \
    "$B/CFW/SDL2-PowerVR-Test/lib/libSDL2-2.0.so.0"

install -m 644 \
    "$D/powervr.ini" \
    "$B/CFW/SDL2-PowerVR-Test/powervr.ini"

install -m 755 \
    "$P/launchers/SDL2 PowerVR Motion Test.sh" \
    "$B/Roms/APPS/SDL2 PowerVR Motion Test.sh"

install -m 644 \
    "$P/dist/share/licenses/SDL2/LICENSE.txt" \
    "$B/CFW/SDL2-PowerVR-Test/LICENSE-SDL2.txt"

# Create and verify ZIP archives

python3 - "$TMP" <<'PY'
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import sys

root = Path(sys.argv[1])

packages = {
    "direct": "PowerVR-Direct-Test-0.1.0.zip",
    "sdl2": "SDL2-PowerVR-Test-0.1.0-dev.zip",
}

for directory, filename in packages.items():
    source = root / directory
    archive = root / filename

    with ZipFile(archive, "w", ZIP_DEFLATED,
                 compresslevel=9) as z:
        for path in sorted(source.rglob("*")):
            if path.is_file():
                z.write(path, path.relative_to(source))

    with ZipFile(archive) as z:
        assert z.testzip() is None
        print(f"\n=== {filename} ===")
        z.printdir()

    print("ZIP verification: OK")
PY

install -m 644 "$TMP/"*.zip "$OUT/"

cd "$OUT"

sha256sum \
    PowerVR-Direct-Test-0.1.0.zip \
    SDL2-PowerVR-Test-0.1.0-dev.zip \
    > SHA256SUMS

sha256sum -c SHA256SUMS

echo "=== PACKAGING COMPLETED ==="

ls -lh *.zip SHA256SUMS
