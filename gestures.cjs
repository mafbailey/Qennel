const fs=require('fs'),assert=require('node:assert/strict'),window=globalThis,els={}
const document={getElementById:id=>els[id]??={append(){},replaceChildren(){},style:{},value:'',selectedIndex:0},createElement:()=>({append(){}})}
const html=fs.readFileSync('Qennel.html','utf8')
eval(html.split('<script>')[1].split('</script>')[0]+'\n;('+function(){
 assert(!html.includes('id=compile'))
 assert(!html.includes('<small>02</small>patches'))
 const orig=gestureFile(gestureDefault)
 assert.equal(Buffer.from(orig).toString('base64'),gestureBase)
 for(const [lo,hi] of [[0,4],[4,12],[12,20]]){
  for(let i=lo;i<hi;i++)for(let j=i+1;j<hi;j++){
   const a=gestureDefault.slice()
   ;[a[i],a[j]]=[a[j],a[i]]
   if(lo===12&&a[i]!==a[j]&&!(i===13&&j===17)){assert.throws(()=>gestureFile(a));continue}
   const b=gestureFile(a),item=describePlugin('gestures.knl',b)
   assert.equal(item.name,'gestures')
   assert.equal(item.api,1)
   for(let k=0;k<20;k++)assert.equal(readWord(b,964+4*k),a[k])
   for(let k=0;k<b.length;k++)if((k<12||k>=16)&&(k<964||k>=1044))assert.equal(b[k],orig[k])
  }
 }
 for(const x of [[],null,[...gestureDefault,0],gestureDefault.map(n=>n===6?0:n),gestureDefault.map(n=>n===3?11:n)])assert.throws(()=>gestureFile(x))
 console.log('gesture maps, protected actions, original and generated KNL CRC OK')
}.toString()+')()')
;(() => {
const document={getElementById:id=>els[id]??={append(){},replaceChildren(){},style:{},value:'',selectedIndex:0},createElement:()=>({append(){},add(){},setAttribute(){}})}
const Option=function(){}
eval(html.split('<script>')[1].split('</script>')[0]+'\n;('+async function(){
 let saved
 window.webkit={messageHandlers:{midi:{postMessage:async arg=>{if(arg==='gestureMap')return saved||[];saved=arg.gestureMap.slice();return true}}}}
 setupGestures()
 const tick=()=>new Promise(r=>setImmediate(r))
 await tick()
 $('gestureOpen').onchange({target:{value:'plain'}})
 await tick()
 assert.equal($('gestureOpen').value,'plain')
 assert.equal(readWord(gestureFile(saved),964+13*4),1)
 setupGestures();await tick()
 assert.equal($('gestureOpen').value,'plain')
 $('gestureReset').onclick();await tick()
 assert.deepEqual(saved,gestureDefault)
 console.log('save, restore and reset OK')
}.toString()+')()')
})()

const ui82=require('fs').readFileSync('Qennel.html','utf8')
assert.doesNotMatch(ui82,/holdTiming|buildTiming|plugin controls|refreshTiming|setupTiming/)
assert.match(ui82,/id=gestureGrid/)
