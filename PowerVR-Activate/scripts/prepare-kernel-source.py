#!/usr/bin/env python3
"""Fetch the exact kernel work tree; never write into the repository."""
import hashlib,json,sys,tarfile,urllib.request
from pathlib import Path
root=Path(__file__).resolve().parents[1]
work=Path(sys.argv[1]).expanduser().resolve();work.mkdir(parents=True,exist_ok=True)
meta=json.loads((root/'metadata/kernel-source.json').read_text())
archive=work/'kernel-source.tar.gz'
if not archive.exists():
 url='https://codeload.github.com/rg35xx-cfw/s500_kernel/tar.gz/'+meta['sha']
 print('Downloading pinned source:',meta['sha'],flush=True)
 with urllib.request.urlopen(url,timeout=60) as response,archive.open('wb') as output:
  while True:
   block=response.read(1048576)
   if not block:break
   output.write(block)
actual=hashlib.sha256(archive.read_bytes()).hexdigest()
if actual!=meta['pinned_archive_sha256']:raise SystemExit('Kernel archive SHA256 mismatch')
source=work/('s500_kernel-'+meta['sha'])
marker=source/'.powervr-source-commit'
if source.exists():
 if not marker.exists() or marker.read_text().strip()!=meta['sha']:raise SystemExit('Existing source tree is not the expected prepared work copy')
else:
 with tarfile.open(archive) as tf:tf.extractall(work,filter='data')
 marker.write_text(meta['sha']+'\n')
print(source)
