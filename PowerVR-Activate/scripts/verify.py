#!/usr/bin/env python3
"""Offline integrity, release consistency and local Markdown-link checks."""
from pathlib import Path
import hashlib,io,json,re,tarfile,zipfile
root=Path(__file__).resolve().parents[1]
def check_manifest(path):
 count=0
 for line in path.read_text().splitlines():
  if not line.strip():continue
  digest,name=line.split('  ',1);f=(path.parent/name).resolve()
  if not f.is_relative_to(root):raise AssertionError('Path outside collection: '+name)
  assert f.is_file(),str(f)
  assert hashlib.sha256(f.read_bytes()).hexdigest()==digest,str(f)
  count+=1
 return count
count=0
for path in sorted(root.rglob('*')):
 if path.is_file() and path.name in ['SHA256SUMS','PAYLOAD-SHA256SUMS']:count+=check_manifest(path)
archives=[]
for path in sorted((root/'variants').glob('*/*.zip')):
 with zipfile.ZipFile(path) as archive:
  assert archive.testzip() is None,str(path)
  package=path.parent/'package'
  for item in archive.infolist():
   if not item.is_dir():assert (package/item.filename).read_bytes()==archive.read(item),item.filename
  if path.parent.name=='native116':assert not any(Path(n).name=='uImage' for n in archive.namelist())
 archives.append(path.name)
for path in [root/'README.md',*sorted((root/'docs').glob('*.md')),*sorted((root/'binaries').glob('*.md'))]:
 for target in re.findall(r'\]\(([^)]+)\)',path.read_text()):
  if '://' in target or target.startswith('#'):continue
  destination=(path.parent/target.split('#',1)[0]).resolve()
  assert destination.exists(),f'{path.name}: {target}'
mods={}
for variant in ['native116','koriki40']:
 base=root/'variants'/variant/'package/Roms/APPS/PowerVR/payload'
 for n in ['drm.ko','pvrsrvkm.ko']:
  sha=hashlib.sha256((base/'modules'/n).read_bytes()).hexdigest()
  if n in mods:assert mods[n]==sha,'Different GPU module between variants'
  mods[n]=sha
 with tarfile.open(base/'runtime.tar.gz') as archive:
  assert archive.getmember('libEGL.so').size>0
  assert archive.getmember('libsrv_um.so').size>0
assert hashlib.sha256((root/'sources/hdmi_compat/hdmi_compat.ko').read_bytes()).digest()==hashlib.sha256((root/'variants/native116/package/Roms/APPS/PowerVR/payload/modules/hdmi_compat.ko').read_bytes()).digest()
prebuilt=root/'binaries/native116'
if prebuilt.exists():
 payload=root/'variants/native116/package/Roms/APPS/PowerVR/payload'
 for f in (payload/'modules').glob('*.ko'):assert (prebuilt/'modules'/f.name).read_bytes()==f.read_bytes()
 with tarfile.open(payload/'runtime.tar.gz') as archive:
  entries=[m for m in archive if m.isfile()]
  assert {m.name for m in entries}=={f.name for f in (prebuilt/'runtime').iterdir() if f.is_file()}
  for m in entries:assert (prebuilt/'runtime'/m.name).read_bytes()==archive.extractfile(m).read()
 for item in json.loads((root/'binaries/ELF-MANIFEST.json').read_text())['files']:
  f=prebuilt/item['path'];assert hashlib.sha256(f.read_bytes()).hexdigest()==item['sha256']
print(json.dumps({'manifest_entries_checked':count,'releases':archives,'markdown_links':'OK','GPU_modules_identical':mods},ensure_ascii=False,indent=2))
