const fs=require('fs'),assert=require('node:assert/strict'),window=globalThis,els={}
const document={getElementById:id=>els[id]??={append(){},replaceChildren(){},style:{},value:'',selectedIndex:0},createElement:()=>({append(){}})}
const html=fs.readFileSync('Qennel.html','utf8')
eval(html.split('<script>')[1].split('</script>')[0]+'\n;('+function(){
 function decode(w){
  const b=w.bytes,out=[]
  const u16=i=>b[i]|b[i+1]<<8
  for(let i=0;i<b.length;){
   const n=u16(i),c=u16(i+2),start=out.length
   assert(n>0&&n<=32768);i+=4
   if(!c){out.push(...b.slice(i,i+n));i+=n;continue}
   const end=i+c
   function length(n){if(n===15){let x;do{assert(i<end);n+=x=b[i++]}while(x===255)}return n}
   while(i<end){
    const t=b[i++],lit=length(t>>4)
    out.push(...b.slice(i,i+lit));i+=lit
    if(i===end)break
    const d=u16(i);i+=2;assert(d&&d<=out.length-start)
    for(let k=length(t&15)+4;k;k--)out.push(out[out.length-d])
   }
   assert.equal(i,end);assert.equal(out.length-start,n)
  }
  return Uint8Array.from(out)
 }
 let seed=42
 for(const n of [0,1,15,16,19,64,255,270,32767,32768,32769,65536,100017]){
  for(const mode of [0,1,2,3]){
   const data=Uint8Array.from({length:n},(_,i)=>mode===0?0:mode===1?i%23:mode===2&&i>=32768?1:(seed=Math.imul(seed,1664525)+1013904223)>>>24)
   const begin=[...word(n),...word(crc32(data)),...encoder.encode('plugins/a.knl'),0]
   assert.equal(wireFile(data,begin,false).bytes,data)
   const wire=wireFile(data,begin,true)
   if(wire.lz4){
    assert(wire.bytes.length+4<n)
    assert.deepEqual(wire.begin,[...word(n|0x80000000),...begin.slice(4),...word(wire.bytes.length)])
    assert.deepEqual(decode(wire),data)
   }else assert.equal(wire.begin,begin)
  }
 }
 assert(!wireFile(new Uint8Array(300),new Array(76).fill(0),true).lz4)
 assert.equal(wireFile(new Uint8Array(65536),[...word(65536),...word(0),0],true).lz4,true)
 console.log('LZ4 round trips, capability fallback, BEGIN and block boundaries OK')
}.toString()+')()')
