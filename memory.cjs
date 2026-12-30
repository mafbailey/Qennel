const assert=require('node:assert/strict'),fs=require('node:fs'),window=globalThis,els={}
const element=()=>({value:"",selectedIndex:0,children:[],style:{},dataset:{},append(...nodes){this.children.push(...nodes)},prepend(){},replaceChildren(){this.children=[]},setAttribute(k,v){this[k]=v},showModal(){this.open=true},close(){this.open=false}})
const document={getElementById:id=>els[id]??=element(),createElement:element}
const script=fs.readFileSync('Qennel.html','utf8').split('<script>')[1].split('</script>')[0]
eval(script+'\n;('+async function(){
 assert.deepEqual(memoryPools('core 1'),[])
 assert.deepEqual(memoryPools('memory arena a FF decl 0 0 cold 1 0'),[{name:'arena',used:10,total:255}])
 assert.equal(memoryPools('memory arena 0 10 decl 4 8 cold a b').length,3)
 assert.equal(screenInfo([]),null)
 const cost=Array(11).fill('').concat('00000020 00000100 l')
 assert.deepEqual(screenInfo(cost),{svg:32,cost:256,mode:'lazy'})
 const prev={rows:[cost],off:[],core:'same'}
 const changed={...prev,rows:[cost.slice(0,11).concat('00000020 00000200 l')]}
 assert.equal(pluginDifference(prev,changed),'')
 changed.rows[0][7]='ab'
 assert(pluginDifference(prev,changed))
 assert.equal(ramChange([{name:'arena',used:3072,total:4096}],[{name:'arena',used:1024,total:2048}]),'plugin ram −2 kb · reserved −2 kb')
 inventory=sample()
 assert.equal(pluginFiles([...inventory.rows,...inventory.rows]).length,pluginFiles(inventory.rows).length)
 showMemory()
 assert($('fileRows').children.length>0)
 const files=pluginFiles(inventory.rows)
 assert.equal($('fileRows').children.length,files.length)
 assert.equal(files[0].r[1],'qatsi')
 const filter=$('fileGroups').children[0]
 filter.onclick()
 assert.equal($('fileRows').children.length,files.filter(f=>f.group===filter.dataset.group).length)
 filter.onclick()
 assert.equal($('fileRows').children.length,files.length)
 let row
 showItem=r=>row=r
 $('fileRows').children[0].children[1].onclick()
 assert.equal(row,files[0].r)

 const known=Object.entries(memoryIndex)[0], [len,crc]=known[0].split('-')
 assert.deepEqual(estimatedLoad({6:len,7:Number(crc).toString(16)}),{rough:false,bytes:known[1]})
 assert(estimatedLoad({6:42,7:'0'}).rough)
 mock=true
 showMemory()
 const master=$('memoryAll'),disable=$('memoryDisable')
 assert(disable.disabled)
 const check=$('fileRows').children[0].children[0]
 check.checked=true;check.onchange()
 assert(master.indeterminate&&!disable.disabled)
 assert.match($('memoryEstimate').textContent,/1 selected/)
 const synth=[...$('fileGroups').children].find(b=>b.dataset.group===1)
 synth.onclick()
 assert.match($('memoryDetail').textContent,/1 outside filter/)
 master.checked=true;master.onchange()
 assert(master.checked)
 const targets=files.filter(f=>f.group===1||f.r[1]==='qatsi').map(f=>f.r[1])
 assert($('memoryEstimate').textContent.startsWith(targets.length+' selected'))
 $('memoryClear').onclick()
 assert(disable.disabled&&!master.checked)
 master.checked=true;master.onchange()
 confirmAction=async()=>false
 disable.onclick()
 await new Promise(setImmediate)
 assert.deepEqual(inventory.off,['keyvel'])
 assert($('fileRows').children.length>0)
 confirmAction=async()=>true
 disable.onclick()
 await new Promise(setImmediate)

 assert.deepEqual(inventory.off,['keyvel',...targets.filter(n=>n!=='qatsi')])
 assert(!memoryEligible(files[0].r,{rows:inventory.rows,off:null}))
 assert(inventory.rows.filter(r=>r[8]==='off').every(r=>!memoryEligible(r,inventory)))
 $('sortGraphics').onclick()
 assert.equal($('sortGraphics').textContent,'graphics ↓')
 $('sortRam').onclick()
 assert.equal($('sortRam').textContent,'ram ↓')
 console.log('memory OK')
}.toString()+')()')
