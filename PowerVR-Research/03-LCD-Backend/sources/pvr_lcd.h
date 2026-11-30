#ifndef PVR_LCD_H
#define PVR_LCD_H
#include <EGL/egl.h>
/* A process owns one fullscreen surface. The caller owns GL resources/input/audio.
 * No readback or CPU framebuffer mapping occurs in the window path. */
typedef struct {
 EGLDisplay display; EGLContext context; EGLSurface surface;
 int width,height,window,interval,vsync_fd;
 unsigned long vsync_events;
 double wait_seconds,swap_seconds;
 void *native_state;
} pvr_lcd;
enum { PVR_LCD_UNSYNCED=0, PVR_LCD_EGL_INTERVAL=1, PVR_LCD_OWL_VSYNC=2 };
int pvr_lcd_open(pvr_lcd *p,int window,int interval);
int pvr_lcd_present(pvr_lcd *p);
void pvr_lcd_close(pvr_lcd *p);
#endif
