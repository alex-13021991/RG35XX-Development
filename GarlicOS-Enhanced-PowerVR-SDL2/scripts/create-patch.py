#!/usr/bin/env python3

from pathlib import Path
import difflib

P = Path(__file__).resolve().parent.parent
S = P / "sources/SDL2-2.28.4"

patch = []

def modify(name, replacements):
    old = (S / name).read_text()
    new = old

    for a, b in replacements:
        if new.count(a) != 1:
            raise RuntimeError(
                f"Unexpected source: {name}: {a}"
            )
        new = new.replace(a, b, 1)

    patch.extend(difflib.unified_diff(
        old.splitlines(True),
        new.splitlines(True),
        fromfile="a/" + name,
        tofile="b/" + name
    ))

    print("OK:", name)

modify("CMakeLists.txt", [
    (
        'set_option(SDL_OFFSCREEN           '
        '"Use offscreen video driver" ON)',
        'set_option(SDL_OFFSCREEN           '
        '"Use offscreen video driver" ON)\n'
        'set_option(SDL_POWERVR '
        '"Use RG35XX PowerVR video driver" OFF)'
    ),
    (
        '    CheckOpenGLES()\n    CheckWayland()',
        '    CheckOpenGLES()\n'
        '    if(SDL_POWERVR)\n'
        '      if(NOT SDL_VIDEO_OPENGL_EGL OR '
        'NOT SDL_VIDEO_OPENGL_ES2)\n'
        '        message(FATAL_ERROR '
        '"PowerVR requires EGL and GLES2")\n'
        '      endif()\n'
        '      set(SDL_VIDEO_DRIVER_POWERVR 1)\n'
        '      list(APPEND SOURCE_FILES '
        '${SDL2_SOURCE_DIR}/src/video/powervr/'
        'SDL_powervrvideo.c)\n'
        '      set(HAVE_POWERVR TRUE)\n'
        '      set(HAVE_SDL_VIDEO TRUE)\n'
        '    endif()\n'
        '    CheckWayland()'
    )
])

modify("include/SDL_config.h.cmake", [
    (
        '#cmakedefine SDL_VIDEO_DRIVER_OFFSCREEN '
        '@SDL_VIDEO_DRIVER_OFFSCREEN@',
        '#cmakedefine SDL_VIDEO_DRIVER_POWERVR '
        '@SDL_VIDEO_DRIVER_POWERVR@\n'
        '#cmakedefine SDL_VIDEO_DRIVER_OFFSCREEN '
        '@SDL_VIDEO_DRIVER_OFFSCREEN@'
    )
])

modify("src/video/SDL_sysvideo.h", [
    (
        'extern VideoBootStrap OFFSCREEN_bootstrap;',
        'extern VideoBootStrap POWERVR_bootstrap;\n'
        'extern VideoBootStrap OFFSCREEN_bootstrap;'
    )
])

modify("src/video/SDL_video.c", [
    (
        '#if SDL_VIDEO_DRIVER_OFFSCREEN\n'
        '    &OFFSCREEN_bootstrap,',
        '#if SDL_VIDEO_DRIVER_POWERVR\n'
        '    &POWERVR_bootstrap,\n'
        '#endif\n'
        '#if SDL_VIDEO_DRIVER_OFFSCREEN\n'
        '    &OFFSCREEN_bootstrap,'
    )
])

name = "src/video/powervr/SDL_powervrvideo.c"
src = (P / "backend/SDL_powervrvideo.c").read_text()

patch.extend(difflib.unified_diff(
    [],
    src.splitlines(True),
    fromfile="/dev/null",
    tofile="b/" + name
))

out = P / "patches/0001-powervr-direct-egl.patch"
out.write_text("".join(patch))

print("PATCH CREATED:", out)
