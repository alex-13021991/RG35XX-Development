#define GL_GLEXT_PROTOTYPES
#include <SDL.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <dlfcn.h>
#include <string.h>
static volatile sig_atomic_t stop;
static void quit_signal(int n){(void)n;stop=1;}
#define REQUIRE(c) do{if(!(c)){fprintf(stderr,"FAIL %s SDL=%s GL=0x%x\n",#c,SDL_GetError(),glGetError());goto cleanup;}}while(0)
static int check(const char*stage){GLenum e=glGetError();if(e||strcmp(stage,"frame"))printf("FEATURE %s error=0x%x\n",stage,e);return e==GL_NO_ERROR;}
static void cube(void){
 const GLfloat p[8][3]={{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
 const int faces[6][4]={{4,5,6,7},{1,0,3,2},{0,4,7,3},{5,1,2,6},{3,7,6,2},{0,1,5,4}};
 const GLfloat normal[6][3]={{0,0,1},{0,0,-1},{-1,0,0},{1,0,0},{0,1,0},{0,-1,0}};
 glBegin(GL_QUADS);for(int f=0;f<6;f++){glNormal3fv(normal[f]);for(int j=0;j<4;j++){glTexCoord2f(j==1||j==2,j>=2);glVertex3fv(p[faces[f][j]]);}}glEnd();
}
int main(int argc,char**argv){
 setvbuf(stdout,0,_IOLBF,0);signal(SIGINT,quit_signal);signal(SIGTERM,quit_signal);
 int result=1,seconds=argc>2?atoi(argv[2]):8;const char*mode=argc>1?argv[1]:"3d";int is3d=!strcmp(mode,"3d");
 SDL_Window*w=0;SDL_GLContext ctx=0;GLuint texture=0,buffer=0,fbo=0,ft=0,depth=0;void*gles=0;
 REQUIRE(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK)==0);
 SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,16);
 w=SDL_CreateWindow("RG35XX gl4es check",0,0,640,480,SDL_WINDOW_OPENGL|SDL_WINDOW_FULLSCREEN);REQUIRE(w);
 ctx=SDL_GL_CreateContext(w);REQUIRE(ctx);REQUIRE(SDL_GL_MakeCurrent(w,ctx)==0);REQUIRE(SDL_GL_SetSwapInterval(1)==0);REQUIRE(SDL_GL_GetProcAddress("glBegin"));
 printf("GL_VERSION=%s\nGL_RENDERER=%s\nGL_VENDOR=%s\nGL_EXTENSIONS=%s\n",glGetString(GL_VERSION),glGetString(GL_RENDERER),glGetString(GL_VENDOR),glGetString(GL_EXTENSIONS));
 gles=dlopen("libGLESv2.so",RTLD_NOW|RTLD_LOCAL);REQUIRE(gles);const unsigned char*(*native_get_string)(unsigned)=dlsym(gles,"glGetString");REQUIRE(native_get_string);
 printf("NATIVE_GLES_RENDERER=%s\n",native_get_string(GL_RENDERER));REQUIRE(strstr((const char*)native_get_string(GL_RENDERER),"PowerVR"));
 GLint bits=0;glGetIntegerv(GL_DEPTH_BITS,&bits);printf("DEPTH_BITS=%d\n",bits);REQUIRE(bits>=16);
 unsigned char pixels[32*32*4];for(int y=0;y<32;y++)for(int x=0;x<32;x++){int i=(y*32+x)*4;pixels[i]=((x/4+y/4)&1)?255:40;pixels[i+1]=x*8;pixels[i+2]=y*8;pixels[i+3]=200;}
 glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,32,32,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);REQUIRE(check("texture"));
 glGenFramebuffers(1,&fbo);glBindFramebuffer(GL_FRAMEBUFFER,fbo);glGenTextures(1,&ft);glBindTexture(GL_TEXTURE_2D,ft);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,128,128,0,GL_RGBA,GL_UNSIGNED_BYTE,0);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,ft,0);glGenRenderbuffers(1,&depth);glBindRenderbuffer(GL_RENDERBUFFER,depth);glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT16,128,128);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);REQUIRE(glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
 glViewport(0,0,128,128);glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);unsigned char sample[4];glReadPixels(64,64,1,1,GL_RGBA,GL_UNSIGNED_BYTE,sample);printf("FBO_PIXEL=%u,%u,%u,%u\n",sample[0],sample[1],sample[2],sample[3]);REQUIRE(sample[2]>240&&sample[0]<10&&sample[1]<10);glBindFramebuffer(GL_FRAMEBUFFER,0);REQUIRE(check("fbo_with_depth"));
 const GLfloat vertices[]={340,50,0,0,0, 460,50,0,1,0, 400,150,0,.5f,1};
 glGenBuffers(1,&buffer);glBindBuffer(GL_ARRAY_BUFFER,buffer);glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);glBindBuffer(GL_ARRAY_BUFFER,0);REQUIRE(check("vbo_upload"));
 glEnable(GL_TEXTURE_2D);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glBindTexture(GL_TEXTURE_2D,texture);
 Uint64 freq=SDL_GetPerformanceFrequency(),start=SDL_GetPerformanceCounter(),frames=0;
 while(!stop&&(SDL_GetPerformanceCounter()-start)/(double)freq<seconds){
  SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT||(e.type==SDL_KEYDOWN&&e.key.keysym.sym==SDLK_ESCAPE))stop=1;}
  glViewport(0,0,640,480);glClearColor(.05,.06,.1,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();glBindTexture(GL_TEXTURE_2D,texture);glColor4f(1,1,1,1);
  if(is3d){
   glMatrixMode(GL_PROJECTION);glFrustum(-.133333,.133333,-.1,.1,.2,20);glMatrixMode(GL_MODELVIEW);glTranslatef(0,0,-5);glRotatef(frames,1,1,.5f);glEnable(GL_DEPTH_TEST);glEnable(GL_LIGHTING);glEnable(GL_LIGHT0);glEnable(GL_NORMALIZE);GLfloat pos[4]={1,1,3,1},color[4]={1,1,1,1};glLightfv(GL_LIGHT0,GL_POSITION,pos);glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE,color);cube();
  }else{
   glDisable(GL_LIGHTING);glDisable(GL_DEPTH_TEST);glMatrixMode(GL_PROJECTION);glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);
   glPushMatrix();glTranslatef(180,180,0);glRotatef(frames,0,0,1);glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2f(-80,-80);glTexCoord2f(1,0);glVertex2f(80,-80);glTexCoord2f(1,1);glVertex2f(80,80);glTexCoord2f(0,1);glVertex2f(-80,80);glEnd();glPopMatrix();
   glEnableClientState(GL_VERTEX_ARRAY);glEnableClientState(GL_TEXTURE_COORD_ARRAY);glVertexPointer(3,GL_FLOAT,5*sizeof(GLfloat),vertices);glTexCoordPointer(2,GL_FLOAT,5*sizeof(GLfloat),vertices+3);glDrawArrays(GL_TRIANGLES,0,3);
   glPushMatrix();glTranslatef(0,200,0);glBindBuffer(GL_ARRAY_BUFFER,buffer);glVertexPointer(3,GL_FLOAT,5*sizeof(GLfloat),0);glTexCoordPointer(2,GL_FLOAT,5*sizeof(GLfloat),(void*)(3*sizeof(GLfloat)));glDrawArrays(GL_TRIANGLES,0,3);glBindBuffer(GL_ARRAY_BUFFER,0);glPopMatrix();glDisableClientState(GL_VERTEX_ARRAY);glDisableClientState(GL_TEXTURE_COORD_ARRAY);
  }
  REQUIRE(check(frames==0?"first_frame":"frame"));SDL_GL_SwapWindow(w);frames++;
 }
 printf("GL4ES_TEST_PASS mode=%s frames=%llu fps=%.3f immediate=OK matrices=OK textures=OK blend=OK %s\n",mode,(unsigned long long)frames,frames*freq/(double)(SDL_GetPerformanceCounter()-start),is3d?"depth=OK lighting=OK textured_cube=OK":"vertex_arrays=OK vbo=OK");
 glDeleteBuffers(1,&buffer);buffer=0;glDeleteFramebuffers(1,&fbo);fbo=0;glDeleteRenderbuffers(1,&depth);depth=0;glDeleteTextures(1,&ft);ft=0;glDeleteTextures(1,&texture);texture=0;SDL_GL_DeleteContext(ctx);ctx=SDL_GL_CreateContext(w);REQUIRE(ctx);glViewport(0,0,640,480);glClearColor(.2,.1,.4,1);glClear(GL_COLOR_BUFFER_BIT);glBegin(GL_TRIANGLES);glColor3f(1,1,1);glVertex2f(-.5,-.5);glVertex2f(.5,-.5);glVertex2f(0,.5);glEnd();SDL_GL_SwapWindow(w);REQUIRE(check("context_recreate"));printf("CONTEXT_RECREATE_PASS\n");result=0;
cleanup:
 if(ctx){if(buffer)glDeleteBuffers(1,&buffer);if(fbo)glDeleteFramebuffers(1,&fbo);if(depth)glDeleteRenderbuffers(1,&depth);if(ft)glDeleteTextures(1,&ft);if(texture)glDeleteTextures(1,&texture);SDL_GL_DeleteContext(ctx);}if(w)SDL_DestroyWindow(w);SDL_Quit();if(gles)dlclose(gles);return result;
}
