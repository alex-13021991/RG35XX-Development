#include <stdio.h>
#include <alsa/asoundlib.h>
int main(void){snd_pcm_t*p=0;int r=snd_pcm_open(&p,"plughw:0,0",SND_PCM_STREAM_PLAYBACK,0);printf("open=%d %s\n",r,snd_strerror(r));if(r<0)return 1;
r=snd_pcm_set_params(p,SND_PCM_FORMAT_S16_LE,SND_PCM_ACCESS_RW_INTERLEAVED,2,44100,1,100000);printf("set_params=%d %s\n",r,snd_strerror(r));if(r<0){snd_pcm_close(p);return 2;}
short samples[882];long total=0;for(int block=0;block<100;block++){for(int j=0;j<441;j++){int pos=block*441+j;int amp=block<45?1800:0;int v=(pos%100<50)?amp:-amp;samples[j*2]=samples[j*2+1]=v;}long n=snd_pcm_writei(p,samples,441);if(n<0){printf("write=%ld %s\n",n,snd_strerror(n));snd_pcm_close(p);return 3;}total+=n;}
r=snd_pcm_drain(p);printf("frames=%ld drain=%d\n",total,r);snd_pcm_close(p);return r<0?4:0;}
