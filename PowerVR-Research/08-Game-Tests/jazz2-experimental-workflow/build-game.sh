#!/usr/bin/env bash
set -euo pipefail
W=/home/alex/RG35XX/Work/jazz2-powervr
S="$W/sysroot"
unset LD_LIBRARY_PATH
export PKG_CONFIG_LIBDIR="$S/usr/lib/arm-linux-gnueabihf/pkgconfig:$S/usr/lib/pkgconfig"
export PKG_CONFIG_SYSROOT_DIR="$S"
cmake -S "$W/engine" -B "$W/build" -G Ninja \
 -DCMAKE_TOOLCHAIN_FILE="$W/toolchain.cmake" -DCMAKE_BUILD_TYPE=Release \
 -DNCINE_OVERRIDE_CONTENT_PATH=Content/ -DNCINE_PREFERRED_RHI=OpenGL -DNCINE_RHI_GL_PROFILE=ES2 \
 -DNCINE_PREFERRED_BACKEND=SDL2 -DNCINE_RHI_USE_FB16=OFF \
 -DDISABLE_RESCALE_SHADERS=ON \
 -DNCINE_WITH_AUDIO=ON -DNCINE_WITH_VORBIS=OFF -DNCINE_WITH_OPENMPT=ON \
 -DOPENAL_INCLUDE_DIR="$S/usr/include/AL" -DOPENAL_LIBRARY="$S/usr/lib/libopenal.so" \
 -DLIBOPENMPT_INCLUDE_DIR="$S/usr/include/libopenmpt" -DLIBOPENMPT_LIBRARY="$S/usr/lib/libopenmpt.so" \
 -DSDL2_INCLUDE_DIR="$S/usr/include/SDL2" -DSDL2_LIBRARY="$S/usr/lib/libSDL2.so" \
 -DOPENGLES2_LIBRARY="$S/usr/lib/arm-linux-gnueabihf/libGLESv2.so" -DOPENGLES2_INCLUDE_DIR="$S/usr/include" \
 -DEGL_LIBRARY="$S/usr/lib/arm-linux-gnueabihf/libEGL.so" -DEGL_INCLUDE_DIR="$S/usr/include" \
 -DWITH_MULTIPLAYER=OFF -DWITH_ONLINE_MULTIPLAYER=OFF -DCMAKE_DISABLE_FIND_PACKAGE_CURL=ON \
 -DCMAKE_DISABLE_FIND_PACKAGE_OpenGL=ON -DNCINE_WITH_BACKWARD=OFF -DNCINE_DOWNLOAD_DEPENDENCIES=OFF \
 -DNCINE_LINKTIME_OPTIMIZATION=OFF -DDEATH_CPU_USE_IFUNC=OFF -DNCINE_VERSION_FROM_GIT=OFF \
 -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG -DJAZZ2_RG35XX -DJAZZ2_POWERVR -DJAZZ2_LOGICAL_WIDTH=384 -DJAZZ2_LOGICAL_HEIGHT=288 -I$W/engine/Sources/nCine/Backends" \
 -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG -DJAZZ2_RG35XX -DJAZZ2_POWERVR -DJAZZ2_LOGICAL_WIDTH=384 -DJAZZ2_LOGICAL_HEIGHT=288 -I$W/engine/Sources/nCine/Backends" \
 -DCMAKE_EXPORT_COMPILE_COMMANDS=ON > "$W/logs/configure-game.log" 2>&1
cmake --build "$W/build" --target jazz2 --parallel 8 > "$W/logs/build-game.log" 2>&1
echo 'Jazz2 GLES2 glibc/hard-float build complete'
