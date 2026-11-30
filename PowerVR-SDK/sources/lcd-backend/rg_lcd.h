#ifndef RG_LCD_H
#define RG_LCD_H
#include <EGL/egl.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct rg_lcd rg_lcd;
typedef struct {int buffers,depth_bits,stencil_bits,vsync;} rg_lcd_options;
typedef struct {int width,height,bits_per_pixel,virtual_height,vsync,depth_bits,stencil_bits;} rg_lcd_info;
/* One exclusive 640x480 fullscreen display. No signal handlers are installed.
 * Call close during normal/error/signal cleanup; never from a signal handler. */
rg_lcd *rg_lcd_open(const rg_lcd_options *options);
const char *rg_lcd_error(void);
EGLContext rg_lcd_create_context(rg_lcd *,EGLContext share);
int rg_lcd_make_current(rg_lcd *,EGLContext);
void rg_lcd_destroy_context(rg_lcd *,EGLContext);
int rg_lcd_set_vsync(rg_lcd *,int enabled);
int rg_lcd_swap(rg_lcd *);
EGLDisplay rg_lcd_display(rg_lcd *);
int rg_lcd_get_info(rg_lcd *,rg_lcd_info *);
void rg_lcd_close(rg_lcd *);
#ifdef __cplusplus
}
#endif
#endif
