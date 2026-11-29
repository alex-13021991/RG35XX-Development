#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
SDK=${SDK:-"$HOME/RG35XX/RG35XX-SDK/miyoo-gcc-7.3.0"}
KERNEL_DIR=${KERNEL_DIR:-"$HOME/RG35XX/Work/hdmi-compat/source/s500_kernel-rg35xx"}
export LD_LIBRARY_PATH="$SDK/lib"
# Linux 3.10 compiler header compatibility; only touch a disposable work copy.
if [ ! -f "$KERNEL_DIR/include/linux/compiler-gcc7.h" ]; then
 cp "$KERNEL_DIR/include/linux/compiler-gcc4.h" "$KERNEL_DIR/include/linux/compiler-gcc7.h"
fi
make -C "$KERNEL_DIR" ARCH=arm CROSS_COMPILE="$SDK/bin/arm-linux-" rg35xx_atm7039_defconfig
make -C "$KERNEL_DIR" ARCH=arm CROSS_COMPILE="$SDK/bin/arm-linux-" HOSTCFLAGS=-fcommon -j8 modules_prepare
make -C "$KERNEL_DIR" ARCH=arm CROSS_COMPILE="$SDK/bin/arm-linux-" HOSTCFLAGS=-fcommon M="$PWD" modules
