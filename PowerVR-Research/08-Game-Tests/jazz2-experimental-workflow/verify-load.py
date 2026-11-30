from pathlib import Path
import os,subprocess,shutil
w=Path('/home/alex/RG35XX/Work/jazz2-powervr')
app=w/'package/Roms/PORTS/Jazz Jackrabbit 2 PowerVR'
result=subprocess.run(['qemu-arm','-cpu','cortex-a9',str(app/'lib/ld-linux-armhf.so.3'),
    '--library-path',str(app/'lib'),'--list',str(app/'jazz2')],text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
print(result.stdout)
(w/'logs/loader-check.log').write_text(result.stdout)
assert result.returncode==0,result.returncode
elf=subprocess.check_output(['readelf','-hA',str(app/'jazz2')],text=True,env={**os.environ,'LC_ALL':'C'})
assert 'hard-float ABI' in elf and 'Tag_ABI_VFP_args: VFP registers' in elf
out=Path('/mnt/d/Temp/RG35XX/Out/Jazz2-PowerVR/device-app')
shutil.copytree(app,out,dirs_exist_ok=True)
print('ARM hard-float ABI and complete private runtime resolved')
