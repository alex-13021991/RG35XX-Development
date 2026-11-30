from pathlib import Path
import hashlib,lzma,subprocess,tarfile,urllib.request,json,shutil

work=Path('/home/alex/RG35XX/Work/jazz2-powervr')
port=Path('/home/alex/RG35XX/Anbernic-RG35XX/Jazz2_RG35XX')
pvr=Path('/home/alex/RG35XX/RG35XX-Development/PowerVR-Activate/binaries/native116/runtime')
work.mkdir(exist_ok=True)
downloads=work/'downloads'; downloads.mkdir(exist_ok=True)
def fetch(url,path,sha=None):
    if not path.exists():
        with urllib.request.urlopen(url,timeout=60) as r,path.open('wb') as f: shutil.copyfileobj(r,f)
    if sha and hashlib.sha256(path.read_bytes()).hexdigest()!=sha: raise ValueError('Hash mismatch: '+str(path))
index=downloads/'bookworm-armhf-Packages.xz'
fetch('https://deb.debian.org/debian/dists/bookworm/main/binary-armhf/Packages.xz',index)
wanted={'libc6','libc6-dev','linux-libc-dev','libstdc++6','libstdc++-12-dev','libgcc-s1','libgcc-12-dev','libatomic1',
        'zlib1g','zlib1g-dev','libasound2','libasound2-dev','libegl-dev','libgles-dev','libgl-dev','libglx-dev','libglvnd-core-dev'}
packages={}
for text in lzma.decompress(index.read_bytes()).decode().split('\n\n'):
    fields={line.split(': ',1)[0]:line.split(': ',1)[1] for line in text.splitlines() if ': ' in line and not line.startswith(' ')}
    if fields.get('Package') in wanted: packages[fields['Package']]=fields
assert set(packages)==wanted,wanted-set(packages)
sysroot=work/'sysroot'; sysroot.mkdir(exist_ok=True)
for name,p in sorted(packages.items()):
    deb=downloads/Path(p['Filename']).name
    fetch('https://deb.debian.org/debian/'+p['Filename'],deb,p['SHA256'])
    subprocess.run(['dpkg-deb','-x',str(deb),str(sysroot)],check=True)
    print(name,p['Version'],flush=True)
(work/'debian-packages.json').write_text(json.dumps(packages,indent=2)+'\n')
target=sysroot/'usr/lib/arm-linux-gnueabihf'
for f in pvr.iterdir():
    if f.name.startswith(('libEGL','libGLES','libIMG','libpvr','libsrv','libusc','libglsl','libdrm')):
        shutil.copyfile(f,target/f.name)
# Use exactly the already-validated PVR glibc and loader, retaining new libgcc for C++.
shutil.copyfile(pvr/'libc.so.6',sysroot/'lib/arm-linux-gnueabihf/libc.so.6')
shutil.copyfile(pvr/'libm.so.6',sysroot/'lib/arm-linux-gnueabihf/libm.so.6')
shutil.copyfile(pvr/'ld-linux-armhf.so.3',sysroot/'lib/ld-linux-armhf.so.3')
for name in ['libEGL','libGLESv2','libdrm']:
    f=target/(name+'.so')
    if not f.exists(): f.symlink_to(name+'.so.2')
fetch('https://www.libsdl.org/release/SDL2-2.0.8.tar.gz',downloads/'SDL2-2.0.8.tar.gz')
for archive,folder in [(downloads/'SDL2-2.0.8.tar.gz','SDL2-2.0.8'),
                       (port/'vendor/openal-soft-1.18.1.tar.gz','openal-soft-openal-soft-1.18.1'),
                       (port/'vendor/libopenmpt-0.5.34.tar.gz','libopenmpt-0.5.34+release.autotools')]:
    if not (work/folder).exists():
        with tarfile.open(archive) as t: t.extractall(work,filter='data')
if not (work/'engine').exists():
    env={**__import__('os').environ,'JAZZ2_WORK':str(work)}
    subprocess.run(['bash',str(port/'scripts/source.sh')],env=env,check=True)
print('Prepared isolated PowerVR source and sysroot')
