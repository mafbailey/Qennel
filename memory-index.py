"""Refresh Qennel's anonymous KNL size index from local plugin folders."""
import json, pathlib, sys, struct, zlib, statistics
html=pathlib.Path('Qennel.html')
data=html.read_text()
start=data.index('const memoryIndex=')+len('const memoryIndex=')
end=data.index('\n',start)
index=json.loads(data[start:end])
prefix='const poolIndex='
pos=data.index(prefix)+len(prefix)
stop=data.index('\n',pos)
pools=json.loads(data[pos:stop])
for folder in sys.argv[1:]:
 for path in pathlib.Path(folder).rglob('*.knl'):
  if not path.is_file():continue
  raw=path.read_bytes()
  i=raw.find(b'KNPL')
  if i<0 or i+144>len(raw): continue
  version,header,size,crc=struct.unpack_from('<HHII',raw,i+4)
  if version!=1 or header<144 or size!=len(raw) or zlib.crc32(raw[:i+12]+bytes(4)+raw[i+16:])!=crc: continue
  bss,length=struct.unpack_from('<II',raw,i+76)
  if 0<bss+length<=16777216:index[f'{size}-{crc}']=bss+length
  pools[f'{size}-{crc}']='cold' if struct.unpack_from('<I',raw,i+36)[0]&4096 else 'main'
html.write_text(data[:pos]+json.dumps(pools,sort_keys=True,separators=(',',':'))+data[stop:start]+json.dumps(index,sort_keys=True,separators=(',',':'))+data[end:])
print(len(index),'images, median load/file ratio',statistics.median(v/int(k.split('-')[0]) for k,v in index.items()))
