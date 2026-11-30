/* RG35XX SDL2 video driver, using the standalone rg_lcd C backend.
 * Original implementation; SDL integration follows SDL2's driver interfaces. */
#include "../../SDL_internal.h"
#include "SDL_loadso.h"
#include "../SDL_sysvideo.h"
#include "../../events/SDL_keyboard_c.h"
#include "../../events/SDL_mouse_c.h"
#include "../../events/SDL_events_c.h"
#include "../../core/linux/SDL_evdev.h"
#include "rg_lcd.h"
#include "rg_device.h"
#include <EGL/egl.h>
#include <linux/input.h>
#include <unistd.h>
#include <fcntl.h>
typedef struct {rg_lcd*lcd;void*gl;int interval,evdev,pad;void*(*compat_proc)(const char*);EGLContext compat_context;void(*compat_close)(void);} RGData;
static void mainfbsize(int*w,int*h){*w=640;*h=480;}
static int enabled(const char*name){const char*v=SDL_getenv(name);return v&&SDL_atoi(v)!=0;}
static void*native_gles;
static void *native_proc(const char*n){void*p=(void*)eglGetProcAddress(n);if(!p){if(!native_gles)native_gles=SDL_LoadObject("libGLESv2.so");if(native_gles)p=SDL_LoadFunction(native_gles,n);}return p;}
static int fail(void){return SDL_SetError("RG35XX: %s",rg_lcd_error());}
static int video_init(_THIS){
 SDL_DisplayMode mode;SDL_zero(mode);mode.format=SDL_PIXELFORMAT_RGB565;mode.w=640;mode.h=480;mode.refresh_rate=60;
 if(SDL_AddBasicVideoDisplay(&mode)<0)return -1;
 SDL_AddDisplayMode(&_this->displays[0],&mode);
 RGData*d=_this->driverdata;d->evdev=SDL_EVDEV_Init()==0;
 d->pad=open("/dev/input/event1",O_RDONLY|O_NONBLOCK|O_CLOEXEC);
 return 0;
}
static int mode_set(_THIS,SDL_VideoDisplay*display,SDL_DisplayMode*mode){(void)_this;(void)display;return mode->w==640&&mode->h==480?0:SDL_SetError("RG35XX supports fullscreen 640x480 only");}
static int load_gl(_THIS,const char*path){RGData*d=_this->driverdata;if(d->gl)return 0;if(!path)path=SDL_getenv("SDL_VIDEO_GL_DRIVER");if(!path)path=(_this->gl_config.profile_mask&SDL_GL_CONTEXT_PROFILE_ES)?"libGLESv2.so":"libGL.so.1";d->gl=SDL_LoadObject(path);return d->gl?0:-1;}
static void unload_gl(_THIS){RGData*d=_this->driverdata;if(d->gl){SDL_UnloadObject(d->gl);d->gl=NULL;}}
static void *get_proc(_THIS,const char*name){RGData*d=_this->driverdata;if(d->compat_proc)return d->compat_proc(name);void*p=d->gl?SDL_LoadFunction(d->gl,name):NULL;if(!p)p=(void*)eglGetProcAddress(name);return p;}
static int window_create(_THIS,SDL_Window*w){RGData*d=_this->driverdata;if(d->lcd)return SDL_SetError("RG35XX permits one fullscreen window");
 rg_lcd_options o={3,_this->gl_config.depth_size,_this->gl_config.stencil_size,1};
 d->lcd=rg_lcd_open(&o);if(!d->lcd)return fail();d->interval=1;w->w=640;w->h=480;w->flags|=SDL_WINDOW_FULLSCREEN;w->driverdata=d->lcd;
 SDL_SetKeyboardFocus(w);SDL_SetMouseFocus(w);return 0;}
static void window_destroy(_THIS,SDL_Window*w){RGData*d=_this->driverdata;(void)w;if(d->lcd){rg_lcd_close(d->lcd);d->lcd=NULL;}}
static SDL_GLContext context_create(_THIS,SDL_Window*w){RGData*d=_this->driverdata;(void)w;if(d->compat_context){SDL_SetError("gl4es supports one live context in the RG35XX adapter");return NULL;}EGLContext share=_this->gl_config.share_with_current_context?eglGetCurrentContext():EGL_NO_CONTEXT;EGLContext c=rg_lcd_create_context(d->lcd,share);if(!c){fail();return NULL;}if(rg_lcd_make_current(d->lcd,c)){rg_lcd_destroy_context(d->lcd,c);fail();return NULL;}
 if(d->gl){void(*init)(void)=SDL_LoadFunction(d->gl,"initialize_gl4es");if(init){void(*setproc)(void*(*)(const char*))=SDL_LoadFunction(d->gl,"set_getprocaddress");void(*setsize)(void(*)(int*,int*))=SDL_LoadFunction(d->gl,"set_getmainfbsize");d->compat_proc=SDL_LoadFunction(d->gl,"gl4es_GetProcAddress");d->compat_close=SDL_LoadFunction(d->gl,"close_gl4es");d->compat_context=c;if(setproc)setproc(native_proc);if(setsize)setsize(mainfbsize);init();}SDL_ClearError();}
 return c;}
