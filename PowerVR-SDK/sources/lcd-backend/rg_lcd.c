#include "rg_lcd.h"
#include <linux/fb.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
struct sync_info {unsigned char enabled,disp_id;unsigned short reserved;};
#define OWL_WAIT _IOW('O',57,long long)
#define OWL_ENABLE _IOW('O',67,struct sync_info)
struct rg_lcd {EGLDisplay display;EGLConfig config;EGLSurface surface;struct fb_var_screeninfo saved;int fd,saved_valid,vsync;};
static char error_text[256];
static int error(const char *format,...){va_list a;va_start(a,format);vsnprintf(error_text,sizeof(error_text),format,a);va_end(a);return -1;}
const char *rg_lcd_error(void){return error_text;}
EGLDisplay rg_lcd_display(rg_lcd*p){return p->display;}
int rg_lcd_get_info(rg_lcd*p,rg_lcd_info*i){struct fb_var_screeninfo v;if(!p||!i)return error("invalid info arguments");if(ioctl(p->fd,FBIOGET_VSCREENINFO,&v))return error("read current fb mode: %s",strerror(errno));i->width=v.xres;i->height=v.yres;i->bits_per_pixel=v.bits_per_pixel;i->virtual_height=v.yres_virtual;i->vsync=p->vsync;eglGetConfigAttrib(p->display,p->config,EGL_DEPTH_SIZE,&i->depth_bits);eglGetConfigAttrib(p->display,p->config,EGL_STENCIL_SIZE,&i->stencil_bits);return 0;}
rg_lcd *rg_lcd_open(const rg_lcd_options *opt){
 rg_lcd_options o=opt?*opt:(rg_lcd_options){3,0,0,1};
 if(o.buffers<2||o.buffers>3){error("buffers must be 2 or 3");return NULL;}
 rg_lcd *p=calloc(1,sizeof(*p));if(!p){error("out of memory");return NULL;}p->fd=-1;
 p->fd=open("/dev/fb0",O_RDWR);if(p->fd<0){error("open fb0: %s",strerror(errno));goto fail;}
 if(ioctl(p->fd,FBIOGET_VSCREENINFO,&p->saved)){error("FBIOGET: %s",strerror(errno));goto fail;}p->saved_valid=1;
 struct fb_var_screeninfo v=p->saved;
 v.xres=v.xres_virtual=640;v.yres=480;v.yres_virtual=480*o.buffers;v.xoffset=v.yoffset=0;v.bits_per_pixel=16;
 v.red=(struct fb_bitfield){11,5,0};v.green=(struct fb_bitfield){5,6,0};v.blue=(struct fb_bitfield){0,5,0};v.transp=(struct fb_bitfield){0,0,0};v.activate=FB_ACTIVATE_NOW;
 if(ioctl(p->fd,FBIOPUT_VSCREENINFO,&v)){error("set RGB565: %s",strerror(errno));goto fail;}
 close(p->fd);p->fd=-1; /* Match the descriptor lifecycle of the RG35XX SDL patch. */
 p->display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
 if(!eglInitialize(p->display,0,0)||!eglBindAPI(EGL_OPENGL_ES_API)){error("EGL initialize: 0x%x",eglGetError());goto fail;}
 EGLint attr[]={EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_RED_SIZE,5,EGL_GREEN_SIZE,6,EGL_BLUE_SIZE,5,EGL_ALPHA_SIZE,0,EGL_DEPTH_SIZE,o.depth_bits,EGL_STENCIL_SIZE,o.stencil_bits,EGL_NONE};
 EGLint n=0;if(!eglChooseConfig(p->display,attr,&p->config,1,&n)||!n){error("EGL config: 0x%x",eglGetError());goto fail;}
 p->surface=eglCreateWindowSurface(p->display,p->config,(EGLNativeWindowType)0,0);
 if(!p->surface){error("EGL window: 0x%x",eglGetError());goto fail;}
 p->fd=open("/dev/fb0",O_RDWR);if(p->fd<0){error("reopen fb0: %s",strerror(errno));goto fail;}
 if(rg_lcd_set_vsync(p,o.vsync))goto fail;
 return p;
fail:{char saved_error[sizeof(error_text)];memcpy(saved_error,error_text,sizeof(error_text));rg_lcd_close(p);memcpy(error_text,saved_error,sizeof(error_text));return NULL;}
}
EGLContext rg_lcd_create_context(rg_lcd*p,EGLContext share){EGLint a[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};EGLContext c=eglCreateContext(p->display,p->config,share,a);if(!c)error("create ES2 context: 0x%x",eglGetError());return c;}
int rg_lcd_make_current(rg_lcd*p,EGLContext c){if(!eglMakeCurrent(p->display,c?p->surface:EGL_NO_SURFACE,c?p->surface:EGL_NO_SURFACE,c))return error("make current: 0x%x",eglGetError());if(c&&!eglSwapInterval(p->display,0))return error("disable EGL pacing: 0x%x",eglGetError());return 0;}
void rg_lcd_destroy_context(rg_lcd*p,EGLContext c){if(c&&!eglDestroyContext(p->display,c))error("destroy context: 0x%x",eglGetError());}
int rg_lcd_set_vsync(rg_lcd*p,int enabled){
 enabled=!!enabled;
 /* OWL is the only frame pacing source. EGL interval is explicitly zero. */
 if(eglGetCurrentDisplay()==p->display&&eglGetCurrentContext()!=EGL_NO_CONTEXT&&!eglSwapInterval(p->display,0))return error("EGL swap interval: 0x%x",eglGetError());
 struct sync_info s={enabled,0,0};if(ioctl(p->fd,OWL_ENABLE,&s))return error("OWL vsync enable: %s",strerror(errno));p->vsync=enabled;return 0;
}
int rg_lcd_swap(rg_lcd*p){if(p->vsync){long long t=0;if(ioctl(p->fd,OWL_WAIT,&t))return error("OWL vsync wait: %s",strerror(errno));}if(!eglSwapBuffers(p->display,p->surface))return error("EGL swap: 0x%x",eglGetError());return 0;}
void rg_lcd_close(rg_lcd*p){if(!p)return;
 if(p->fd>=0){struct sync_info s={0,0,0};ioctl(p->fd,OWL_ENABLE,&s);close(p->fd);p->fd=-1;}
 if(p->display){eglMakeCurrent(p->display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);if(p->surface)eglDestroySurface(p->display,p->surface);eglTerminate(p->display);}
 if(p->saved_valid){int fd=open("/dev/fb0",O_RDWR);if(fd>=0){p->saved.activate=FB_ACTIVATE_NOW;if(ioctl(fd,FBIOPUT_VSCREENINFO,&p->saved))error("restore fb mode: %s",strerror(errno));if(ioctl(fd,FBIOPAN_DISPLAY,&p->saved))error("restore fb pan: %s",strerror(errno));close(fd);}}
 free(p);
}
