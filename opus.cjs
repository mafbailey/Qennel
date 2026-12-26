const assert=require('node:assert/strict'),vm=require('node:vm'),fs=require('node:fs')
const app=fs.readFileSync('Qennel.html','utf8')
const sent=[]
const context={mock:false,selected:new Set(),plugin:null,requireThat(ok,message){if(!ok)throw Error(message)},msg(){},bridge:o=>sent.push(o),btoa}
const send=vm.runInNewContext(app.slice(app.indexOf('async function sendOpMod'),app.indexOf('function choose(files'))+';sendOpMod',context)
const f={name:'circles.opmod',size:4,arrayBuffer:()=>new Uint8Array([79,80,77,68]).buffer}
;(async()=>{
 await assert.rejects(send([f,{...f,name:'foo.knl'}]),/separately/)
 await assert.rejects(send([f],{}),/queue/)
 context.mock=true
 await assert.rejects(send([f]),/demo/)
 context.mock=false
 assert.equal(sent.length,0)
 await send([f])
 assert.equal(sent[0].opmods[0].data,'T1BNRA==')
 console.log('Opus routing, KNL isolation and demo guard OK')
})()
