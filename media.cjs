const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict')
const byId={},events={},window={removeEventListener(name){delete events[name]},addEventListener:(name,fn)=>events[name]=fn}
class Element{
 children=[];dataset={};style={};classList={toggle(){},contains(){return false}}
 set id(id){byId[id]=this}
 append(child){child.parentElement=this;this.children.push(child)}
 replaceChildren(){this.children=[]}
 setAttribute(){}
 getContext(){return {scale(){},fillRect(){},beginPath(){},moveTo(){},lineTo(){},stroke(){},arc(){},fill(){}}}
 get clientHeight(){return 70}
 querySelectorAll(){return []}
 querySelector(){return null}
 get clientWidth(){return 100}
}
const $=id=>byId[id]??=new Element()
const context={window,btoa,AudioContext:class{async decodeAudioData(){return {duration:1,numberOfChannels:1,sampleRate:44100,getChannelData:()=>new Float32Array(44100)}}},document:{createElement:()=>new Element(),querySelector:()=>null},$,mock:true,inventory:null,matchMedia:()=>({addEventListener(){}}),getComputedStyle:()=>({color:'black'}),setInterval(){},bridge(){throw Error('demo hit native bridge')},confirmAction:async()=>true}
vm.runInNewContext(fs.readFileSync('media.js','utf8').replace(' window.diskActive=', ' window.testContour=contour;window.diskActive='),context)
const flatten=e=>[e,...e.children.flatMap(flatten)]
const find=(name,c)=>flatten($(name)).filter(e=>e.className===c)
async function test(){
 const edges=window.testContour([0,0,0,0,0,1,0,0,0,0],0,2560,10)
 assert.deepEqual(Array.from(edges),[0,0,0,0,0,0,12/256,244/256,1,1])
 assert.deepEqual(Array.from(window.testContour([.0625,-1],0,512,4)),[.5,.5,null,null])
 window.diskTab('audio')
 assert.equal(find('audio','dmLane').length,4)
 assert.equal(find('audio','dmClip').length,19)
 find('audio','dmClip')[1].onclick({stopPropagation(){}})
 assert.equal($('tapeClock').textContent,'0:09 / 1:00')
 assert.equal($('libraryClock').textContent,'0:00 / 0:07')
 const folder=name=>find('audio','dmFolder').find(e=>e.textContent===name).onclick()
 folder('clips')
 assert.equal(find('audio','dmEntry').length,5)
 await flatten($('audio')).find(e=>e.textContent==='delete…').onclick()
 assert.equal(find('audio','dmEntry').length,4)
 folder('files')
 assert.equal(find('audio','dmEntry').length,4)
 folder('field')
 folder('london')
 assert.equal(find('audio','dmEntry').length,1)
 assert.equal(find('audio','dmEntry')[0].children[1].textContent,'thames.wav')
 const drop={preventDefault(){},stopImmediatePropagation(){},target:{closest:()=>({dataset:{folder:'files/field/london'}})},dataTransfer:{files:[{name:'test.wav',size:88244,arrayBuffer:async()=>new ArrayBuffer(1)}]}}
 await events.drop(drop)
 assert.equal(find('audio','dmEntry').length,2)
 await events.drop(drop)
 assert.equal(find('audio','dmEntry').length,2)
 let request
 context.bridge=async msg=>{request=msg}
 find('audio','dmEntry')[0].onmousedown({button:0,target:{closest:()=>null},clientX:20,clientY:40})
 events.mousemove({buttons:1,clientX:42,clientY:40,preventDefault(){}})
 assert.equal(request.diskMedia,'drag')
 assert.equal(request.name,'test.wav')
 assert.equal(Buffer.from(request.demoWav,'base64').length,88244)
 folder('loops')
 assert.equal(find('audio','dmEntry').length,3)
 window.diskTab('plugins')
 assert.equal(window.diskActive(),'')
 console.log('Audio timeline, library, nested folders and clip selection OK')
}
test().catch(e=>{console.error(e);process.exitCode=1})
