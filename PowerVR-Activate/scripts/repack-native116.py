#!/usr/bin/env python3
"""Repack v0.6 from repository sources and the included tested binary payload."""
from pathlib import Path
import tarfile,tempfile,shutil,hashlib,zipfile,sys
root=Path(__file__).resolve().parents[1]
source=root/'variants/native116-v0.6/package'
out=Path(sys.argv[1]).expanduser().resolve() if len(sys.argv)>1 else root.parent.parent/'Work/native116-v06-repack'
out.mkdir(parents=True,exist_ok=True)
def sums(folder,path):path.write_text(''.join(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+str(p.relative_to(folder))+'\n' for p in sorted(folder.rglob('*')) if p.is_file() and p!=path))
with tempfile.TemporaryDirectory() as tmp:
 stage=Path(tmp)/'package';shutil.copytree(source,stage)
 pkg=stage/'Roms/APPS/PowerVR';install=Path(tmp)/'installation';install.mkdir()
 with tarfile.open(pkg/'payload/installation.tar.gz') as t:t.extractall(install,filter='data')
 for n in ['install.sh','restore.sh','autostart.sh','verify.sh']:shutil.copy2(root/'sources/native116-v0.6'/n,pkg/n)
 for n in ['run-app.sh','verify.sh']:shutil.copy2(root/'sources/native116-v0.6'/n,install/n)
 sums(install,install/'COMPONENTS-SHA256SUMS')
 with tarfile.open(pkg/'payload/installation.tar.gz','w:gz') as t:
  for p in sorted(install.iterdir()):t.add(p,arcname=p.name)
 sums(pkg,pkg/'PAYLOAD-SHA256SUMS')
 archive=out/'PowerVR-GarlicOS-1.4.9-RG35XX-native116-v0.6.zip'
 with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,6) as z:
  for p in stage.rglob('*'):
   if p.is_file():z.write(p,p.relative_to(stage))
 print(archive)
