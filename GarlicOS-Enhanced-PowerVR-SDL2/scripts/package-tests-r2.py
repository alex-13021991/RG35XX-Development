#!/usr/bin/env python3

from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

P = Path(__file__).resolve().parent.parent
R = P / "releases"

old = R / "SDL2-PowerVR-Test-0.1.0-dev.zip"
new = R / "SDL2-PowerVR-Test-0.1.0-dev-r2.zip"

D = P / "dist/SDL2-PowerVR-Test"

files = {
    "CFW/SDL2-PowerVR-Test/sdl2-sprite":
        D / "sdl2-sprite",

    "Roms/APPS/SDL2 PowerVR Sprite Test.sh":
        P / "launchers/SDL2 PowerVR Sprite Test.sh",
}

with ZipFile(old) as src:
    assert src.testzip() is None

    assert src.read(
        "CFW/SDL2-PowerVR-Test/lib/libSDL2-2.0.so.0"
    ) == (D / "lib/libSDL2-2.0.so.0").read_bytes()

    assert all(p.is_file() for p in files.values())

    with ZipFile(new, "w", ZIP_DEFLATED,
                 compresslevel=9) as dst:

        for info in src.infolist():
            dst.writestr(info, src.read(info.filename))

        for name, path in files.items():
            dst.write(path, name)

with ZipFile(new) as z:
    assert z.testzip() is None
    z.printdir()

print("ZIP verification: OK")
print(new)