static int make_current(_THIS,SDL_Window*w,SDL_GLContext c){RGData*d=_this->driverdata;(void)w;if(!d->lcd)return c?SDL_SetError("No RG35XX window"):0;return rg_lcd_make_current(d->lcd,c)?fail():0;}
static void context_delete(_THIS,SDL_GLContext c){RGData*d=_this->driverdata;if(d->lcd){if(d->compat_context==c){rg_lcd_make_current(d->lcd,c);if(d->compat_close)d->compat_close();d->compat_context=EGL_NO_CONTEXT;d->compat_proc=NULL;d->compat_close=NULL;rg_lcd_make_current(d->lcd,EGL_NO_CONTEXT);}rg_lcd_destroy_context(d->lcd,c);}}
static int set_interval(_THIS,int interval){RGData*d=_this->driverdata;if(interval<0||interval>1)return SDL_SetError("RG35XX supports swap interval 0 or 1");if(!d->lcd)return SDL_SetError("No RG35XX window");if(rg_lcd_set_vsync(d->lcd,interval))return fail();d->interval=interval;return 0;}
static int get_interval(_THIS){return ((RGData*)_this->driverdata)->interval;}
static int swap(_THIS,SDL_Window*w){RGData*d=_this->driverdata;(void)w;if(d->compat_proc){void(*flush)(void)=d->compat_proc("glFlush");if(flush)flush();}return rg_lcd_swap(d->lcd)?fail():0;}
static void drawable(_THIS,SDL_Window*w,int*x,int*y){(void)_this;(void)w;*x=640;*y=480;}
static void pump(_THIS){RGData*d=_this->driverdata;struct input_event e;if(d->evdev)SDL_EVDEV_Poll();
 while(d->pad>=0&&read(d->pad,&e,sizeof(e))==sizeof(e)){
  if(e.type!=EV_KEY||e.value==2)continue;
  if(e.code==0x13c){SDL_SendKeyboardKey(e.value?SDL_PRESSED:SDL_RELEASED,SDL_SCANCODE_ESCAPE);if(e.value&&enabled("SDL_RG35XX_MENU_QUIT"))SDL_SendQuit();}
  if(e.code==0x13d||e.code==0x13e){SDL_SendKeyboardKey(e.value?SDL_PRESSED:SDL_RELEASED,e.code==0x13d?SDL_SCANCODE_VOLUMEUP:SDL_SCANCODE_VOLUMEDOWN);
   if(e.value&&enabled("SDL_RG35XX_VOLUME_KEYS")){int v=rg_volume_get();if(v>=0)rg_volume_set(SDL_clamp(v+(e.code==0x13d?1:-1),0,40));}}
 }}
static void video_quit(_THIS){RGData*d=_this->driverdata;rg_motor_set(0);if(d->pad>=0){close(d->pad);d->pad=-1;}if(d->lcd){rg_lcd_close(d->lcd);d->lcd=NULL;}if(d->evdev){SDL_EVDEV_Quit();d->evdev=0;}}
static void destroy(SDL_VideoDevice*v){SDL_free(v->driverdata);SDL_free(v);}
static void profile(_THIS,int*mask,int*major,int*minor){(void)_this;*mask=SDL_GL_CONTEXT_PROFILE_COMPATIBILITY;*major=2;*minor=1;}
static SDL_VideoDevice *create(void){SDL_VideoDevice*v=SDL_calloc(1,sizeof(*v));if(!v)return NULL;v->driverdata=SDL_calloc(1,sizeof(RGData));if(!v->driverdata){SDL_free(v);return NULL;}
 v->VideoInit=video_init;v->VideoQuit=video_quit;v->SetDisplayMode=mode_set;v->PumpEvents=pump;v->CreateSDLWindow=window_create;v->DestroyWindow=window_destroy;
 v->GL_LoadLibrary=load_gl;v->GL_UnloadLibrary=unload_gl;v->GL_GetProcAddress=get_proc;v->GL_CreateContext=context_create;v->GL_MakeCurrent=make_current;v->GL_DeleteContext=context_delete;v->GL_SetSwapInterval=set_interval;v->GL_GetSwapInterval=get_interval;v->GL_SwapWindow=swap;v->GL_GetDrawableSize=drawable;v->GL_DefaultProfileConfig=profile;v->free=destroy;return v;}
VideoBootStrap RG35XX_bootstrap={"rg35xx","RG35XX PowerVR LCD",create};
