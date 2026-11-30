// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <vector>
#include <cstdlib>
#include <string>
#include "RgFramebuffer.h"

namespace Rg35xx {
class EglDisplay {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    Framebuffer framebuffer;
    std::vector<unsigned char> pixels;
    std::vector<uint16_t> rgb565;
    unsigned frames = 0;
    double started = 0;
    unsigned totalFrames = 0;
public:
    int width=640,height=480;
    bool openDisplay() {
        if (const char* size=std::getenv("JAZZ2_PVR_SURFACE")) {
            if (std::strcmp(size,"320x240")==0) { width=320; height=240; }
        }
        if (!framebuffer.openDisplay()) return false;
        display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        EGLint major=0,minor=0;
        if (display == EGL_NO_DISPLAY || !eglInitialize(display,&major,&minor)) return failed("eglInitialize");
        if (!eglBindAPI(EGL_OPENGL_ES_API)) return failed("eglBindAPI");
        const EGLint attributes[] = {EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,
            EGL_RED_SIZE,5,EGL_GREEN_SIZE,6,EGL_BLUE_SIZE,5,EGL_DEPTH_SIZE,16,EGL_NONE};
        EGLConfig config{}; EGLint count=0;
        if (!eglChooseConfig(display,attributes,&config,1,&count) || !count) return failed("eglChooseConfig");
        const EGLint size[] = {EGL_WIDTH,width,EGL_HEIGHT,height,EGL_NONE};
        surface=eglCreatePbufferSurface(display,config,size);
        const EGLint version[] = {EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};
        context=eglCreateContext(display,config,EGL_NO_CONTEXT,version);
        if (surface==EGL_NO_SURFACE || context==EGL_NO_CONTEXT || !eglMakeCurrent(display,surface,surface,context))
            return failed("eglMakeCurrent");
        pixels.resize(width*height*4);
        rgb565.resize(width*height);
        fprintf(stderr,"PowerVR EGL %d.%d renderer=%s version=%s\n",major,minor,glGetString(GL_RENDERER),glGetString(GL_VERSION));
        return true;
    }
    bool failed(const char* name) {
        fprintf(stderr,"PowerVR: %s failed EGL=0x%x\n",name,eglGetError());
        closeDisplay(); return false;
    }
    void closeDisplay() {
        if (display!=EGL_NO_DISPLAY) {
            eglMakeCurrent(display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
            if(context!=EGL_NO_CONTEXT) eglDestroyContext(display,context);
            if(surface!=EGL_NO_SURFACE) eglDestroySurface(display,surface);
            eglTerminate(display);
        }
        display=EGL_NO_DISPLAY; context=EGL_NO_CONTEXT; surface=EGL_NO_SURFACE;
    }
    void present() {
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glPixelStorei(GL_PACK_ALIGNMENT,4);
        glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        const GLenum error=glGetError();
        if(error!=GL_NO_ERROR) {
            fprintf(stderr,"PowerVR: frame readback GL_error=0x%x\n",error);
            return;
        }
        if(width==640 && height==480) {
            framebuffer.presentRGBA(pixels.data());
        } else {
            for(unsigned i=0;i<rgb565.size();++i) rgb565[i]=((pixels[i*4]>>3)<<11)|
                ((pixels[i*4+1]>>2)<<5)|(pixels[i*4+2]>>3);
            framebuffer.present(rgb565.data(),width,height,width*2);
        }
        if (++totalFrames == 180) {
            if (const char* path=std::getenv("JAZZ2_PVR_CAPTURE")) {
                if (FILE* f=fopen(path,"wb")) {
                    fwrite(pixels.data(),1,pixels.size(),f); fclose(f);
                    std::string meta=std::string(path)+".size";
                    if(FILE* m=fopen(meta.c_str(),"w")) { fprintf(m,"%d %d\n",width,height); fclose(m); }
                    fprintf(stderr,"PowerVR: captured GPU frame to %s\n",path);
                }
            }
        }
        timespec t{}; clock_gettime(CLOCK_MONOTONIC,&t);
        const double now=t.tv_sec+t.tv_nsec*1e-9;
        if(!started) started=now;
        ++frames;
        if(now-started>=5) {
            rusage u{}; getrusage(RUSAGE_SELF,&u);
            fprintf(stderr,"PowerVR: present_fps=%.2f maxrss_kib=%ld\n",frames/(now-started),u.ru_maxrss);
            frames=0; started=now;
        }
    }
};
}
