#!/usr/bin/env python3
from pathlib import Path
import subprocess,re,json,hashlib,struct,collections,os,urllib.request
p=Path(__file__).resolve().parents[1];b=p/'binaries';base=b/'native116'
work=Path(os.environ.get('POWERVR_AUDIT_WORK',str(Path.home()/'RG35XX/Work/PowerVR-binary-audit')))
refmeta=json.loads((p/'metadata/binary-reference-source.json').read_text())
repo=refmeta['repository'];commit=refmeta['commit'];blobs={n:x['git_blob'] for n,x in refmeta['files'].items()}
for name,expected in refmeta['files'].items():
 target=work/'drivers'/name
 if not target.exists():
  target.parent.mkdir(parents=True,exist_ok=True)
  url=repo.replace('https://github.com/','https://raw.githubusercontent.com/')+'/'+commit+'/'+name
  with urllib.request.urlopen(url,timeout=30) as response:target.write_bytes(response.read())
 data=target.read_bytes()
 assert hashlib.sha256(data).hexdigest()==expected['sha256'],'Reference SHA256 mismatch: '+name

def sha(d):return hashlib.sha256(d).hexdigest()
def run(*args):return subprocess.run(args,stdout=subprocess.PIPE,stderr=subprocess.PIPE,env={'LC_ALL':'C'}).stdout.decode('utf8','backslashreplace')
def sections(f):
 d=f.read_bytes();h=struct.unpack_from('<16sHHIIIIIHHHHHH',d);assert d[:6]==b'\x7fELF\x01\x01'
 out={};table=[struct.unpack_from('<IIIIIIIIII',d,h[6]+i*h[11]) for i in range(h[12])];s=table[h[13]];names=d[s[4]:s[4]+s[5]]
 for v in table:
  n=names[v[0]:].split(b'\0',1)[0].decode();out[n]={'type':v[1],'flags':v[2],'address':v[3],'size':v[5],'align':v[8],'data':d[v[4]:v[4]+v[5]] if v[1]!=8 else b''}
 return out
def loaded(s):return {n:{k:v for k,v in x.items() if k!='data'}|{'data_sha256':sha(x['data'])} for n,x in s.items() if x['flags']&2}
def comments(f):
 t=run('readelf','-p','.comment',str(f));return sorted(set(re.findall(r'GCC:[^\n]+|clang version[^\n]+',t)))
manifest={'schema':1,'date':'2026-11-29','method':'ELF .comment, DW_AT_producer, embedded GNU CC banner; optional exact SHF_ALLOC comparison to upstream reference','readelf':run('readelf','--version').splitlines()[0],'files':[]};raw=[];grouped={}
for f in sorted(base.rglob('*')):
 if not f.is_file():continue
 data=f.read_bytes();digest=sha(data);name=f.relative_to(base).as_posix()
 if digest in grouped:
  item=json.loads(json.dumps(grouped[digest]));item['path']=name;manifest['files'].append(item);continue
 sec=sections(f);header=run('readelf','-h',str(f));program=run('readelf','-l',str(f));attr=run('readelf','-A',str(f));dynamic=run('readelf','-d',str(f));notes=run('readelf','-n',str(f));versions=run('readelf','-V',str(f));comment=run('readelf','-p','.comment',str(f));modinfo=run('readelf','-p','.modinfo',str(f));strings=run('strings',str(f));compiler=comments(f)
 banners=sorted(set(x for x in strings.splitlines() if 'Compiled by GNU CC version' in x));producers=[]
 if '.debug_info' in sec:producers=sorted(set(re.findall(r'DW_AT_producer[^\n]+',run('readelf','--debug-dump=info',str(f)))))
 item={'path':name,'size':len(data),'sha256':digest,'build_id':re.findall(r'Build ID: (\S+)',notes),'interpreter':re.findall(r'Requesting program interpreter: ([^]]+)',program),'rpath':re.findall(r'Library rpath: \[([^]]+)\]',dynamic),'runpath':re.findall(r'Library runpath: \[([^]]+)\]',dynamic),'soname':re.findall(r'Library soname: \[([^]]+)\]',dynamic),'needed':re.findall(r'Shared library: \[([^]]+)\]',dynamic),'compiler_comment':compiler,'compiler_banner':banners,'dwarf_producers':producers,'compiler_confidence':'direct ELF evidence' if compiler or banners or producers else 'unknown: no direct compiler identification in supplied ELF','abi_header':[x.strip() for x in header.splitlines() if any(k in x for k in ['Class:','Data:','Type:','Machine:','Flags:'])],'arm_attributes':[x.strip() for x in attr.splitlines() if 'Tag_' in x],'module_info':[x.split(']',1)[-1].strip() for x in modinfo.splitlines() if ']' in x],'version_banners':[x for x in strings.splitlines() if any(k in x for k in ['GNU C Library (','ld.so (Buildroot)','OpenGL ES 2.0 build','SGX_DDK_'])]}
 ref=work/'drivers/v2'/f.name
 if not ref.exists() and (work/'extra'/f.name).exists():ref=work/'extra'/f.name
 if ref.is_file() and ref.read_bytes()[:4]==b'\x7fELF':
  refs=sections(ref);path='v2/'+f.name;rawref=ref.read_bytes();upstream_blob=hashlib.sha1(b'blob '+str(len(rawref)).encode()+b'\0'+rawref).hexdigest();assert blobs[path]==upstream_blob
  refcomments=comments(ref);identical=loaded(sec)==loaded(refs)
  item['upstream_reference']={'repository':repo,'commit':commit,'path':path,'git_blob':upstream_blob,'sha256':sha(rawref),'compiler_comment':refcomments,'all_SHF_ALLOC_sections_identical':identical,'text_identical':sec.get('.text',{}).get('data')==refs.get('.text',{}).get('data'),'differing_allocated_sections':sorted(n for n in set(loaded(sec))|set(loaded(refs)) if loaded(sec).get(n)!=loaded(refs).get(n))}
  if not compiler and not banners and sec.get('.text',{}).get('data')==refs.get('.text',{}).get('data') and refcomments:item['compiler_confidence']='indirect: exact .text match to upstream ELF with compiler comment; other allocated sections differ, so full linked image is not identical'
  raw.append('REFERENCE '+path+'\n'+run('readelf','-p','.comment',str(ref))+'\nSHF_ALLOC exact match: '+str(identical))
 raw.append('\n===== '+name+' SHA256 '+digest+' =====\n'+header+program+attr+dynamic+notes+versions+comment+modinfo+'\nEmbedded compiler banner:\n'+'\n'.join(banners)+'\nDWARF producers:\n'+'\n'.join(producers))
 manifest['files'].append(item);grouped[digest]=item
