from pathlib import Path
import struct,zlib
import sys
root=Path('/mnt/d/Temp/RG35XX/Out/Jazz2-PowerVR')
name=sys.argv[1] if len(sys.argv)>1 else 'frame.rgba'
src=root/name
w,h=map(int,Path(str(src)+'.size').read_text().split()) if Path(str(src)+'.size').exists() else (640,480)
pixels=src.read_bytes()
assert len(pixels)==w*h*4
raw=bytearray()
for y in range(h):
    raw.append(0)
    row=pixels[(h-1-y)*w*4:(h-y)*w*4]
    for x in range(w): raw.extend(row[x*4:x*4+3])
def chunk(kind,data):
    return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b'')
(root/('PowerVR-gameplay-'+str(w)+'.png')).write_bytes(png)
