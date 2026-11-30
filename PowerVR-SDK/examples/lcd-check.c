#include "rg_sdk_abi.h"
#include "rg_lcd.h"
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <signal.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
static volatile sig_atomic_t stop;static void sig(int x){(void)x;stop=1;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(int argc,char**argv){setvbuf(stdout,0,_IOLBF,0);signal(SIGINT,sig);signal(SIGTERM,sig);int buffers=argc>1?atoi(argv[1]):3,vsync=argc>2?atoi(argv[2]):1,seconds=argc>3?atoi(argv[3]):3;rg_lcd_options options={buffers,16,0,vsync};rg_lcd*lcd=rg_lcd_open(&options);if(!lcd){fprintf(stderr,"LCD_OPEN %s\n",rg_lcd_error());return 1;}EGLContext c=rg_lcd_create_context(lcd,EGL_NO_CONTEXT);if(!c||rg_lcd_make_current(lcd,c)){fprintf(stderr,"LCD_CONTEXT %s\n",rg_lcd_error());rg_lcd_close(lcd);return 2;}glViewport(0,0,640,480);double start=now();unsigned n=0;int result=0;
 rg_lcd_info info;if(!rg_lcd_get_info(lcd,&info))printf("LCD_INFO %dx%d bpp=%d virtual_height=%d depth=%d stencil=%d\n",info.width,info.height,info.bits_per_pixel,info.virtual_height,info.depth_bits,info.stencil_bits);
 while(!stop&&now()-start<seconds){glClearColor(0,.3,.7,1);glClear(GL_COLOR_BUFFER_BIT);if(rg_lcd_swap(lcd)){fprintf(stderr,"LCD_SWAP %s\n",rg_lcd_error());result=3;break;}n++;}
 printf("LCD_CHECK buffers=%d vsync=%d fps=%.3f gl_error=0x%x signal=%d\n",buffers,vsync,n/(now()-start),glGetError(),(int)stop);rg_lcd_destroy_context(lcd,c);rg_lcd_close(lcd);return result;}
