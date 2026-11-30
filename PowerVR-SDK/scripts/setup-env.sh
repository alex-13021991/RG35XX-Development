#!/bin/bash
# Source this file in a shell used only for SDK builds.
RG35XX_SDK=$(cd "$(dirname "${BASH_SOURCE[0]}")/..";pwd)
export RG35XX_SDK
export CC="$RG35XX_SDK/bin/rg35xx-cc" CXX="$RG35XX_SDK/bin/rg35xx-cxx"
export PKG_CONFIG="$RG35XX_SDK/bin/rg35xx-pkg-config"
export CMAKE_TOOLCHAIN_FILE="$RG35XX_SDK/cmake/rg35xx-powervr.cmake"
