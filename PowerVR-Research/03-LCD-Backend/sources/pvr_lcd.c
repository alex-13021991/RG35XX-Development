#include "pvr_lcd.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <time.h>
#include <stdlib.h>
#include <linux/fb.h>
struct native_state {int fd;struct fb_var_screeninfo saved;};
static double clock_seconds(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
struct owlfb_sync_info {unsigned char enabled,disp_id;unsigned short reserved;};
#define OWL_WAIT _IOW('O',57,long long)
#define OWL_ENABLE _IOW('O',67,struct owlfb_sync_info)
int pvr_lcd_open(pvr_lcd *p,int window,int interval) {
 memset(p,0,sizeof(*p)); p->window=window; p->interval=interval;p->vsync_fd=-1;
 if(window){
  struct native_state *state=calloc(1,sizeof(*state));
  if(!state)return -1;
  state->fd=open("/dev/fb0",O_RDWR);
  if(state->fd<0||ioctl(state->fd,FBIOGET_VSCREENINFO,&state->saved)){
   if(state->fd>=0)close(state->fd);
   free(state);return -1;
  }
  p->native_state=state;
 }
 p->display=eglGetDisplay(EGL_DEFAULT_DISPLAY);
 EGLint major,minor,n;
 if(!eglInitialize(p->display,&major,&minor)) goto fail;
 if(!eglBindAPI(EGL_OPENGL_ES_API)) goto fail;
 EGLint a[]={EGL_SURFACE_TYPE,window?EGL_WINDOW_BIT:EGL_PBUFFER_BIT,
 EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_RED_SIZE,5,EGL_GREEN_SIZE,6,EGL_BLUE_SIZE,5,EGL_NONE};
 EGLConfig config;
 if(!eglChooseConfig(p->display,a,&config,1,&n)||!n) goto fail;
 EGLint id,r,g,b,alpha;
 eglGetConfigAttrib(p->display,config,EGL_CONFIG_ID,&id);
 eglGetConfigAttrib(p->display,config,EGL_RED_SIZE,&r);
 eglGetConfigAttrib(p->display,config,EGL_GREEN_SIZE,&g);
 eglGetConfigAttrib(p->display,config,EGL_BLUE_SIZE,&b);
 eglGetConfigAttrib(p->display,config,EGL_ALPHA_SIZE,&alpha);
 fprintf(stderr,"EGL_CONFIG id=%d rgba=%d/%d/%d/%d\n",id,r,g,b,alpha);
 EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};
 p->context=eglCreateContext(p->display,config,EGL_NO_CONTEXT,ca);
 if(p->context==EGL_NO_CONTEXT) goto fail;
 EGLint pa[]={EGL_WIDTH,640,EGL_HEIGHT,480,EGL_NONE};
 p->surface=window?eglCreateWindowSurface(p->display,config,(EGLNativeWindowType)0,NULL):eglCreatePbufferSurface(p->display,config,pa);
 if(p->surface==EGL_NO_SURFACE) goto fail;
 if(!eglMakeCurrent(p->display,p->surface,p->surface,p->context)) goto fail;
 eglQuerySurface(p->display,p->surface,EGL_WIDTH,&p->width);
 eglQuerySurface(p->display,p->surface,EGL_HEIGHT,&p->height);
 if(!eglSwapInterval(p->display,interval?1:0)) goto fail;
 if(window&&interval==2){
  p->vsync_fd=open("/dev/fb0",O_RDWR);
  struct owlfb_sync_info sync={1,0,0};
  if(p->vsync_fd<0||ioctl(p->vsync_fd,OWL_ENABLE,&sync)){perror("OWL_ENABLE");goto fail;}
 }
 fprintf(stderr,"EGL %d.%d surface=%s %dx%d interval=%d\n",major,minor,window?"window":"pbuffer",p->width,p->height,interval);
 return 0;
fail: fprintf(stderr,"EGL_OPEN_FAILED error=0x%x\n",eglGetError()); pvr_lcd_close(p);return -1;
}
int pvr_lcd_present(pvr_lcd *p) {
 double t=clock_seconds();
 if(p->vsync_fd>=0){long long arg=0;if(ioctl(p->vsync_fd,OWL_WAIT,&arg)){perror("OWL_WAIT");return -1;}p->vsync_events++;}
 p->wait_seconds+=clock_seconds()-t;t=clock_seconds();
 int result=eglSwapBuffers(p->display,p->surface)?0:-1;
 p->swap_seconds+=clock_seconds()-t;return result;
}
void pvr_lcd_close(pvr_lcd *p) {
 if(p->vsync_fd>=0){struct owlfb_sync_info sync={0,0,0};ioctl(p->vsync_fd,OWL_ENABLE,&sync);close(p->vsync_fd);}
 if(p->display) {
 eglMakeCurrent(p->display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
 if(p->surface) eglDestroySurface(p->display,p->surface);
 if(p->context) eglDestroyContext(p->display,p->context);
 eglTerminate(p->display);
 }
 if(p->native_state){
  struct native_state *state=p->native_state;
  struct fb_var_screeninfo current;
  if(!ioctl(state->fd,FBIOGET_VSCREENINFO,&current)&&memcmp(&current,&state->saved,sizeof(current))){
   state->saved.activate=FB_ACTIVATE_NOW;
   if(ioctl(state->fd,FBIOPUT_VSCREENINFO,&state->saved))perror("restore FB mode");
   if(ioctl(state->fd,FBIOPAN_DISPLAY,&state->saved))perror("restore FB pan");
  }
  close(state->fd);free(state);
 }
 memset(p,0,sizeof(*p));p->vsync_fd=-1;
}
