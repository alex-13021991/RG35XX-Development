from pathlib import Path
import hashlib,json,os,re,shutil,subprocess,tarfile,zipfile

work=Path('/home/alex/RG35XX/Work/jazz2-powervr')
port=Path('/home/alex/RG35XX/Anbernic-RG35XX/Jazz2_RG35XX')
out=Path('/mnt/d/Temp/RG35XX/Out/Jazz2-PowerVR')
stage=work/'package'
app=stage/'Roms/PORTS/Jazz Jackrabbit 2 PowerVR'
app.mkdir(parents=True,exist_ok=True)
lib=app/'lib'; lib.mkdir(exist_ok=True)
for stale in lib.glob('*DRIWSEGL*'): stale.unlink()
shutil.copy2(work/'build/jazz2',app/'jazz2')
sysroot=work/'sysroot'
roots=[sysroot/p for p in ['usr/lib','usr/lib/arm-linux-gnueabihf','lib/arm-linux-gnueabihf','lib','usr/lib/gcc/arm-linux-gnueabihf/12']]
needed=['ld-linux-armhf.so.3']
# These libraries are also opened dynamically by the PowerVR and audio stacks.
for f in (roots[1]).iterdir():
    if 'DRIWSEGL' not in f.name and f.name.startswith(('libEGL','libGLESv2','libIMG','libpvr','libsrv','libusc','libglsl','libdrm')):
        needed.append(f.name)
needed.append('libasound.so.2')
queue=[app/'jazz2']; seen=set(); copied=[]
def copy(name):
    if '/' in name: raise RuntimeError('Nonportable DT_NEEDED path: '+name)
    if name in seen: return
    seen.add(name)
    src=next((p/name for p in roots if (p/name).is_file()),None)
    if src is None and name=='libatomic.so.1':
        src=Path('/usr/arm-linux-gnueabihf/lib/libatomic.so.1')
    if src is None or not src.is_file(): raise RuntimeError('Missing runtime '+name)
    shutil.copyfile(src.resolve(),lib/name)
    (lib/name).chmod(0o755)
    copied.append({'name':name,'source':str(src),'sha256':hashlib.sha256(src.read_bytes()).hexdigest()})
    queue.append(lib/name)
for name in needed: copy(name)
while queue:
    obj=queue.pop()
    text=subprocess.check_output(['readelf','-d',str(obj)],text=True,env={**os.environ,'LC_ALL':'C'})
    for name in re.findall(r'\(NEEDED\).*?\[(.*?)\]',text): copy(name)
(out/'runtime-manifest.json').write_text(json.dumps(copied,indent=2)+'\n')
shutil.copy2(Path(__file__).with_name('launch.sh'),app/'launch.sh')
shutil.copy2(Path(__file__).with_name('alsoft.conf'),app/'alsoft.conf')
shutil.copy2(Path(__file__).with_name('alsa.conf'),app/'alsa.conf')
shutil.copy2(Path(__file__).with_name('port-entry.sh'),stage/'Roms/PORTS/Jazz Jackrabbit 2 PowerVR.sh')
imgs=stage/'Roms/PORTS/Imgs'; imgs.mkdir(exist_ok=True)
shutil.copy2(port/'assets/Jazz Jackrabbit 2.png',imgs/'Jazz Jackrabbit 2 PowerVR.png')
print('Staged:',app)
print('Libraries:',len(copied))
