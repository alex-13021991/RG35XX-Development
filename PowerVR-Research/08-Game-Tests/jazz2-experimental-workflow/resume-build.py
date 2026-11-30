from pathlib import Path
import subprocess
p=Path('/home/alex/RG35XX/Work/jazz2-powervr/engine/Sources/Main.cpp')
p.write_text(p.read_text().replace('#include <RgRumble.h>','#include "nCine/Backends/RgRumble.h"'))
cmake=p.parents[1]/'CMakeLists.txt'
if 'IMPORTED_NO_SONAME TRUE' not in cmake.read_text():
    cmake.write_text(cmake.read_text()+'''\nforeach(pvr_target EGL::EGL OpenGLES2::GLES2)
    if(TARGET ${pvr_target})
        set_target_properties(${pvr_target} PROPERTIES IMPORTED_NO_SONAME TRUE)
    endif()
endforeach()\n''')
subprocess.run(['bash','/mnt/d/Temp/RG35XX/Out/Jazz2-PowerVR/workflow/build-game.sh'],check=True)
