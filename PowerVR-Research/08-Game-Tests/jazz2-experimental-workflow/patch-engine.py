from pathlib import Path
import shutil
work=Path('/home/alex/RG35XX/Work/jazz2-powervr')
engine=work/'engine'
if (work/'patched.ready').exists(): raise SystemExit('Already patched')
main=engine/'Sources/Main.cpp'
main.write_text(main.read_text().replace('#include <RgRumble.h>','#include "nCine/Backends/RgRumble.h"'))
cmake=engine/'CMakeLists.txt'
cmake.write_text(cmake.read_text()+'''
# PowerVR DDK libraries have no SONAME: link by name, never bake a build-machine path.
foreach(pvr_target EGL::EGL OpenGLES2::GLES2)
    if(TARGET ${pvr_target})
        set_target_properties(${pvr_target} PROPERTIES IMPORTED_NO_SONAME TRUE)
    endif()
endforeach()
''')
cpp=engine/'Sources/nCine/Backends/SdlGfxDevice.cpp'
s=cpp.read_text()
s=s.replace('static Rg35xx::Framebuffer rgDisplay;', '''static Rg35xx::Framebuffer rgDisplay;
#if defined(JAZZ2_POWERVR)
#include "RgEgl.h"
static Rg35xx::EglDisplay rgPvr;
#endif''')
s=s.replace('void SdlGfxDevice::initDevice(int windowPosX, int windowPosY, bool isResizable)\n\t{', '''void SdlGfxDevice::initDevice(int windowPosX, int windowPosY, bool isResizable)
\t{
#if defined(JAZZ2_POWERVR)
        if (!rgPvr.openDisplay()) { std::fflush(nullptr); std::_Exit(EXIT_FAILURE); }
        _windowHandle = SDL_CreateWindow("Jazz2 PowerVR",0,0,rgPvr.width,rgPvr.height,0);
        if (!_windowHandle) { std::fflush(nullptr); std::_Exit(EXIT_FAILURE); }
        _width = _drawableWidth = rgPvr.width;
        _height = _drawableHeight = rgPvr.height;
        initDeviceViewport();
        return;
#endif''')
s=s.replace('void SdlGfxDevice::update()\n\t{\n#if defined(WITH_RHI_SOFTWARE)',
'''void SdlGfxDevice::update()
\t{
#if defined(JAZZ2_POWERVR)
        rgPvr.present();
#elif defined(WITH_RHI_SOFTWARE)''')
s=s.replace('void SdlGfxDevice::setSwapInterval(int interval)\n\t{', '''void SdlGfxDevice::setSwapInterval(int interval)
\t{
#if defined(JAZZ2_POWERVR)
        (void)interval; return;
#endif''')
s=s.replace('void SdlGfxDevice::queryDrawableSize(SDL_Window* windowHandle, int fallbackWidth, int fallbackHeight, int& width, int& height)\n\t{',
'''void SdlGfxDevice::queryDrawableSize(SDL_Window* windowHandle, int fallbackWidth, int fallbackHeight, int& width, int& height)
\t{
#if defined(JAZZ2_POWERVR)
        width=rgPvr.width; height=rgPvr.height; return;
#endif''')
s=s.replace('SdlGfxDevice::~SdlGfxDevice()\n\t{', '''SdlGfxDevice::~SdlGfxDevice()
\t{
#if defined(JAZZ2_POWERVR)
        rgPvr.closeDisplay();
#endif''')
cpp.write_text(s)
fb=engine/'Sources/nCine/Backends/RgFramebuffer.h'
s=fb.read_text()
marker='    void probeTiming() {'
assert marker in s
method='''    // glReadPixels supplies bottom-up RGBA, fb0 uses top-down native pixels.
    void presentRGBA(const unsigned char* pixels) {
        if(mapping==MAP_FAILED || !pixels) return;
        const unsigned bytes=var.bits_per_pixel/8;
        auto* dst=static_cast<uint8_t*>(mapping)+var.yoffset*fix.line_length+var.xoffset*bytes;
        for(unsigned y=0;y<480;++y,dst+=fix.line_length) {
            const auto* src=pixels+(479-y)*640*4;
            if(bytes==4 && var.red.offset==0 && var.green.offset==8 && var.blue.offset==16) {
                memcpy(dst,src,640*4);
            } else if(bytes==4) {
                auto* out=reinterpret_cast<uint32_t*>(dst);
                for(unsigned x=0;x<640;++x) out[x]=(uint32_t(src[x*4])<<var.red.offset)|
                    (uint32_t(src[x*4+1])<<var.green.offset)|(uint32_t(src[x*4+2])<<var.blue.offset)|alpha;
            } else {
                auto* out=reinterpret_cast<uint16_t*>(dst);
                for(unsigned x=0;x<640;++x) out[x]=((src[x*4]>>3)<<11)|((src[x*4+1]>>2)<<5)|(src[x*4+2]>>3);
            }
        }
    }
'''
fb.write_text(s.replace(marker,method+marker))
cpu=engine/'Sources/Shared/Cpu.cpp'
s=cpu.read_text().replace('#if defined(JAZZ2_RG35XX)\n#include "../nCine/Backends/RgMemset.h"',
    '#if defined(JAZZ2_RG35XX) && !defined(JAZZ2_POWERVR)\n#include "../nCine/Backends/RgMemset.h"')
cpu.write_text(s)
shutil.copy2(Path(__file__).with_name('RgEgl.h'),engine/'Sources/nCine/Backends/RgEgl.h')
(work/'patched.ready').touch()
print('Patched EGL/GLES2 presentation in isolated engine')
