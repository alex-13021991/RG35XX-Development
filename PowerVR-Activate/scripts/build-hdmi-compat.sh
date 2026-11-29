#!/usr/bin/env bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=${WORK:-"$HOME/RG35XX/Work/PowerVR-Activate-build"}
SDK=${SDK:-"$HOME/RG35XX/RG35XX-SDK/miyoo-gcc-7.3.0"}
mkdir -p "$WORK"
WORK=$(cd "$WORK" && pwd)
python3 "$ROOT/scripts/prepare-kernel-source.py" "$WORK" | tee "$WORK/prepare-source.log"
COMMIT=$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["sha"])' "$ROOT/metadata/kernel-source.json")
KERNEL="$WORK/s500_kernel-$COMMIT"
export LD_LIBRARY_PATH="$SDK/lib"
cp "$KERNEL/include/linux/compiler-gcc4.h" "$KERNEL/include/linux/compiler-gcc7.h"
mkdir -p "$WORK/module"
cp "$ROOT/sources/hdmi_compat/hdmi_compat.c" "$ROOT/sources/hdmi_compat/Makefile" "$WORK/module/"
make -C "$KERNEL" ARCH=arm CROSS_COMPILE="$SDK/bin/arm-linux-" rg35xx_atm7039_defconfig > "$WORK/configure.log" 2>&1
make -C "$KERNEL" ARCH=arm CROSS_COMPILE="$SDK/bin/arm-linux-" HOSTCFLAGS=-fcommon -j8 modules_prepare > "$WORK/modules-prepare.log" 2>&1
make -C "$KERNEL" ARCH=arm CROSS_COMPILE="$SDK/bin/arm-linux-" HOSTCFLAGS=-fcommon M="$WORK/module" modules > "$WORK/module-build.log" 2>&1
"$SDK/bin/arm-linux-readelf" -h -A -Ws "$WORK/module/hdmi_compat.ko" > "$WORK/elf-report.txt"
"$SDK/bin/arm-linux-objdump" -d "$WORK/module/hdmi_compat.ko" > "$WORK/disassembly.txt"
"$SDK/bin/arm-linux-objcopy" -O binary --only-section=.text "$ROOT/sources/hdmi_compat/hdmi_compat.ko" "$WORK/reference.text"
"$SDK/bin/arm-linux-objcopy" -O binary --only-section=.text "$WORK/module/hdmi_compat.ko" "$WORK/rebuilt.text"
cmp "$WORK/reference.text" "$WORK/rebuilt.text"
sha256sum "$WORK/module/hdmi_compat.ko" | tee "$WORK/result-SHA256SUMS"
printf 'Собрано: %s\nМашинный .text совпадает с проверенным модулем.\n' "$WORK/module/hdmi_compat.ko"
