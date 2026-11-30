#include "rg_sdk_abi.h"
#include "rg_lcd.h"
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
int main(void){int fd=open("/dev/fb0",O_RDWR);struct fb_var_screeninfo original,v,after;if(fd<0||ioctl(fd,FBIOGET_VSCREENINFO,&original))return 1;v=original;v.bits_per_pixel=32;v.red=(struct fb_bitfield){0,8,0};v.green=(struct fb_bitfield){8,8,0};v.blue=(struct fb_bitfield){16,8,0};v.transp=(struct fb_bitfield){0,0,0};v.activate=FB_ACTIVATE_NOW;if(ioctl(fd,FBIOPUT_VSCREENINFO,&v))return 2;int result=0;
 for(int failure=0;failure<2;failure++){rg_lcd_options o={3,failure?9999:16,0,0};rg_lcd*l=rg_lcd_open(&o);if(failure&&l){puts("FAIL expected EGL config rejection");result=3;}if(!failure&&!l){printf("FAIL open %s\n",rg_lcd_error());result=4;}if(l)rg_lcd_close(l);if(ioctl(fd,FBIOGET_VSCREENINFO,&after)||after.bits_per_pixel!=32||after.yoffset!=v.yoffset){printf("FAIL restore case=%d bpp=%u yoffset=%u\n",failure,after.bits_per_pixel,after.yoffset);result=5;}else printf("RESTORE_CASE %s bpp=%u offset=%u,%u OK\n",failure?"EGL_failure":"normal",after.bits_per_pixel,after.xoffset,after.yoffset);}
 original.activate=FB_ACTIVATE_NOW;ioctl(fd,FBIOPUT_VSCREENINFO,&original);ioctl(fd,FBIOPAN_DISPLAY,&original);close(fd);return result;}
