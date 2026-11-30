#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
SDK="$HOME/RG35XX/RG35XX-SDK/miyoo-gcc-7.3.0"
export LD_LIBRARY_PATH="$SDK/lib"
"$SDK/bin/arm-linux-gcc" -nostdlib -fno-pie -no-pie -O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -Wl,-e,_start -Wl,--dynamic-linker,/mnt/data/pvr-koriki/ld-linux-armhf.so.3 gles-probe.c -L"$PWD/koriki-runtime" -Wl,-rpath-link,"$PWD/koriki-runtime" -l:libdl.so.2 -l:libc.so.6 -l:libgcc_s.so.1 -o gles-probe
