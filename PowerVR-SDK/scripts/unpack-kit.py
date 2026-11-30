#!/usr/bin/env python3
from pathlib import Path
import sys,json,hashlib,zipfile
repo=Path(__file__).resolve().parents[1];meta=json.loads((repo/'kits/archive.json').read_text())
dest=Path(sys.argv[1]).expanduser().resolve() if len(sys.argv)>1 else Path.home()/'RG35XX/SDKs'
dest.mkdir(parents=True,exist_ok=True);archive=dest/meta['filename']
with archive.open('wb') as out:
 for line in (repo/'kits/SHA256SUMS').read_text().splitlines():
  sha,name=line.split('  ',1);p=repo/'kits'/name
  if hashlib.sha256(p.read_bytes()).hexdigest()!=sha:raise SystemExit('Bad part: '+name)
  with p.open('rb') as f:
   while b:=f.read(1024*1024):out.write(b)
if hashlib.sha256(archive.read_bytes()).hexdigest()!=meta['sha256']:raise SystemExit('Archive hash mismatch')
with zipfile.ZipFile(archive) as z:
 if any(Path(n).is_absolute() or '..' in Path(n).parts for n in z.namelist()):raise SystemExit('Unsafe archive path')
 z.extractall(dest)
print(dest/'PowerVR-SDK')
