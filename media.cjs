const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict')
const byId={},events={},window={addEventListener:(name,fn)=>events[name]=fn}
class Element{
 children=[];dataset={};style={};classList={toggle(){}}
 set id(id){byId[id]=this}
 append(child){this.children.push(child)}
 replaceChildren(){this.children=[]}
 setAttribute(){}
 getContext(){return {fillRect(){}}}
 querySelectorAll(){return []}
 querySelector(){return null}
 get clientWidth(){return 100}
}
const $=id=>byId[id]??=new Element()
const context={window,document:{createElement:()=>new Element(),querySelector:()=>null},$,mock:true,inventory:null,matchMedia:()=>({addEventListener(){}}),getComputedStyle:()=>({color:'black'}),setInterval(){},bridge(){throw Error('demo hit native bridge')},confirmAction:async()=>true}
vm.runInNewContext(fs.readFileSync('media.js','utf8'),context)
const flatten=e=>[e,...e.children.flatMap(flatten)]
const find=(name,c)=>flatten($(name)).filter(e=>e.className===c)
async function test(){
 window.diskTab('tape')
 assert.equal(find('tape','dmLane').length,4)
 assert.equal(find('tape','dmClip').length,19)
 find('tape','dmClip')[1].onclick({stopPropagation(){}})
 assert.equal($('dmClock').textContent,'0:09 / 1:00')
 window.diskTab('library')
 assert.equal(find('library','dmEntry').length,5)
 await flatten($('library')).find(e=>e.textContent==='delete…').onclick()
 assert.equal(find('library','dmEntry').length,4)
 flatten($('library')).find(e=>e.textContent==='loops  3').onclick()
 assert.equal(find('library','dmEntry').length,3)
 window.diskTab('plugins')
 assert.equal(window.diskActive(),'')
 console.log('Tape and library demo OK')
}
test().catch(e=>{console.error(e);process.exitCode=1})
