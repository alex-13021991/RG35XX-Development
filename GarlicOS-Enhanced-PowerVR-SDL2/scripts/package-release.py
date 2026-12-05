#!/usr/bin/env python3

from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import hashlib

P = Path(__file__).resolve().parent.parent
R = P / "releases"
D = P / "dist"
T = D / "SDL2-PowerVR-Test"

VERSION = "0.1.0"

EXPECTED = (
    "2fc0e5600155ac4f5ba0508eb2bceaeaa"
    "ef990ea21843e9ed5740222baa7cb4d"
)

LIB = (
    P / "build/backup-0.1.0-dev3/"
    "libSDL2-2.0.so.0.2800.4"
)

LICENSE = D / "share/licenses/SDL2/LICENSE.txt"
INI = T / "powervr.ini"

BINARIES = [
    "sdl2-motion",
    "sdl2-sprite",
    "sdl2-fbo",
    "sdl2-device",
    "sdl2-rumble",
]

assert hashlib.sha256(LIB.read_bytes()).hexdigest() == EXPECTED
assert LICENSE.is_file()
assert INI.is_file()
assert (D / "include/SDL2/SDL.h").is_file()

for name in BINARIES:
    assert (T / name).is_file(), name

print("Tested library SHA256: OK")

R.mkdir(exist_ok=True)

def archive(name):
    path = R / f"SDL2-PowerVR-{name}-{VERSION}.zip"

    if path.exists():
        raise RuntimeError(f"Archive already exists: {path}")

    return ZipFile(
        path, "x", ZIP_DEFLATED, compresslevel=9
    )

def write_text(z, name, text, executable=False):
    info = ZipInfo(name)
    info.create_system = 3
    info.external_attr = (
        (0o100755 if executable else 0o100644) << 16
    )
    info.compress_type = ZIP_DEFLATED

    z.writestr(info, text)

def common(z, prefix=""):
    z.write(LIB, prefix + "lib/libSDL2-2.0.so.0")
    z.write(INI, prefix + "powervr.ini")
    z.write(LICENSE, prefix + "LICENSE-SDL2.txt")
    write_text(z, prefix + "VERSION", VERSION + "\n")

# Runtime

with archive("Runtime") as z:
    common(z)

    write_text(z, "README.txt", """\
SDL2 PowerVR 0.1.0
Based on SDL2 2.28.4.

Target: original Anbernic RG35XX (2022)
Firmware: GarlicOS Enhanced 1.4.9-0.4
ABI: ARM hard-float, glibc

Keep the library private to your application.
Do not replace the system SDL2 or RetroArch libraries.

Place powervr.ini in the application working directory.

Launch:
    /usr/sbin/powervr-run env SDL_VIDEODRIVER=powervr SDL_AUDIODRIVER=alsa ./game

The application must load the private SDL2 library,
for example using RPATH $ORIGIN/lib.
""")

# Developer SDK

with archive("SDK") as z:
    common(z)

    # Regular files for compatibility with Windows ZIP tools.
    z.write(LIB, "lib/libSDL2.so")
    z.write(LIB, "lib/libSDL2-2.0.so")
    z.write(LIB, "lib/libSDL2-2.0.so.0.2800.4")

    for header in sorted((D / "include/SDL2").rglob("*")):
        if header.is_file():
            z.write(header, header.relative_to(D).as_posix())

    write_text(z, "lib/pkgconfig/sdl2.pc", """\
prefix=${pcfiledir}/../..
exec_prefix=${prefix}
libdir=${prefix}/lib
includedir=${prefix}/include

Name: sdl2
Description: SDL2 with RG35XX PowerVR backend
Version: 2.28.4
Libs: -L${libdir} -lSDL2
Cflags: -I${includedir}/SDL2 -D_REENTRANT
""")

    write_text(z, "README.txt", """\
SDL2 PowerVR Developer SDK 0.1.0

ARM Cortex-A9, NEON, hard-float, glibc.

This is an SDL2 development package, not a full
cross-compilation toolchain.

Use a compatible ARM Linux Buildroot SDK.

Compiler flags:
    -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard

Add include/SDL2 to the header search path.
Add lib/ to the library search path.
Link with -lSDL2.

Use the private runtime library on the device.
Recommended application RPATH: $ORIGIN/lib.

SDL2 upstream version: 2.28.4
PowerVR backend version: 0.1.0
""")

