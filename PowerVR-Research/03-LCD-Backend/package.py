from pathlib import Path
import shutil,subprocess,re,os
root=Path(__file__).resolve().parent
w=Path(os.environ.get('PVR_LCD_WORK',str(root/'work')))
dst=w/'package'
runtime=Path(os.environ.get('PVR_RUNTIME',str(root/'runtime')))
for p in runtime.iterdir():
 if p.is_file() and 'DRIWSEGL' not in p.name: shutil.copy2(p,dst/'lib'/p.name)
queue=[dst/'lcd-bench',dst/'fbstate']
seen=set()
while queue:
 p=queue.pop()
 for n in re.findall(r'\(NEEDED\).*?\[(.*?)\]',subprocess.check_output(['readelf','-d',str(p)],text=True)):
  if '/' in n: raise RuntimeError('Absolute DT_NEEDED: '+n)
  if n in seen:continue
  seen.add(n)
  t=dst/'lib'/n
  if not t.exists():
   s=Path(os.environ.get('PVR_SYSROOT',str(root/'sysroot')))/'usr/lib/arm-linux-gnueabihf'/n
   shutil.copy2(s,t)
  queue.append(t)
for p in (dst/'lib').iterdir():p.chmod(0o755)
for name in ['run-device.sh','suite-device.sh']:
 shutil.copy2(root/name,dst/name)
print('Built',dst)
