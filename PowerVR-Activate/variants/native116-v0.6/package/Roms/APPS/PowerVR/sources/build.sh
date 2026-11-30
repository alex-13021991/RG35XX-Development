#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
SDK=${SDK:-"$HOME/RG35XX/RG35XX-SDK/miyoo-gcc-7.3.0"}
export LD_LIBRARY_PATH="$SDK/lib"
tar xzf dtc-v1.7.0.tar.gz
L="$PWD/dtc-1.7.0/libfdt"
"$SDK/bin/arm-linux-gcc" -static -O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=softfp -I"$L" fdt-enable.c "$L"/fdt*.c -o fdt-enable
R=${RUNTIME:-"$HOME/RG35XX/Work/powervr-patch/runtime"}
"$SDK/bin/arm-linux-gcc" -nostdlib -fno-pie -no-pie -O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -Wl,-e,_start -Wl,--dynamic-linker,/mnt/mmc/CFW/PowerVR/runtime/ld-linux-armhf.so.3 gles-probe.c -L"$R" -Wl,-rpath-link,"$R" -l:libdl.so.2 -l:libc.so.6 -l:libgcc_s.so.1 -o gles-probe

"$SDK/bin/arm-linux-gcc" -O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=softfp audio-test.c -lasound -o audio-test