# Complete test package

DIR = "/mnt/mmc/CFW/SDL2-PowerVR-0.1.0"
PREFIX = "CFW/SDL2-PowerVR-0.1.0/"

TESTS = [
    ("Motion",   "sdl2-motion", 0, 0),
    ("Sprite",   "sdl2-sprite", 0, 0),
    ("FBO",      "sdl2-fbo",    0, 0),
    ("Device",   "sdl2-device", 0, 0),
    ("Rumble",   "sdl2-rumble", 0, 0),
    ("Controls", "sdl2-device", 1, 0),
    ("Quit",     "sdl2-motion", 0, 1),
]

with archive("Test") as z:
    common(z, PREFIX)

    for name in BINARIES:
        z.write(T / name, PREFIX + name)

    for title, binary, escape, quit_mode in TESTS:
        launcher = f"""#!/bin/sh
DIR={DIR}
cd "$DIR" || exit 1
exec > "$DIR/{title.lower()}.log" 2>&1

exec /usr/sbin/powervr-run \\
    env SDL_VIDEODRIVER=powervr \\
        SDL_AUDIODRIVER=alsa \\
        SDL_RG35XX_VOLUME_KEYS=1 \\
        SDL_RG35XX_MENU_ESCAPE={escape} \\
        SDL_RG35XX_MENU_QUIT={quit_mode} \\
    ./{binary}
"""

        write_text(
            z,
            f"Roms/APPS/PowerVR 0.1.0 {title}.sh",
            launcher,
            executable=True
        )

    regression = f"""#!/bin/sh
DIR={DIR}
cd "$DIR" || exit 1
exec > "$DIR/regression.log" 2>&1

echo "=== SDL2 PowerVR 0.1.0 Regression Test ==="
sha256sum lib/libSDL2-2.0.so.0

for TEST in sdl2-motion sdl2-sprite sdl2-fbo sdl2-device sdl2-rumble
do
    echo "=== START: $TEST ==="

    /usr/sbin/powervr-run \\
        env SDL_VIDEODRIVER=powervr \\
            SDL_AUDIODRIVER=alsa \\
            SDL_RG35XX_VOLUME_KEYS=1 \\
            SDL_RG35XX_MENU_ESCAPE=0 \\
            SDL_RG35XX_MENU_QUIT=0 \\
        "./$TEST"

    RC=$?
    echo "=== RESULT: $TEST = $RC ==="
    [ "$RC" -eq 0 ] || exit "$RC"
done

echo "=== ALL REGRESSION TESTS PASSED ==="
"""

    write_text(
        z,
        "Roms/APPS/PowerVR 0.1.0 Regression.sh",
        regression,
        executable=True
    )

    write_text(z, "README.txt", """\
SDL2 PowerVR Test 0.1.0

Extract to the root of the DATA partition
of the first SD card.

Merge the CFW and Roms directories.

Requires GarlicOS Enhanced 1.4.9-0.4
with PowerVR enabled.

Launch tests from APPS.

Controls Test: test volume keys and MENU Escape.
Quit Test: press MENU to exit early.
Regression: run all five test binaries.

Logs:
CFW/SDL2-PowerVR-0.1.0/

Not intended for stock GarlicOS, RG35XX Plus,
RG35XX 2024 or H700 devices.
""")

# Validate the generated archives and library contents.

for name in ("Runtime", "SDK", "Test"):
    path = R / f"SDL2-PowerVR-{name}-{VERSION}.zip"

    with ZipFile(path) as z:
        assert z.testzip() is None

        libraries = [
            n for n in z.namelist()
            if n.endswith("/libSDL2-2.0.so.0")
        ]

        assert len(libraries) == 1

        assert hashlib.sha256(
            z.read(libraries[0])
        ).hexdigest() == EXPECTED

    print(f"OK: {path.name} ({path.stat().st_size} bytes)")

print("=== RELEASE PACKAGE VERIFICATION PASSED ===")
