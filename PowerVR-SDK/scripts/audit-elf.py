#!/usr/bin/env python3
"""Fail closed on wrong ELF architecture/ABI, missing SONAME closure or versions."""
from pathlib import Path
import argparse,subprocess,re,json,sys,hashlib
p=argparse.ArgumentParser();p.add_argument('files',nargs='+');p.add_argument('--lib',action='append',default=[]);p.add_argument('--output');p.add_argument('--vendor-manifest');a=p.parse_args()
vendor=json.loads(Path(a.vendor_manifest).read_text())['runtime_sha256'] if a.vendor_manifest else {}
dirs=[Path(x) for x in a.lib];errors=[];rows=[];warnings=[]
def read(path,flag):return subprocess.check_output(['readelf',flag,str(path)],text=True,stderr=subprocess.STDOUT,env={'LC_ALL':'C','PATH':'/usr/bin:/bin'})
def locate(name):
 for d in dirs:
  if (d/name).is_file():return d/name
 return None
queue=[Path(x) for x in a.files];seen=set()
while queue:
 f=queue.pop();key=str(f.resolve())
 if key in seen:continue
 seen.add(key)
 try:
  header=read(f,'-h');attrs=read(f,'-A');dyn=read(f,'-d');versions=read(f,'-V')
 except subprocess.CalledProcessError as e:errors.append(f'{f}: readelf failed {e.output}');continue
 if 'ELF32' not in header or not re.search(r'Machine:\s+ARM\b',header):errors.append(f'{f}: not ELF32 ARM')
 if 'little endian' not in header:errors.append(f'{f}: not little endian')
 trusted=vendor.get(f.name)==hashlib.sha256(f.read_bytes()).hexdigest()
 if 'Version5 EABI' not in header or ('hard-float ABI' not in header and not trusted):errors.append(f'{f}: not EABI5 hard-float')
 if 'Tag_ABI_VFP_args: VFP registers' not in attrs:errors.append(f'{f}: VFP argument ABI not declared')
 needed=re.findall(r'\(NEEDED\).*?\[(.*?)\]',dyn)
 item={'file':str(f),'needed':needed,'requirements':[]}
 if re.search(r'\((?:RPATH|RUNPATH)\)',dyn):
  (warnings if trusted else errors).append(f'{f}: '+('unchanged vendor RPATH/RUNPATH recorded' if trusted else 'embedded RPATH/RUNPATH is forbidden'))
 for n in needed:
  if '/' in n:errors.append(f'{f}: pathname in DT_NEEDED {n}')
  dep=locate(n)
  if dep is None:errors.append(f'{f}: missing {n}')
  else:queue.append(dep)
 # Check each version against the actual selected provider, not only a maximum.
 provider=None;in_needs=False
 for line in versions.splitlines():
  if 'Version needs section' in line:in_needs=True
  if not in_needs:continue
  m=re.search(r'File: (\S+)',line)
  if m:provider=m.group(1)
  m=re.search(r'Name: ((?:GLIBC|GLIBCXX|CXXABI|GCC|ALSA)_[\w.]+)',line)
  if m and provider:
   version=m.group(1);dep=locate(provider);item['requirements'].append({'provider':provider,'version':version})
   if dep:
    exported=read(dep,'-V').split('Version needs section')[0]
    if not re.search(r'Name: '+re.escape(version)+r'(?:\s|$)',exported):errors.append(f'{f}: {provider} does not define {version}')
 rows.append(item)
result={'ok':not errors,'components':rows,'errors':errors,'warnings':warnings}
if a.output:Path(a.output).write_text(json.dumps(result,indent=2)+'\n')
print(json.dumps({'ok':not errors,'elf_count':len(rows),'errors':errors},indent=2))
sys.exit(bool(errors))
