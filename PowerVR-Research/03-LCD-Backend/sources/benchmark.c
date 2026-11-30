#define _GNU_SOURCE
#include "pvr_lcd.h"
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <linux/fb.h>
static volatile sig_atomic_t stop;
static void sig(int n){(void)n;stop=1;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static unsigned long long ticks[4][2];
static void cpu(int end){
 FILE*f=fopen("/proc/stat","r");char line[512];if(!f)return;
 while(fgets(line,sizeof(line),f)){
 int id;unsigned long long u,n,s,idle,io,irq,soft,steal;
 if(sscanf(line,"cpu%d %llu %llu %llu %llu %llu %llu %llu %llu",&id,&u,&n,&s,&idle,&io,&irq,&soft,&steal)==9&&id<4){
 unsigned long long total=u+n+s+idle+io+irq+soft+steal,rest=idle+io;
 if(end)printf("CPU core=%d busy_pct=%.2f\n",id,(total==ticks[id][0])?0:100.*((total-ticks[id][0])-(rest-ticks[id][1]))/(total-ticks[id][0]));
 else {ticks[id][0]=total;ticks[id][1]=rest;}
 }}fclose(f);
}
static GLuint shader(GLenum type,const char*s){GLuint a=glCreateShader(type);glShaderSource(a,1,&s,0);glCompileShader(a);GLint ok;glGetShaderiv(a,GL_COMPILE_STATUS,&ok);if(!ok){char b[4096];glGetShaderInfoLog(a,sizeof(b),0,b);fprintf(stderr,"shader: %s\n",b);exit(3);}return a;}
static GLuint scene(int count){
 const char*vs="attribute vec2 pos;attribute vec2 uv;varying vec2 t;void main(){t=uv;gl_Position=vec4(pos,0.,1.);}";
 const char*fs="precision mediump float;varying vec2 t;uniform sampler2D tex;void main(){gl_FragColor=texture2D(tex,t);}";
 GLuint p=glCreateProgram(),v=shader(GL_VERTEX_SHADER,vs),f=shader(GL_FRAGMENT_SHADER,fs);
 glAttachShader(p,v);glAttachShader(p,f);glBindAttribLocation(p,0,"pos");glBindAttribLocation(p,1,"uv");glLinkProgram(p);GLint ok;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok)exit(3);glUseProgram(p);glDeleteShader(v);glDeleteShader(f);
 unsigned char tex[32*32*4];for(int y=0;y<32;y++)for(int x=0;x<32;x++){int i=(y*32+x)*4;tex[i]=x*8;tex[i+1]=y*8;tex[i+2]=255;tex[i+3]=128;}
 GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,32,32,0,GL_RGBA,GL_UNSIGNED_BYTE,tex);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 float *data=malloc(count*6*4*sizeof(float));
 const int order[6]={0,1,2,2,1,3};
 for(int i=0;i<count;i++){float x=((i*37)%608)/320.f-1.f,y=((i*53)%448)/240.f-1.f;
 for(int j=0;j<6;j++){int k=order[j],at=(i*6+j)*4;data[at]=x+(k&1)*.1f;data[at+1]=y+(k>>1)*(32.f/240);data[at+2]=k&1;data[at+3]=k>>1;}}
 GLuint b;glGenBuffers(1,&b);glBindBuffer(GL_ARRAY_BUFFER,b);glBufferData(GL_ARRAY_BUFFER,count*6*4*sizeof(float),data,GL_STATIC_DRAW);free(data);
 glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);glVertexAttribPointer(0,2,GL_FLOAT,0,16,0);glVertexAttribPointer(1,2,GL_FLOAT,0,16,(void*)8);
 glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);return p;
}
int main(int argc,char**argv){
 setvbuf(stdout,NULL,_IOLBF,0);signal(SIGINT,sig);signal(SIGTERM,sig);
 const char*mode=argc>1?argv[1]:"window";int interval=argc>2?atoi(argv[2]):0;int count=argc>3?atoi(argv[3]):100;double seconds=argc>4?atof(argv[4]):5;
 if(count<0||count>10000||seconds<=0||seconds>120)return 2;
 int sw=!strcmp(mode,"cpu"),readback=!strcmp(mode,"readback"),copy=sw||readback,window=!strcmp(mode,"window");
 if(!sw&&!readback&&!window&&strcmp(mode,"offscreen"))return 2;
 int fd=-1;struct fb_var_screeninfo vi;struct fb_fix_screeninfo fi;unsigned char*fb=MAP_FAILED;uint32_t*buf=calloc(640*480,4);
 if(copy){fd=open("/dev/fb0",O_RDWR);if(fd<0||ioctl(fd,FBIOGET_VSCREENINFO,&vi)||ioctl(fd,FBIOGET_FSCREENINFO,&fi))return 4;
 printf("FB %ux%u virtual=%ux%u bpp=%u stride=%u offset=%u,%u rgb=%u,%u,%u\n",vi.xres,vi.yres,vi.xres_virtual,vi.yres_virtual,vi.bits_per_pixel,fi.line_length,vi.xoffset,vi.yoffset,vi.red.offset,vi.green.offset,vi.blue.offset);
 if(vi.xres!=640||vi.yres!=480||(vi.bits_per_pixel!=16&&vi.bits_per_pixel!=32))return 4;
 fb=mmap(0,fi.smem_len,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);if(fb==MAP_FAILED)return 4;
 }
 pvr_lcd p={0};if(!sw){if(pvr_lcd_open(&p,window,interval))return 5;if(p.width!=640||p.height!=480)return 5;printf("GL %s\n",glGetString(GL_RENDERER));glViewport(0,0,640,480);scene(count);glFinish();}
 cpu(0);double start=now(),render=0,finish=0,read=0,present=0,t;unsigned long frames=0;
 while(!stop&&now()-start<seconds){
 t=now();
 if(sw){for(int y=0;y<480;y++)for(int x=0;x<640;x++)buf[y*640+x]=0xff201008;
 for(int i=0;i<count;i++){int bx=(i*37)%608,by=(i*53)%448;for(int y=0;y<32;y++)for(int x=0;x<32;x++){uint32_t *d=buf+(by+y)*640+bx+x,q=*d;unsigned r=((q&255)+x*8)/2,g=(((q>>8)&255)+y*8)/2,b=(((q>>16)&255)+255)/2;*d=r|(g<<8)|(b<<16)|0xff000000;}}}
 else {
 glClearColor(.03f,.03f,.03f,1);glClear(GL_COLOR_BUFFER_BIT);
 if(count)glDrawArrays(GL_TRIANGLES,0,count*6);
 else {
 glEnable(GL_SCISSOR_TEST);
 const float colors[4][3]={{1,0,0},{0,1,0},{0,0,1},{1,1,0}};
 for(int k=0;k<4;k++){glScissor((k&1)*320,(k>>1)*240,320,240);glClearColor(colors[k][0],colors[k][1],colors[k][2],1);glClear(GL_COLOR_BUFFER_BIT);}
 glScissor((frames*3)%620,0,20,480);glClearColor(1,1,1,1);glClear(GL_COLOR_BUFFER_BIT);glDisable(GL_SCISSOR_TEST);
 }}
 render+=now()-t;t=now();
 if(!sw&&!window&&!readback)glFinish();
 finish+=now()-t;t=now();
 if(readback)glReadPixels(0,0,640,480,GL_RGBA,GL_UNSIGNED_BYTE,buf);
 read+=now()-t;t=now();
 if(copy){for(int y=0;y<480;y++){int sy=readback?479-y:y;unsigned char*d=fb+(y+vi.yoffset)*fi.line_length+vi.xoffset*(vi.bits_per_pixel/8);
 for(int x=0;x<640;x++){uint32_t c=buf[sy*640+x];unsigned r=c&255,g=(c>>8)&255,b=(c>>16)&255;
 uint32_t q=((r>>(8-vi.red.length))<<vi.red.offset)|((g>>(8-vi.green.length))<<vi.green.offset)|((b>>(8-vi.blue.length))<<vi.blue.offset);
 if(vi.bits_per_pixel==16)((uint16_t*)d)[x]=q;else ((uint32_t*)d)[x]=q;}}}
 if(window&&pvr_lcd_present(&p)){fprintf(stderr,"SWAP_FAILED 0x%x\n",eglGetError());break;}
 present+=now()-t;frames++;
 }
 if(!sw)glFinish();
 double elapsed=now()-start;cpu(1);struct rusage ru;getrusage(RUSAGE_SELF,&ru);
 printf("RESULT mode=%s interval=%d sprites=%d frames=%lu seconds=%.6f render_fps=%.3f submit_fps=%.3f draw_ms=%.4f finish_ms=%.4f read_ms=%.4f present_ms=%.4f maxrss_kib=%ld scanout_fps=UNMEASURED\n",mode,interval,count,frames,elapsed,frames/elapsed,window||copy?frames/elapsed:0,render*1000/frames,finish*1000/frames,read*1000/frames,present*1000/frames,ru.ru_maxrss);
 if(window)printf("DISPLAY vsync_waits=%lu wait_events_hz=%.3f wait_ms=%.4f swap_ms=%.4f actual_unique_lcd_frames=UNMEASURED\n",p.vsync_events,p.vsync_events/elapsed,p.wait_seconds*1000/frames,p.swap_seconds*1000/frames);
 if(!sw){printf("GL_ERROR 0x%x\n",glGetError());FILE*m=fopen("/proc/self/maps","r");char line[512];if(m){while(fgets(line,sizeof(line),m))if(strstr(line,"WSEGL")&&strstr(line,"r-xp"))printf("WSEGL_MAP %s",line);fclose(m);}pvr_lcd_close(&p);}if(fb!=MAP_FAILED)munmap(fb,fi.smem_len);if(fd>=0)close(fd);free(buf);return frames?0:6;
}
