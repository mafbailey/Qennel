const fs=require('fs'),assert=require('node:assert/strict'),window=globalThis,els={}
const document={getElementById:id=>els[id]??={append(){},replaceChildren(){},style:{},value:'',selectedIndex:0},createElement:()=>({append(){}})}
const html=fs.readFileSync('Qennel.html','utf8')
eval(html.split('<script>')[1].split('</script>')[0]+'\n;('+function(){
 assert(validHolds(holdDefaults))
 for(const v of [[400,1500,1800],[1000,2500,3500],[4900,5000,8000]])assert(validHolds(v))
 for(const v of [[400,1000,3000],[2000,2000,3000],[300,2000,3000],[1000,2000,2001],[1000,2000,9000],[],null,[500.1,2000,3000]])assert(!validHolds(v))
 assert.throws(()=>timingQueue([],holdDefaults,[]))
 if(process.env.QENNEL_KNL_FIXTURES){
  const files=holdNames.map(n=>fs.readFileSync(process.env.QENNEL_KNL_FIXTURES+'/'+n+'.knl').toString('base64'))
  const existing=[{name:'gestures'}]
  const batch=timingQueue(files,holdDefaults,existing)
  assert.deepEqual(batch.map(p=>p.name),['gestures',...holdNames])
  assert.throws(()=>timingQueue(files,holdDefaults,batch))
  assert.throws(()=>timingQueue([...files].reverse(),holdDefaults,existing))
  assert.throws(()=>timingQueue([...files.slice(0,2),'AA=='],holdDefaults,existing))
  assert.equal(existing.length,1)
 }
 console.log('timing bounds and queue OK')
}.toString()+')()')