(b/'ELF-MANIFEST.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n');(b/'ELF-REPORTS.txt').write_text('\n'.join(raw))
rows=[]
for digest,item in grouped.items():
 names=[x['path'] for x in manifest['files'] if x['sha256']==digest]
 direct=item['compiler_comment']+item['compiler_banner']
 if direct:desc='<br>'.join(direct);basis='Прямые строки ELF/баннер'
 elif item.get('upstream_reference',{}).get('text_identical') and item['upstream_reference']['compiler_comment']:
  desc='В эталоне: '+'<br>'.join(item['upstream_reference']['compiler_comment']);basis='Косвенно: .text совпала; загружаемый образ целиком отличается; прямой строки в поставляемом ELF нет'
 else:desc='Не определён';basis='В ELF нет подтверждающей строки; версии GCC_* не считаются версией компилятора'
 rows.append('| '+'<br>'.join('`'+n+'`' for n in names)+' | '+desc+' | '+basis+' |')
(b/'COMPILERS.md').write_text('''# Компиляторы: что удалось установить по самим файлам

Проверен каждый готовый ELF; одинаковые побайтовые копии сведены в одну строку. Исходные строки, producer/флаги, Build ID, ABI и зависимости — в [ELF-MANIFEST.json](ELF-MANIFEST.json), полный вывод readelf — в [ELF-REPORTS.txt](ELF-REPORTS.txt).

**Прямое свидетельство:** `.comment` с GCC или встроенный баннер `Compiled by GNU CC version`. `.comment` может содержать данные нескольких объектных файлов; это не гарантия, что каждая строка кода собрана ровно одним компилятором. `DW_AT_producer`, где сохранился, дополнительно содержит настройки компиляции.

**Косвенное свидетельство:** в части PowerVR ELF комментарий удалён, но машинный раздел `.text` побайтово совпал с исходным файлом Cubieboard6, где GCC указан. Полный загружаемый образ SHF_ALLOC не совпал; различающиеся секции перечислены в JSON. Это свидетельство происхождения машинного кода, а не прямое указание компилятора всех частей поставляемого ELF и не доказательство полной идентичности сборок. В таблице GCC таких файлов явно помечен как версия **эталона**.

**Не определён:** если прямых данных и подходящего совпадения нет, версия не угадывается. `GCC_3.5`, `GCC_7.0.0` и подобные имена — версии экспортируемого ABI, не указание, каким GCC собран файл. Аналогично `GLIBC_2.4` не означает glibc 2.4.

| Файлы с одинаковыми байтами | Найденный компилятор | Основание |
|---|---|---|
'''+ '\n'.join(rows)+'\n\nИсходные эталоны для косвенного сопоставления: [Cubieboard6 GPU drivers]('+repo+'/tree/'+commit+'), commit `'+commit+'`. Для каждого совпадения JSON содержит путь, Git blob SHA1 и SHA256 эталона. В отличие от runtime, эталонные ELF повторно в эту папку не добавлялись.\n')
print('ELF files',len(manifest['files']),'unique',len(grouped));print('direct',sum(bool(x['compiler_comment'] or x['compiler_banner']) for x in grouped.values()),'indirect',sum(x['compiler_confidence'].startswith('indirect') for x in grouped.values()))
