extern int open(const char*,int,...),close(int),ioctl(int,unsigned long,...),printf(const char*,...);
extern int *__errno_location(void);
int drmOpen(const char*n,const char*b){int fd=open("/dev/pvrsrvkm",2);printf("bridge probe: drmOpen(%s,%s) -> %d errno=%d\n",n,b,fd,*__errno_location());return fd;}
int drmClose(int fd){return close(fd);}
int drmDropMaster(int fd){return 0;}
int drmCommandNone(int fd,unsigned long cmd){printf("bridge probe: drmCommandNone %lu\n",cmd);return 0;}
int drmCommandWrite(int fd,unsigned long cmd,void*p,unsigned long size){unsigned *v=p;printf("bridge probe: command=%lu size=%lu id=0x%x\n",cmd,size,v[0]);int r=ioctl(fd,0xc01c6700UL,p);printf("bridge probe: ioctl -> %d errno=%d\n",r,*__errno_location());return r;}
