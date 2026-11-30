#include "rg_device.h"
#include <stdio.h>
#include <errno.h>
#include <alsa/asoundlib.h>
static int number_write(const char*path,int value){FILE*f=fopen(path,"w");if(!f)return -1;int ok=fprintf(f,"%d\n",value)>0;if(fclose(f))ok=0;return ok?0:-1;}
int rg_volume_get(void){FILE*f=fopen("/sys/class/volume/value","r");if(!f)return -1;int value=-1;int ok=fscanf(f,"%d",&value)==1;fclose(f);if(!ok||value<0||value>40){errno=EIO;return -1;}return value;}
int rg_volume_set(int value){
 if(value<0||value>40){errno=EINVAL;return -1;}
 snd_ctl_t*ctl=0;snd_ctl_elem_id_t*id;snd_ctl_elem_value_t*v;
 snd_ctl_elem_id_alloca(&id);snd_ctl_elem_value_alloca(&v);
 int result=snd_ctl_open(&ctl,"hw:0",0);if(result<0){errno=-result;return -1;}
 snd_ctl_elem_id_set_interface(id,SND_CTL_ELEM_IFACE_MIXER);snd_ctl_elem_id_set_name(id,"DAC PA Volume");snd_ctl_elem_value_set_id(v,id);snd_ctl_elem_value_set_integer(v,0,value);
 result=snd_ctl_elem_write(ctl,v);snd_ctl_close(ctl);if(result<0){errno=-result;return -1;}
 return number_write("/sys/class/volume/value",value);
}
int rg_motor_set(int strength){if(strength<0||strength>100){errno=EINVAL;return -1;}return number_write("/sys/class/power_supply/battery/moto",strength);}
