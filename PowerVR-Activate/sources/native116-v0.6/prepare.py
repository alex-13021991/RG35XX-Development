from pathlib import Path
import shutil,tarfile,hashlib,json,zipfile,os
repo=Path('/home/alex/RG35XX/RG35XX-Development');w=Path('/home/alex/RG35XX/Work/powervr-v06');w.mkdir(exist_ok=True)
src=Path(__file__).parent
old=repo/'PowerVR-Activate/variants/native116/package'
stage=w/'package';shutil.copytree(old,stage,dirs_exist_ok=True)
pkg=stage/'Roms/APPS/PowerVR';payload=pkg/'payload'
install=w/'installation';install.mkdir(exist_ok=True)
shutil.copytree(repo/'PowerVR-Activate/binaries/native116/runtime',install/'runtime',dirs_exist_ok=True)
shutil.copytree(repo/'PowerVR-Activate/binaries/native116/modules',install/'modules',dirs_exist_ok=True)
sdk=Path('/home/alex/RG35XX/Work/powervr-sdk/release/PowerVR-SDK')
addon=Path('/home/alex/RG35XX/Work/powervr-sdk/release/PowerVR-Ports-Runtime/payload')
for p in (addon/'lib').iterdir():shutil.copy2(p,install/'runtime'/p.name)
shutil.copytree(addon/'etc',install/'etc',dirs_exist_ok=True);shutil.copytree(addon/'licenses',install/'licenses',dirs_exist_ok=True)
shutil.copytree(addon/'bin',install/'bin',dirs_exist_ok=True)
(install/'tests').mkdir(exist_ok=True)
for n in ['sdl-check','gl4es-check','lcd-check','cxx-check','rumble-check']:
 p=sdk/'examples/bin'/n
 if p.exists():shutil.copy2(p,install/'tests'/n)
for n in ['start.sh']:shutil.copy2(pkg/n,install/n)
for n in ['run-app.sh','verify.sh']:shutil.copy2(src/n,install/n)
shutil.copy2(pkg/'payload/tools/audio-test',install/'audio-test')
(install/'RUNTIME-VERSION').write_text('native116-0.6\n');(install/'ABI-ID').write_text('rg35xx-pvr-hf-time32-v1\n')
(install/'SDK-VERSION').write_text('0.2.0\n')
for p in install.rglob('*'):
 if p.is_file() and (p.suffix in ['.sh','.so'] or '.so.' in p.name or p.parent.name in ['bin','tests'] or p.name in ['ld-linux-armhf.so.3','pvrsrvctl','audio-test','gles-probe']):p.chmod(0o755)
(install/'COMPONENTS-SHA256SUMS').write_text(''.join(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+str(p.relative_to(install))+'\n' for p in sorted(install.rglob('*')) if p.is_file() and p.name!='COMPONENTS-SHA256SUMS'))
with tarfile.open(payload/'installation.tar.gz','w:gz') as t:
 for p in sorted(install.iterdir()):t.add(p,arcname=p.name)
# v0.6 has one complete payload; retain the original fdt tool and sources/licenses.
for name in ['runtime.tar.gz']:
 p=payload/name
 if p.exists():p.unlink()
for n in ['autostart.sh','install.sh','restore.sh','verify.sh']:shutil.copy2(src/n,pkg/n)
(pkg/'README-RU.txt').write_text('PowerVR Native116 v0.6 для оригинальной RG35XX, GarlicOS 1.4.9.\nЧистая установка после удаления прежнего патча. Ядро #116 не заменяется.\nЕдиный glibc/hard-float/time32 Runtime в CFW/PowerVR/runtime.\nGPU запускается в фоне через 5 секунд.\nPowerVR Restore возвращает DTB и удаляет приватный Runtime; исходная резервная копия сохраняется.\n')
(pkg/'PAYLOAD-SHA256SUMS').write_text(''.join(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+str(p.relative_to(pkg))+'\n' for p in sorted(pkg.rglob('*')) if p.is_file() and p.name not in ['PAYLOAD-SHA256SUMS','install.log','restore.log','kernel-gpu.dtb']))
archive=src/'PowerVR-GarlicOS-1.4.9-RG35XX-native116-v0.6.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,6) as z:
 for p in stage.rglob('*'):
  if p.is_file():z.write(p,p.relative_to(stage))
shutil.copytree(stage,src/'device-package',dirs_exist_ok=True)
print('Prepared',archive,archive.stat().st_size)
