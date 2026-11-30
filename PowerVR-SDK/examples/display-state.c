#include "rg_sdk_abi.h"
#include <linux/fb.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
int main(int argc,char**argv){if(argc!=3)return 2;int fd=open("/dev/fb0",O_RDWR);if(fd<0)return 3;int save=!strcmp(argv[1],"save"),result=0;struct fb_var_screeninfo v;FILE*f=fopen(argv[2],save?"wb":"rb");if(!f){close(fd);return 4;}if(save){if(ioctl(fd,FBIOGET_VSCREENINFO,&v)||fwrite(&v,sizeof(v),1,f)!=1)result=5;}else{if(fread(&v,sizeof(v),1,f)!=1)result=6;else{v.activate=FB_ACTIVATE_NOW;if(ioctl(fd,FBIOPUT_VSCREENINFO,&v)||ioctl(fd,FBIOPAN_DISPLAY,&v))result=7;}}fclose(f);close(fd);return result;}
