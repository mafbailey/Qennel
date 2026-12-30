const fs=require('node:fs'),assert=require('node:assert/strict')
const html=fs.readFileSync('Qennel.html','utf8')
const {kind,categories,featureCategories,missingTypes,pluginID}=Function(html.slice(html.indexOf('const categories='),html.indexOf('function source(r)'))+';return {kind,categories,featureCategories,missingTypes,pluginID}')()
function check(type,name,expected,claims='',path='plugins/'+name+'.knl'){
 const actual=categories[kind([type,name,'knl',path,'','',100,'','loaded',claims])]
 assert.equal(actual,expected,[type,name,claims,path,actual].join(' / '))
}
check('fx','tape','effects')
check('fx','drum lfo','effects')
check('synth','tape','synths')
check('-','tape','effects')
check('-','unknown','effects','','opus/plate.opmod')
check('feature','other','lfos','+key:tape:t1,~lfo:mod')
check('feature','other','drums','!drum:kit')
check('feature','other','utilities','+key:drum:shift+t2')
check('feature','other','utilities')
for(const [label,names] of Object.entries({
 tape:'tapes tapeedit clipeditor library transfer undo chopunch markers punch',
 sequencers:'dots c64arp quant euclid oracle composer hold peal grids trail meat fluke sketchplus qatsi',
 lfos:'quad morph hvnsg8s flux tilttwist jackpot',
 drums:'bark gin hits drumplus smartchop',
 system:'capture file sysmon settings',
 utilities:'keyvel expression fxpresets'
}))for(const id of names.split(' '))check('feature',id,label)
check('feature','clip editor','tape')
check('feature','c64_arp','sequencers')
check('feature','heavens-gates','lfos')
if(process.argv[2]){
 const dir=process.argv[2]
 const counts={}
 for(const folder of fs.readdirSync(dir)){
  const path=dir+'/'+folder+'/plugin.json'
  if(!fs.existsSync(path))continue
  const p=JSON.parse(fs.readFileSync(path,'utf8'))
  const id=pluginID(p.name)
  assert((p.kind==='feature'?featureCategories:missingTypes).has(id),p.name)
  const claims=(p.claims||[]).map(c=>'+'+c).join(',')
  const label=categories[kind([p.kind,p.name,'knl','content/'+p.name+'.knl','','',1,'','loaded',claims])]
  counts[label]=(counts[label]||0)+1
  const declared=p.kind==='synth'?'synths':p.kind==='fx'?'effects':p.drum_synth?'drums':p.sequencer?'sequencers':claims.includes('+lfo:')?'lfos':null
  if(declared)assert.equal(label,declared,p.name)
  check('-',p.name,label)
 }
 console.log(counts)
}
