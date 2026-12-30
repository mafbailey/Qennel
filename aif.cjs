const fs=require('fs'),window=globalThis,els={},document={createElement:()=>({append(){}}),getElementById:id=>els[id]??={append(){},replaceChildren(){},value:'',selectedIndex:0,showModal(){queueMicrotask(()=>{this.returnValue=globalThis.cancel?'no':'yes';this.onclose()})}}}
const html=fs.readFileSync('Qennel.html','utf8')
const assert=require('assert')
eval(html.split('<script>')[1].split('</script>')[0].replace('setTimeout(resolve, ms)','setTimeout(resolve, 0)')+'\n;('+ (async()=>{
const bank=require('./presets.json').concat(require('./shanti.json'))
for(const p of bank){
 const raw=Buffer.from(p.data,'base64')
 const r=importAif(p.name+'.aif',raw)
 assert.equal(r.path,presetFile(p).path)
 assert.equal(r.raw,raw)
}
console.log('528 imported presets matched')
const raw=Buffer.from(bank[0].data,'base64')
assert.throws(()=>importAif('audio.aif',Buffer.alloc(50)))
assert.throws(()=>importAif('short.aif',raw.subarray(0,45)))
const pcm=Buffer.from(raw);pcm.write('junk',pcm.indexOf('APPL'))
assert.throws(()=>importAif('audio.aif',pcm),/metadata/)
assert.throws(()=>importAif('voice.aif',Buffer.from(soundRow(makeSound('sampler','voice')).data,'base64')),/sample/)
const patch=makeSound('drum','kit')
patch.drum_version=1;delete patch.synth_version
const audio=Buffer.concat([Buffer.from(soundRow(patch).data,'base64'),Buffer.alloc(64)])
audio.writeUInt32BE(audio.length-8,4);audio.writeUInt32BE(72,audio.indexOf('SSND')+4)
const kit=importAif('kit.AIF',audio)
assert.equal(kit.path,'presets/drum/drum/kit.aif')
const files=process.env.AIF_TEST_DIR
if(files){
 const items=fs.readdirSync(files).filter(isAif)
 assert.equal(items.length,10)
 for(const name of items){
  const r=importAif(name,fs.readFileSync(files+'/'+name))
  assert.equal(r.path,'presets/synth/carlton/'+name)
 }
 console.log('10 Carlton presets matched')
}
let opened
tab=(id,reason)=>{opened=[id,reason];$('presets').hidden=false}
$('presets').hidden=true
queueAif([{name:'kit.aif',bytes:audio}])
assert.deepEqual(opened,['presets','import'])
assert(await queueFinderPlugin('sound.aif',bank[0].data))
assert.equal(importsAif.length,2)
importsAif.pop()
assert.throws(()=>queueAif([{name:'dup.aif',bytes:audio}]),/already queued/)
assert.equal(importsAif.length,1)
const synth=importAif('test.aif',raw)
let sentFiles=[],received=[],review
scan=async()=>({rows:[],off:[]})
confirmAction=async(t,p)=>{review=p;return true}
ask=async(cmd,payload=[])=>{
 const ok=(...data)=>({code:0,data:Uint8Array.from(data)})
 if(cmd===1)return ok(...word(1),35,0)
 if(cmd===14){
  if(payload[0]===2)return ok(...word(9),0,2,1,2)
  return ok(...word(1),0,...encoder.encode(payload[0]===1?'drum\tkit\tk\n':''))
 }
 if(cmd===6)return ok()
 if(cmd===2){received=[];return ok()}
 if(cmd===3){received.push(...payload.slice(4));return ok(...word(received.length))}
 if(cmd===4){sentFiles.push(Buffer.from(received));return ok()}
 if(cmd===13)return ok(...word(9))
 throw Error('unexpected MIDI command '+cmd)
}
await sendPresets([synth,kit],()=>true)
assert.match(review,/replace · presets\/drum\/drum\/kit.aif/)
assert.deepEqual(sentFiles,[raw,audio])
assert(presetSnapshot.lookup({folder:synth.engine,name:synth.name}))
console.log('AIF import guards, mixed transfers and replacements OK')
}).toString()+')()').catch(e=>{console.error(e);process.exitCode=1})
