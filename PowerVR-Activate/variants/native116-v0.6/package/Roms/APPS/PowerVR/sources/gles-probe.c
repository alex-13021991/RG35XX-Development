extern void *fopen(const char*,const char*);extern unsigned fwrite(const void*,unsigned,unsigned,void*);extern int fclose(void*);extern int clock_gettime(int,void*);
extern int printf(const char*,...); extern void *dlopen(const char*,int);extern void*dlsym(void*,const char*);extern char*dlerror(void);
typedef void* P; typedef unsigned U;typedef int I;
#define FN(ret,n,args) ret(*n)args=dlsym(e,#n)
int main(int argc,char**argv){
 P e=dlopen("libEGL.so",2);if(!e){printf("dlopen EGL: %s\n",dlerror());return 1;}
 FN(P,eglGetDisplay,(P));FN(U,eglInitialize,(P,I*,I*));FN(I,eglGetError,(void));FN(const char*,eglQueryString,(P,I));FN(U,eglBindAPI,(U));FN(U,eglChooseConfig,(P,const I*,P*,I,I*));FN(P,eglCreatePbufferSurface,(P,P,const I*));FN(P,eglCreateContext,(P,P,P,const I*));FN(U,eglMakeCurrent,(P,P,P,P));
 P d=eglGetDisplay(0);I a=0,b=0;U ok=eglInitialize(d,&a,&b);printf("eglInitialize=%u EGL=%d.%d error=0x%x\n",ok,a,b,eglGetError());if(!ok)return 2;
 printf("EGL vendor=%s\nEGL version=%s\nEGL extensions=%s\n",eglQueryString(d,0x3053),eglQueryString(d,0x3054),eglQueryString(d,0x3055));
 eglBindAPI(0x30a0);I attrs[]={0x3033,1,0x3040,4,0x3024,5,0x3023,6,0x3022,5,0x3038};P cfg=0;I n=0;ok=eglChooseConfig(d,attrs,&cfg,1,&n);printf("choose=%u configs=%d error=0x%x\n",ok,n,eglGetError());if(!ok||!n)return 3;
 I sa[]={0x3057,640,0x3056,480,0x3038},ca[]={0x3098,2,0x3038};P s=eglCreatePbufferSurface(d,cfg,sa);P c=eglCreateContext(d,cfg,0,ca);ok=eglMakeCurrent(d,s,s,c);printf("surface=%p context=%p current=%u error=0x%x\n",s,c,ok,eglGetError());if(!ok)return 4;
 P g=dlopen("libGLESv2.so",2);if(!g){printf("dlopen GLES: %s\n",dlerror());return 5;}
 const unsigned char*(*get)(U)=dlsym(g,"glGetString");void(*clearcolor)(float,float,float,float)=dlsym(g,"glClearColor");void(*clear)(U)=dlsym(g,"glClear");void(*finish)(void)=dlsym(g,"glFinish");void(*read)(I,I,I,I,U,U,P)=dlsym(g,"glReadPixels");U(*err)(void)=dlsym(g,"glGetError");
 printf("GL_VENDOR=%s\nGL_RENDERER=%s\nGL_VERSION=%s\n",get(0x1f00),get(0x1f01),get(0x1f02));

 U(*createShader)(U)=dlsym(g,"glCreateShader");void(*shaderSource)(U,I,const char*const*,const I*)=dlsym(g,"glShaderSource");void(*compileShader)(U)=dlsym(g,"glCompileShader");void(*getShaderiv)(U,U,I*)=dlsym(g,"glGetShaderiv");void(*shaderLog)(U,I,I*,char*)=dlsym(g,"glGetShaderInfoLog");
 U(*createProgram)(void)=dlsym(g,"glCreateProgram");void(*attachShader)(U,U)=dlsym(g,"glAttachShader");void(*linkProgram)(U)=dlsym(g,"glLinkProgram");void(*getProgramiv)(U,U,I*)=dlsym(g,"glGetProgramiv");void(*useProgram)(U)=dlsym(g,"glUseProgram");I(*attrib)(U,const char*)=dlsym(g,"glGetAttribLocation");void(*enable)(U)=dlsym(g,"glEnableVertexAttribArray");void(*pointer)(U,I,U,U,I,const void*)=dlsym(g,"glVertexAttribPointer");void(*draw)(U,I,I)=dlsym(g,"glDrawArrays");void(*viewport)(I,I,I,I)=dlsym(g,"glViewport");
 const char*vs="attribute vec2 position; attribute vec3 color; varying vec3 v; void main(){v=color;gl_Position=vec4(position,0.0,1.0);}";
 const char*fs="precision mediump float; varying vec3 v; void main(){gl_FragColor=vec4(v,1.0);}";
 U sv=createShader(0x8b31),sf=createShader(0x8b30);shaderSource(sv,1,&vs,0);shaderSource(sf,1,&fs,0);compileShader(sv);compileShader(sf);I st=0;getShaderiv(sv,0x8b81,&st);if(!st){char log[1024];shaderLog(sv,1024,0,log);printf("VS failed %s\n",log);return 7;}getShaderiv(sf,0x8b81,&st);if(!st)return 8;
 U pr=createProgram();attachShader(pr,sv);attachShader(pr,sf);linkProgram(pr);getProgramiv(pr,0x8b82,&st);if(!st)return 9;useProgram(pr);
 float vertices[]={-0.85f,-0.8f, 0.85f,-0.8f, 0,0.85f};float colors[]={1,0,0, 0,1,0, 0,0,1};I ap=attrib(pr,"position"),ac=attrib(pr,"color");enable(ap);enable(ac);pointer(ap,2,0x1406,0,0,vertices);pointer(ac,3,0x1406,0,0,colors);viewport(0,0,640,480);
 clearcolor(0.04f,0.06f,0.10f,1);struct {long sec,nsec;} t0,t1;clock_gettime(1,&t0);
 for(I k=0;k<300;k++){clear(0x4000);draw(4,0,3);finish();}
 clock_gettime(1,&t1);long us=(t1.sec-t0.sec)*1000000+(t1.nsec-t0.nsec)/1000;printf("640x480 shader triangle: 300 frames, %ld us total, %ld us/frame (offscreen, no vsync)\n",us,us/300);
 unsigned char px[4]={0};read(320,240,1,1,0x1908,0x1401,px);U er=err();printf("center pixel=%u,%u,%u,%u GL_error=0x%x\n",px[0],px[1],px[2],px[3],er);
 static unsigned char pixels[640*480*4],row[640*3];read(0,0,640,480,0x1908,0x1401,pixels);void*f=fopen("/mnt/mmc/CFW/PowerVR/runtime/gles-triangle.ppm","wb");if(f){const char hdr[]="P6\n640 480\n255\n";fwrite(hdr,1,sizeof(hdr)-1,f);for(I y=479;y>=0;y--){for(I x=0;x<640;x++)for(I c=0;c<3;c++)row[x*3+c]=pixels[(y*640+x)*4+c];fwrite(row,1,sizeof(row),f);}fclose(f);}
 return er||px[0]<20||px[1]<20||px[2]<20?10:0;
}
extern int __libc_start_main(int(*)(int,char**),int,char**,void*,void*,void*,void*);
void start_c(unsigned*s){__libc_start_main(main,s[0],(char**)(s+1),0,0,0,s);}
__asm__(".global _start\n_start:\nmov r0,sp\nbl start_c\nmov r7,#1\nsvc 0\n");
