
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libfdt.h>
int main(int argc,char**argv){
 if(argc!=3){fprintf(stderr,"Usage: fdt-enable INPUT OUTPUT\n");return 2;}
 FILE*f=fopen(argv[1],"rb");if(!f){perror("input");return 1;}fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);if(n<40||n>1048576){fclose(f);return 3;}
 void*b=calloc(1,n+4096);if(!b||fread(b,1,n,f)!=(size_t)n){fclose(f);free(b);return 4;}fclose(f);
 int err=fdt_check_full(b,n);if(err){fprintf(stderr,"invalid FDT: %s\n",fdt_strerror(err));return 5;}
 err=fdt_open_into(b,b,n+4096);if(err)return 6;
 int node=fdt_path_offset(b,"/gpu@b0300000");if(node<0||fdt_node_check_compatible(b,node,"actions,atm7039c-gpu")){fprintf(stderr,"Unsupported GPU node\n");return 7;}
 err=fdt_setprop_string(b,node,"status","okay");if(err)return 8;
 err=fdt_pack(b);if(err)return 9;
 f=fopen(argv[2],"wb");if(!f){perror("output");return 10;}n=fdt_totalsize(b);int ok=fwrite(b,1,n,f)==(size_t)n;int closed=fclose(f);free(b);return ok&&!closed?0:11;
}
