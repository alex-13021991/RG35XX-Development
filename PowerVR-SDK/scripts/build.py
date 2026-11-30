#!/usr/bin/env python3
"""Rebuild SDK components using only bundled sources and target sysroot."""
from pathlib import Path
import os,subprocess,shutil,tarfile,argparse
root=Path(__file__).resolve().parents[1]
if not (root/'sysroot').is_dir(): raise SystemExit('First unpack kits with scripts/unpack-kit.py; run build.py inside the extracted SDK.')
work=root/'build';work.mkdir(exist_ok=True)
sys=root/'sysroot';sources=root/'sources';logs=root/'docs/build-logs';logs.mkdir(parents=True,exist_ok=True)
env=os.environ.copy();env.update(CC='arm-linux-gnueabihf-gcc-12',CXX='arm-linux-gnueabihf-g++-12',LC_ALL='C')
env['PKG_CONFIG_LIBDIR']=str(root/'pkgconfig');env.pop('PKG_CONFIG_PATH',None)
flags=['--sysroot='+str(sys),'-B'+str(sys/'usr/lib/arm-linux-gnueabihf')+'/', '-mcpu=cortex-a9','-mfpu=neon','-mfloat-abi=hard','-O2','-D_TIME_BITS=32','-D_FILE_OFFSET_BITS=64','-D_FORTIFY_SOURCE=2','-fPIC','-nostdinc','-isystem',subprocess.check_output([env['CC'],'-print-file-name=include'],text=True).strip(),'-isystem',str(sys/'usr/include'),'-isystem',str(sys/'usr/include/arm-linux-gnueabihf'),'-I'+str(root/'include')]
link=['-L'+str(root/'lib'),'-L'+str(sys/'usr/lib/arm-linux-gnueabihf'),'-Wl,-rpath-link,'+str(root/'lib')+',-rpath-link,'+str(sys/'usr/lib/arm-linux-gnueabihf')]
def run(args,name,cwd=None,extra=None):
 with (logs/(name+'.log')).open('w') as f:
  subprocess.run(list(map(str,args)),cwd=cwd,env={**env,**(extra or {})},stdout=f,stderr=subprocess.STDOUT,check=True)
 print(name, 'OK',flush=True)
def extract(archive,name):
 dst=work/'sources'/name
 if not dst.exists():
  dst.parent.mkdir(exist_ok=True)
  with tarfile.open(sources/archive) as t:t.extractall(dst.parent,filter='data')
 return dst
alsa=extract('alsa-lib-1.2.8.tar.bz2','alsa-lib-1.2.8');ab=work/'alsa';ab.mkdir(exist_ok=True)
run([alsa/'configure','--host=arm-linux-gnueabihf','--prefix=/usr','--libdir=/usr/lib/arm-linux-gnueabihf','--disable-static','--disable-python','--disable-topology','--disable-ucm'],'alsa-configure',ab,{'CFLAGS':' '.join(flags),'LDFLAGS':' '.join(link+['--sysroot='+str(sys),'-B'+str(sys/'usr/lib/arm-linux-gnueabihf')+'/'])})
run(['make','-j4'],'alsa-build',ab);run(['make','DESTDIR='+str(sys),'install'],'alsa-install',ab)
for p in (sys/'usr/lib/arm-linux-gnueabihf').glob('libasound.so*'):shutil.copy2(p,root/'lib'/p.name,follow_symlinks=True)
for library,extra in [('rg-device',['-lasound']),('rg-lcd',['-lEGL'])]:
 run([env['CC'],*flags,'-shared',sources/'lcd-backend'/(library.replace('-','_')+'.c'),*link,'-Wl,-soname,lib'+library+'.so.1',*extra,'-o',root/'lib'/('lib'+library+'.so.1')],library)
 p=root/'lib'/('lib'+library+'.so')
 if p.exists() or p.is_symlink():p.unlink()
 p.symlink_to('lib'+library+'.so.1')
sdl=extract('SDL2-2.26.5.tar.gz','SDL2-2.26.5')
if not (sdl/'.rg35xx-sdk-patched').exists():
 run(['patch','-p1','-i',root/'patches/SDL2-2.26.5-rg35xx.patch'],'sdl-patch',sdl)
 (sdl/'.rg35xx-sdk-patched').touch()
opts=['-DSDL_SHARED=ON','-DSDL_STATIC=OFF','-DSDL_TEST=OFF','-DSDL_X11=OFF','-DSDL_WAYLAND=OFF','-DSDL_KMSDRM=OFF','-DSDL_RPI=OFF','-DSDL_VIVANTE=OFF','-DSDL_DIRECTFB=OFF','-DSDL_OPENGL=OFF','-DSDL_OPENGLES=ON','-DSDL_VULKAN=OFF','-DSDL_OFFSCREEN=OFF','-DSDL_ALSA=ON','-DSDL_ALSA_SHARED=OFF','-DSDL_PULSEAUDIO=OFF','-DSDL_PIPEWIRE=OFF','-DSDL_JACK=OFF','-DSDL_LIBUDEV=OFF','-DSDL_HIDAPI=OFF','-DSDL_IBUS=OFF','-DSDL_FCITX=OFF','-DSDL_DBUS=OFF','-DOPENGL_egl_LIBRARY=EGL','-DOPENGL_gles2_LIBRARY=GLESv2']
common=['-G','Ninja','-DCMAKE_TOOLCHAIN_FILE='+str(root/'cmake/rg35xx-powervr.cmake'),'-DCMAKE_BUILD_TYPE=Release','-DCMAKE_SKIP_RPATH=ON']
run(['cmake','-S',sdl,'-B',work/'sdl',*common,'-DCMAKE_C_FLAGS_RELEASE=-O2 -DNDEBUG','-DCMAKE_INSTALL_PREFIX='+str(root),'-DRG35XX_SDK='+str(root),*opts],'sdl-configure')
run(['cmake','--build',work/'sdl','-j4'],'sdl-build');run(['cmake','--install',work/'sdl'],'sdl-install')
shutil.copytree(root/'include/SDL2',sys/'usr/include/SDL2',dirs_exist_ok=True)
(root/'lib/pkgconfig/sdl2.pc').write_text((root/'pkgconfig/sdl2.pc').read_text().replace('prefix=${pcfiledir}/..','prefix=${pcfiledir}/../..'))
gl=extract('gl4es.tar.gz','gl4es')
run(['cmake','-S',gl,'-B',work/'gl4es',*common,'-DCMAKE_C_FLAGS_RELEASE=-O2 -DNDEBUG -DGL4ES_COMPILE_FOR_USE_IN_SHARED_LIB','-DNOX11=ON','-DNOEGL=ON','-DNO_INIT_CONSTRUCTOR=ON','-DDEFAULT_ES=2','-DGBM=OFF','-DUSE_CLOCK=ON'],'gl4es-configure')
run(['cmake','--build',work/'gl4es','-j4'],'gl4es-build');shutil.copy2(gl/'lib/libGL.so.1',root/'lib/libGL.so.1')
run(['python3',root/'scripts/audit-elf.py',*[str(p) for p in (root/'lib').glob('*.so*')],'--lib',root/'lib','--lib',root/'runtime/base','--vendor-manifest',root/'docs/provenance-base.json','--output',root/'docs/abi-rebuilt.json'],'abi-audit')
print('SDK rebuild finished. Target libraries remain inside this SDK.')
