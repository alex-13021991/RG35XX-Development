#!/usr/bin/env bash
set -euo pipefail
W=/home/alex/RG35XX/Work/jazz2-powervr
S="$W/sysroot"
BASE="--sysroot=$S -B$S/usr/lib/arm-linux-gnueabihf/ -B$S/usr/lib/gcc/arm-linux-gnueabihf/12/ -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -O2 -fPIC"
INC="-nostdinc -isystem /usr/lib/gcc-cross/arm-linux-gnueabihf/12/include -isystem $S/usr/include/arm-linux-gnueabihf -isystem $S/usr/include"
export CC=arm-linux-gnueabihf-gcc-12 CXX=arm-linux-gnueabihf-g++-12
export CFLAGS="$BASE $INC"
export CXXFLAGS="$BASE -nostdinc++ -isystem $S/usr/include/c++/12 -isystem $S/usr/include/arm-linux-gnueabihf/c++/12 $INC"
export LDFLAGS="--sysroot=$S -B$S/usr/lib/arm-linux-gnueabihf/ -L$S/usr/lib/arm-linux-gnueabihf -L$S/usr/lib/gcc/arm-linux-gnueabihf/12 -Wl,-rpath-link,$S/usr/lib/arm-linux-gnueabihf,-rpath-link,$S/lib/arm-linux-gnueabihf"
export PKG_CONFIG_LIBDIR="$S/usr/lib/arm-linux-gnueabihf/pkgconfig:$S/usr/lib/pkgconfig"
export PKG_CONFIG_SYSROOT_DIR="$S"
mkdir -p "$W/logs" "$W/sdl-build"
if [[ ! -f "$S/usr/lib/libSDL2.so" ]]; then
 cd "$W/sdl-build"
 "$W/SDL2-2.0.8/configure" --host=arm-linux-gnueabihf --prefix=/usr --disable-static \
   --disable-audio --disable-joystick --disable-haptic --disable-video-x11 --disable-video-wayland \
   --disable-video-opengl --disable-video-opengles --disable-video-vulkan --disable-video-kmsdrm \
   > "$W/logs/sdl-configure.log" 2>&1
 make -j8 > "$W/logs/sdl-build.log" 2>&1
 make DESTDIR="$S" install >> "$W/logs/sdl-build.log" 2>&1
fi
cat > "$W/toolchain.cmake" <<EOF
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_SYSROOT "$S")
set(CMAKE_C_COMPILER /usr/bin/arm-linux-gnueabihf-gcc-12)
set(CMAKE_CXX_COMPILER /usr/bin/arm-linux-gnueabihf-g++-12)
set(CMAKE_C_FLAGS_INIT "$CFLAGS")
set(CMAKE_CXX_FLAGS_INIT "$CXXFLAGS")
set(CMAKE_EXE_LINKER_FLAGS_INIT "$LDFLAGS")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "$LDFLAGS")
set(CMAKE_FIND_ROOT_PATH "$S")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
EOF
if [[ ! -f "$S/usr/lib/libopenal.so" ]]; then
 cmake -S "$W/openal-soft-openal-soft-1.18.1" -B "$W/openal-build" -G Ninja \
   -DCMAKE_TOOLCHAIN_FILE="$W/toolchain.cmake" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr \
   -DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF -DALSOFT_TESTS=OFF -DALSOFT_BACKEND_PULSEAUDIO=OFF \
   -DALSOFT_BACKEND_OSS=OFF -DALSOFT_BACKEND_ALSA=ON > "$W/logs/openal-configure.log" 2>&1
 cmake --build "$W/openal-build" --parallel 8 > "$W/logs/openal-build.log" 2>&1
 DESTDIR="$S" cmake --install "$W/openal-build" >> "$W/logs/openal-build.log" 2>&1
fi
if [[ ! -f "$S/usr/lib/libopenmpt.so" ]]; then
 cd "$W/libopenmpt-0.5.34+release.autotools"
 export ZLIB_CFLAGS="-I$S/usr/include" ZLIB_LIBS="-L$S/usr/lib/arm-linux-gnueabihf -lz"
 ./configure --host=arm-linux-gnueabihf --prefix=/usr --with-sysroot="$S" --disable-openmpt123 \
   --disable-examples --disable-tests --disable-doxygen-doc --without-mpg123 --without-ogg \
   --without-vorbis --without-vorbisfile --without-portaudio --without-portaudiocpp \
   --without-pulseaudio --without-sndfile --without-flac --disable-static --enable-shared \
   > "$W/logs/openmpt-configure.log" 2>&1
 make -j8 > "$W/logs/openmpt-build.log" 2>&1
 make DESTDIR="$S" install >> "$W/logs/openmpt-build.log" 2>&1
fi
echo 'Hard-float SDL2/OpenAL/libopenmpt ready'
