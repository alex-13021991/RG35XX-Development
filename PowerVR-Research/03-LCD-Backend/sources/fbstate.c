#include <linux/fb.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
int main(int argc,char**argv){
 if(argc!=3)return 2;int fd=open("/dev/fb0",O_RDWR);if(fd<0)return 3;
 struct fb_var_screeninfo v;struct fb_fix_screeninfo f;
 int save=!strcmp(argv[1],"save");FILE*out=fopen(argv[2],save?"wb":"rb");if(!out)return 4;
 if(save){if(ioctl(fd,FBIOGET_VSCREENINFO,&v))return 5;fwrite(&v,sizeof(v),1,out);}
 else {if(fread(&v,sizeof(v),1,out)!=1)return 5;v.activate=FB_ACTIVATE_NOW;if(ioctl(fd,FBIOPUT_VSCREENINFO,&v)){perror("restore FBIOPUT");return 6;}ioctl(fd,FBIOPAN_DISPLAY,&v);}
 if(ioctl(fd,FBIOGET_FSCREENINFO,&f))return 7;
 void*m=mmap(0,f.smem_len,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);if(m==MAP_FAILED)return 8;
 size_t n=save?fwrite(m,1,f.smem_len,out):fread(m,1,f.smem_len,out);
 printf("FBSTATE %s bytes=%zu %ux%u/%ux%u bpp=%u offset=%u,%u\n",argv[1],n,v.xres,v.yres,v.xres_virtual,v.yres_virtual,v.bits_per_pixel,v.xoffset,v.yoffset);
 munmap(m,f.smem_len);fclose(out);close(fd);return n==f.smem_len?0:9;
}
