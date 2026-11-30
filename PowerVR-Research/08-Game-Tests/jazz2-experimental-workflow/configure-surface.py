from pathlib import Path
import shutil
w=Path('/home/alex/RG35XX/Work/jazz2-powervr')
p=w/'engine/Sources/nCine/Backends/SdlGfxDevice.cpp'
s=p.read_text()
old='''        _windowHandle = SDL_CreateWindow("Jazz2 PowerVR",0,0,640,480,0);
        if (!_windowHandle || !rgPvr.openDisplay()) { std::fflush(nullptr); std::_Exit(EXIT_FAILURE); }
        _width = _drawableWidth = 640;
        _height = _drawableHeight = 480;'''
new='''        if (!rgPvr.openDisplay()) { std::fflush(nullptr); std::_Exit(EXIT_FAILURE); }
        _windowHandle = SDL_CreateWindow("Jazz2 PowerVR",0,0,rgPvr.width,rgPvr.height,0);
        if (!_windowHandle) { std::fflush(nullptr); std::_Exit(EXIT_FAILURE); }
        _width = _drawableWidth = rgPvr.width;
        _height = _drawableHeight = rgPvr.height;'''
if old in s: s=s.replace(old,new)
s=s.replace('width=640; height=480; return;','width=rgPvr.width; height=rgPvr.height; return;')
marker='void SdlGfxDevice::setResolution(bool fullscreen, int width, int height)\n\t{'
if 'PVR_FIXED_SURFACE' not in s:
    assert marker in s
    s=s.replace(marker,marker+'''
#if defined(JAZZ2_POWERVR)
        // PVR_FIXED_SURFACE: the EGL pbuffer owns physical drawable dimensions.
        (void)fullscreen; (void)width; (void)height;
        _width=_drawableWidth=rgPvr.width;
        _height=_drawableHeight=rgPvr.height;
        return;
#endif
''')
p.write_text(s)
shutil.copy2(Path(__file__).with_name('RgEgl.h'),p.with_name('RgEgl.h'))
print('Configured selectable 320x240 / 640x480 GPU surface')
