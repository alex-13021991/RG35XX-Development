from pathlib import Path
p=Path('/home/alex/RG35XX/Work/powervr/gles-probe.c');s=p.read_text();s=s.replace('extern int printf','extern void *fopen(const char*,const char*);extern unsigned fwrite(const void*,unsigned,unsigned,void*);extern int fclose(void*);extern int clock_gettime(int,void*);\nextern int printf',1).replace('0x3057,64,0x3056,64','0x3057,640,0x3056,480')
a=s.index(' clearcolor(1,0,0,1);');b=s.index('\n}',a)
s=s[:a]+r'''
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
 static unsigned char pixels[640*480*4],row[640*3];read(0,0,640,480,0x1908,0x1401,pixels);void*f=fopen("/mnt/data/pvr-koriki/gles-triangle.ppm","wb");if(f){const char hdr[]="P6\n640 480\n255\n";fwrite(hdr,1,sizeof(hdr)-1,f);for(I y=479;y>=0;y--){for(I x=0;x<640;x++)for(I c=0;c<3;c++)row[x*3+c]=pixels[(y*640+x)*4+c];fwrite(row,1,sizeof(row),f);}fclose(f);}
 return er||px[0]<20||px[1]<20||px[2]<20?10:0;'''.replace('\\"','"')+s[b:]
p.write_text(s)
