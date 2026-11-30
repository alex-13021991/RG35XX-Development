#include <SDL.h>
#include <SDL_opengles2.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <signal.h>
#include "rg_device.h"
static volatile sig_atomic_t stop;
static void signal_stop(int n){(void)n;stop=1;}
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %s: %s\n",#x,SDL_GetError());goto done;}}while(0)
static void tone(void*unused,Uint8*stream,int length){(void)unused;static unsigned phase;Sint16*p=(Sint16*)stream;for(int i=0;i<length/4;i++){Sint16 v=(Sint16)(sinf(phase++*6.283185307f*440.f/44100.f)*1800.f);p[i*2]=p[i*2+1]=v;}}
int main(int argc,char**argv){
 setvbuf(stdout,0,_IOLBF,0);signal(SIGINT,signal_stop);signal(SIGTERM,signal_stop);
 int result=1,seconds=argc>2?atoi(argv[2]):8,vsync=argc>3?atoi(argv[3]):1;
 SDL_Window*w=0;SDL_Renderer*r=0;SDL_GLContext ctx=0;SDL_Texture*textures[3]={0},*target=0;SDL_AudioDeviceID audio=0;SDL_Joystick*joy=0;
 const char*mode=argc>1?argv[1]:"renderer";
 CHECK(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_JOYSTICK|SDL_INIT_GAMECONTROLLER|SDL_INIT_HAPTIC)==0);
 printf("SDL version=%d.%d.%d video=%s audio=%s\n",SDL_MAJOR_VERSION,SDL_MINOR_VERSION,SDL_PATCHLEVEL,SDL_GetCurrentVideoDriver(),SDL_GetCurrentAudioDriver());
 CHECK(SDL_strcmp(SDL_GetCurrentVideoDriver(),"rg35xx")==0);
 printf("JOYSTICKS %d\n",SDL_NumJoysticks());
 if(SDL_NumJoysticks()){joy=SDL_JoystickOpen(0);CHECK(joy);printf("JOYSTICK name=%s buttons=%d axes=%d\n",SDL_JoystickName(joy),SDL_JoystickNumButtons(joy),SDL_JoystickNumAxes(joy));}
 if(!SDL_strcmp(mode,"gl")){SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);}
 w=SDL_CreateWindow("RG35XX PowerVR SDL2 SDK",0,0,640,480,SDL_WINDOW_SHOWN|SDL_WINDOW_FULLSCREEN|(!SDL_strcmp(mode,"gl")?SDL_WINDOW_OPENGL:0));CHECK(w);
 if(!SDL_strcmp(mode,"gl")){
  ctx=SDL_GL_CreateContext(w);CHECK(ctx);CHECK(SDL_GL_MakeCurrent(w,ctx)==0);CHECK(SDL_GL_GetProcAddress("glClear"));CHECK(SDL_GL_SetSwapInterval(vsync)==0);
  printf("GL renderer=%s version=%s swap_interval=%d\n",glGetString(GL_RENDERER),glGetString(GL_VERSION),SDL_GL_GetSwapInterval());
  Uint64 start=SDL_GetPerformanceCounter(),frames=0,freq=SDL_GetPerformanceFrequency();
  while(!stop&&(SDL_GetPerformanceCounter()-start)/(double)freq<seconds){SDL_Event e;while(SDL_PollEvent(&e))if(e.type==SDL_QUIT)stop=1;glClearColor(.1f,.5f,.2f,1);glClear(GL_COLOR_BUFFER_BIT);SDL_GL_SwapWindow(w);frames++;}
  printf("RAW_GL frames=%llu fps=%.3f error=0x%x\n",(unsigned long long)frames,frames*freq/(double)(SDL_GetPerformanceCounter()-start),glGetError());
 }else{
  int software=!SDL_strcmp(mode,"software");SDL_SetHint(SDL_HINT_RENDER_DRIVER,software?"software":"opengles2");
  int driver_index=-1;if(software){for(int i=0;i<SDL_GetNumRenderDrivers();i++){SDL_RendererInfo ri;SDL_GetRenderDriverInfo(i,&ri);if(!SDL_strcmp(ri.name,"software")){driver_index=i;break;}}CHECK(driver_index>=0);}
  r=SDL_CreateRenderer(w,driver_index,(software?SDL_RENDERER_SOFTWARE:SDL_RENDERER_ACCELERATED)|SDL_RENDERER_TARGETTEXTURE|(vsync?SDL_RENDERER_PRESENTVSYNC:0));CHECK(r);
  SDL_RendererInfo info;CHECK(SDL_GetRendererInfo(r,&info)==0);printf("RENDERER name=%s flags=0x%x\n",info.name,info.flags);CHECK(SDL_strcmp(info.name,software?"software":"opengles2")==0);CHECK(info.flags&(software?SDL_RENDERER_SOFTWARE:SDL_RENDERER_ACCELERATED));
  if(!software){printf("GL renderer=%s version=%s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));CHECK(strstr((const char*)glGetString(GL_RENDERER),"PowerVR"));}
  const Uint32 formats[3]={SDL_PIXELFORMAT_RGB565,SDL_PIXELFORMAT_RGB24,SDL_PIXELFORMAT_RGBA8888};
  for(int i=0;i<3;i++){SDL_Surface*s=SDL_CreateRGBSurfaceWithFormat(0,32,32,SDL_BITSPERPIXEL(formats[i]),formats[i]);CHECK(s);SDL_FillRect(s,0,SDL_MapRGBA(s->format,220,i*80,255-i*70,180));textures[i]=SDL_CreateTexture(r,formats[i],SDL_TEXTUREACCESS_STREAMING,32,32);CHECK(textures[i]);CHECK(SDL_UpdateTexture(textures[i],0,s->pixels,s->pitch)==0);SDL_FreeSurface(s);CHECK(SDL_SetTextureBlendMode(textures[i],SDL_BLENDMODE_BLEND)==0);printf("TEXTURE %s OK\n",SDL_GetPixelFormatName(formats[i]));}
  target=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGBA8888,SDL_TEXTUREACCESS_TARGET,128,128);CHECK(target);CHECK(SDL_SetRenderTarget(r,target)==0);SDL_SetRenderDrawColor(r,255,0,0,255);CHECK(SDL_RenderClear(r)==0);
  /* One explicit validation readback, outside rendering/performance loops.
   * Never used to present the frame. */
  Uint32 pixel=0;SDL_Rect sample={64,64,1,1};CHECK(SDL_RenderReadPixels(r,&sample,SDL_PIXELFORMAT_RGBA8888,&pixel,4)==0);CHECK((pixel&0xff000000u)==0xff000000u);printf("TARGET_PIXEL 0x%08x OK\n",pixel);
  CHECK(SDL_SetRenderTarget(r,0)==0);CHECK(SDL_RenderSetLogicalSize(r,320,240)==0);
  SDL_AudioSpec want,have;SDL_zero(want);want.freq=44100;want.format=AUDIO_S16SYS;want.channels=2;want.samples=1024;want.callback=tone;
  audio=SDL_OpenAudioDevice(0,0,&want,&have,0);CHECK(audio);SDL_PauseAudioDevice(audio,0);printf("AUDIO opened %d Hz channels=%d samples=%d\n",have.freq,have.channels,have.samples);
  {int volume=rg_volume_get();printf("VOLUME initial=%d\n",volume);CHECK(volume>=0);CHECK(rg_volume_set(volume)==0);}
  if(joy){int rumble=SDL_JoystickRumble(joy,12000,12000,250);printf("RUMBLE has=%d result=%d\n",SDL_JoystickHasRumble(joy),rumble);CHECK(rumble==0);}
  Uint64 freq=SDL_GetPerformanceFrequency(),start=SDL_GetPerformanceCounter(),frames=0;unsigned events=0;
  while(!stop&&(SDL_GetPerformanceCounter()-start)/(double)freq<seconds){
   SDL_Event e;while(SDL_PollEvent(&e)){if(e.type==SDL_QUIT)stop=1;if(e.type==SDL_KEYDOWN){printf("KEY %s\n",SDL_GetKeyName(e.key.keysym.sym));events++;if(e.key.keysym.sym==SDLK_ESCAPE)stop=1;}if(e.type==SDL_JOYBUTTONDOWN){printf("BUTTON id=%u state=%u\n",e.jbutton.button,e.jbutton.state);events++;}if(e.type==SDL_JOYAXISMOTION){printf("AXIS id=%u value=%d\n",e.jaxis.axis,e.jaxis.value);events++;}}
   SDL_SetRenderDrawColor(r,12,20,35,255);CHECK(SDL_RenderClear(r)==0);
   for(int i=0;i<100;i++){SDL_Rect dst={(i*37)%288,(i*19)%208,32,32};CHECK(SDL_RenderCopyEx(r,textures[i%3],0,&dst,(frames+i)%360,0,SDL_FLIP_NONE)==0);}
   SDL_Rect tdst={240,160,64,64};CHECK(SDL_RenderCopy(r,target,0,&tdst)==0);
   SDL_Vertex v[3]={{{20,20},{255,255,0,160},{0,0}},{{160,20},{0,255,255,160},{1,0}},{{90,100},{255,0,255,160},{.5f,1}}};CHECK(SDL_RenderGeometry(r,0,v,3,0,0)==0);
   SDL_RenderPresent(r);frames++;
  }
  printf("SDL_RENDER frames=%llu fps=%.3f events=%u logical=320x240 geometry=OK rotation=OK blending=OK target=OK\n",(unsigned long long)frames,frames*freq/(double)(SDL_GetPerformanceCounter()-start),events);
 }
 result=0;printf("SDL_TEST_PASS\n");
done:
 if(audio)SDL_CloseAudioDevice(audio);if(joy)SDL_JoystickClose(joy);if(ctx)SDL_GL_DeleteContext(ctx);for(int i=0;i<3;i++)if(textures[i])SDL_DestroyTexture(textures[i]);if(target)SDL_DestroyTexture(target);if(r)SDL_DestroyRenderer(r);if(w)SDL_DestroyWindow(w);SDL_Quit();return result;
}
