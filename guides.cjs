const fs=require('node:fs'), assert=require('node:assert/strict'), vm=require('node:vm')
for(const path of ['docs/index.html','docs/knl/index.html']){
 const html=fs.readFileSync(path,'utf8')
 const nav=html.split('<header>')[1].split('</header>')[0]
 assert.deepEqual([...nav.matchAll(/title="([^"]+)"/g)].map(m=>m[1]).slice(-2),['search','index'])
 const index=nav.match(/href="#([^"]+)" aria-label="index"/)[1]
 assert(html.includes('id="'+index+'"'))
 assert(html.includes('search.js'))
}
const app=fs.readFileSync('Qennel.html','utf8'), commands=[], buttons={}
const $=id=>buttons[id]??={setAttribute(k,v){this[k]=v}}
vm.runInNewContext(app.slice(app.indexOf('let selectedGuide='),app.indexOf('const cols=',app.indexOf('let selectedGuide=')))+`
tab('guide');chooseGuide('knls');tab('plugins');tab('guide');tab('guide','ref-qatsi')
`,{$,reader:c=>commands.push(c),browserUI:true,document:{querySelectorAll:()=>['guide','plugins'].map(tab=>({classList:{toggle(){}},dataset:{tab}}))},window:{},liveOn:false,closeInfo(){}})
assert.deepEqual(commands,['field','knls','hide','knls','ref-qatsi'])
assert.equal($('chooseField')['aria-pressed'],'true')
console.log('Guide switching, deep links and menu order OK')
