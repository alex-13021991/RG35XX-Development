
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libfdt.h>
static int alias_gpio(void*b,int node,const char*oldname,const char*newname){
 int length=0;if(fdt_getprop(b,node,newname,&length))return 0;
 const void*old=fdt_getprop(b,node,oldname,&length);unsigned char value[128];
 if(!old||length<=0||length>(int)sizeof(value)){fprintf(stderr,"Missing GPIO property %s\n",oldname);return -1;}
 memcpy(value,old,length);return fdt_setprop(b,node,newname,value,length);
}
int main(int argc,char**argv){
 if(argc!=3){fprintf(stderr,"Usage: fdt-enable INPUT OUTPUT\n");return 2;}
 FILE*f=fopen(argv[1],"rb");if(!f){perror("input");return 1;}fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);if(n<40||n>1048576){fclose(f);return 3;}
 void*b=calloc(1,n+4096);if(!b||fread(b,1,n,f)!=(size_t)n){fclose(f);free(b);return 4;}fclose(f);
 int err=fdt_check_full(b,n);if(err){fprintf(stderr,"invalid FDT: %s\n",fdt_strerror(err));return 5;}
 err=fdt_open_into(b,b,n+4096);if(err)return 6;
 int node=fdt_path_offset(b,"/gpu@b0300000");if(node<0||fdt_node_check_compatible(b,node,"actions,atm7039c-gpu")){fprintf(stderr,"Unsupported GPU node\n");return 7;}
 err=fdt_setprop_string(b,node,"status","okay");if(err)return 8;
 /* Koriki #40 calls this second headphone GPIO by a different name. */
 int audio=fdt_node_offset_by_compatible(b,-1,"actions,atc2603c-audio");
 if(audio<0){fprintf(stderr,"Missing ATC2603C audio node\n");return 12;}
 int length=0;
 if(!fdt_getprop(b,audio,"earphone_detect_gpios_new",&length)){
  const void*old=fdt_getprop(b,audio,"earphone_detect2_gpios",&length);
  unsigned char alias[128];
  if(!old||length<=0||length>(int)sizeof(alias)){fprintf(stderr,"Missing original second headphone GPIO\n");return 13;}
  memcpy(alias,old,length);
  err=fdt_setprop(b,audio,"earphone_detect_gpios_new",alias,length);
  if(err)return 14;
 }
 int power=fdt_node_offset_by_compatible(b,-1,"actions,atc2603c-power");
 if(power<0)return 15;
 if(alias_gpio(b,power,"charger_led_ctl","inner_charger_led_ctl"))return 16;
 if(alias_gpio(b,power,"charger_led2_ctl","inner_charger_led_ctl_new"))return 17;
 err=fdt_pack(b);if(err)return 9;
 f=fopen(argv[2],"wb");if(!f){perror("output");return 10;}n=fdt_totalsize(b);int ok=fwrite(b,1,n,f)==(size_t)n;int closed=fclose(f);free(b);return ok&&!closed?0:11;
}
