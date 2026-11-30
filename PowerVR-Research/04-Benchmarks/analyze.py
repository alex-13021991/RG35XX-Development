from pathlib import Path
import re,csv,json,statistics
root=Path(__file__).parent
rows=[];case={};cores={}
for line in (root/'suite-final.log').read_text().splitlines():
 if line.startswith('CASE '):case=dict(re.findall(r'(\w+)=([^ ]+)',line));cores={}
 if line.startswith('CPU '):
  d=dict(re.findall(r'(\w+)=([^ ]+)',line));cores['cpu'+d['core']+'_busy_pct']=float(d['busy_pct'])
 if line.startswith('RESULT '):
  row={**case,**dict(re.findall(r'(\w+)=([^ ]+)',line)),**cores}
  rows.append(row)
 if line.startswith('DISPLAY ') and rows:rows[-1].update(dict(re.findall(r'(\w+)=([^ ]+)',line)))
(root/'results.json').write_text(json.dumps(rows,indent=2)+'\n')
keys=list(dict.fromkeys(k for r in rows for k in r))
with (root/'results.csv').open('w',newline='') as f:
 c=csv.DictWriter(f,keys);c.writeheader();c.writerows(rows)
for backend in ['FLIP','BLIT','FRONT','LINUXFB']:
 for count in ['100','1000']:
  a=[r for r in rows if r['backend']==backend and r['mode']=='window' and r['sprites']==count and r['interval']=='0']
  print(backend,count,'max_fps',round(statistics.mean(float(r['render_fps']) for r in a),2),'rss_kib',max(int(r['maxrss_kib']) for r in a))
for mode in ['cpu','offscreen','readback']:
 for r in rows:
  if r['mode']==mode: print(mode,r['sprites'],r['render_fps'],'read_ms',r['read_ms'],'present_ms',r['present_ms'])
for name in ['dmesg-before.txt','dmesg-after.txt']:
 s=(root/name).read_text();u=[l for l in s.splitlines() if re.search('underflow|oops|bug:|unable to',l,re.I)]
 print(name,'matches',len(u));print('\n'.join(u[-8:]))
print('Cases',len(rows))
