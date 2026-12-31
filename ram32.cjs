const assert=require('node:assert/strict'),fs=require('node:fs'),window=globalThis,els={}
const element=()=>({value:"",selectedIndex:0,children:[],style:{setProperty(k,v){this[k]=v}},dataset:{},append(...nodes){this.children.push(...nodes)},prepend(){},replaceChildren(){this.children=[]},setAttribute(k,v){this[k]=v},showModal(){this.open=true},close(){this.open=false}})
const document={getElementById:id=>els[id]??=element(),createElement:element}
const script=fs.readFileSync('Qennel.html','utf8').split('<script>')[1].split('</script>')[0]
eval(script+'\n;('+async function(){
 assert.deepEqual(memoryPools('core 1'),[])
 assert.deepEqual(memoryPools('memory arena a FF decl 0 0 cold 1 0'),[{name:'arena',used:10,total:255}])
 assert.equal(memoryPools('memory arena 0 10 decl 4 8 cold a b').length,3)
 inventory=sample()
 assert.equal(pluginFiles([...inventory.rows,...inventory.rows]).length,pluginFiles(inventory.rows).length)
 showMemory()

 offline=false
 inventory.space=null
 for(const [used,total,pc] of [[3473376,3637248,55.2],[3473376,4669440,55.2],[3477248,4669440,55.3],[0,1048576,0],[6291456,6291456,100]]){
 inventory={...inventory,pools:[{name:'arena',used,total},{name:'cold',used:1,total:2}]}
 drawStorage(false)
 assert.equal($('ramPercent').textContent,pc+'%')
 assert.equal(+$('ramPeek').style['--used'].slice(0,-1).split(' ').map(Number)[0].toFixed(1),pc)
 assert.match($('ramPeek').title,/6 mb/)
 const rows=$('memoryPools').children
 assert.equal(rows[0].children[2].textContent,pc+'%')
 assert.equal(rows[1].children[3].children[0].style.width,'50%')
 assert(rows[2].textContent.includes(memorySize(total-used)+' free now'))
 }
 offline=true
 drawStorage(false)
 assert.equal($('ramPeek').style['--used'],'0%')
 console.log('RAM OK')
}.toString()+')()')
