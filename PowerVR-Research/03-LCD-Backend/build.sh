#!/bin/bash
set -euo pipefail
SRC=$(cd "$(dirname "$0")";pwd)
export PVR_LCD_WORK=${PVR_LCD_WORK:-$SRC/work}
export PVR_SYSROOT=${PVR_SYSROOT:-$SRC/sysroot}
export PVR_RUNTIME=${PVR_RUNTIME:-$SRC/runtime}
CC=${CC:-arm-linux-gnueabihf-gcc}
AR=${AR:-arm-linux-gnueabihf-ar}
W=$PVR_LCD_WORK
SYS=$PVR_SYSROOT
mkdir -p "$W/build" "$W/package/lib"
"$CC" --sysroot="$SYS" -B"$SYS/usr/lib/arm-linux-gnueabihf/" \
 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -O2 -g -Wall -Wextra -fPIC \
 -nostdinc -isystem "$("$CC" -print-file-name=include)" -isystem "$SYS/usr/include/arm-linux-gnueabihf" -isystem "$SYS/usr/include" -I"$SRC/src" -c "$SRC/src/pvr_lcd.c" -o "$W/build/pvr_lcd.o"
"$AR" rcs "$W/build/libpvr_lcd.a" "$W/build/pvr_lcd.o"
"$CC" --sysroot="$SYS" -B"$SYS/usr/lib/arm-linux-gnueabihf/" \
 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -O2 -g -Wall -Wextra \
 -nostdinc -isystem "$("$CC" -print-file-name=include)" -isystem "$SYS/usr/include/arm-linux-gnueabihf" -isystem "$SYS/usr/include" -I"$SRC/src" "$SRC/src/benchmark.c" "$W/build/libpvr_lcd.a" \
 -L"$SYS/usr/lib/arm-linux-gnueabihf" -Wl,-rpath-link,"$SYS/usr/lib/arm-linux-gnueabihf" -lEGL -lGLESv2 -o "$W/package/lcd-bench"
"$CC" --sysroot="$SYS" -B"$SYS/usr/lib/arm-linux-gnueabihf/" -O2 -nostdinc -isystem "$("$CC" -print-file-name=include)" -isystem "$SYS/usr/include/arm-linux-gnueabihf" -isystem "$SYS/usr/include" "$SRC/src/fbstate.c" -o "$W/package/fbstate"
python3 "$SRC/package.py"
