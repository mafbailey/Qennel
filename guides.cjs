const fs=require('node:fs'), assert=require('node:assert/strict'), vm=require('node:vm')
for(const path of ['docs/index.html','docs/knl/index.html']){
 const html=fs.readFileSync(path,'utf8')
 const nav=html.split('<header>')[1].split('</header>')[0]
 assert.deepEqual([...nav.matchAll(/title="([^"]+)"/g)].map(m=>m[1]),['github','index'])
 const index=nav.match(/href="#([^"]+)" aria-label="index"/)[1]
 assert(html.includes('id="'+index+'"'))
 assert(html.includes('search.js') && html.includes('hidden id="find"'))
}
const app=fs.readFileSync('Qennel.html','utf8'), commands=[], buttons={}
const $=id=>buttons[id]??={setAttribute(k,v){this[k]=v}}
vm.runInNewContext(app.slice(app.indexOf('let selectedGuide='),app.indexOf('const cols=',app.indexOf('let selectedGuide=')))+`
tab('guide');chooseGuide('knls');tab('plugins');tab('guide');tab('guide','knl-shanti');tab('guide','ref-qatsi')
`,{$,reader:c=>commands.push(c),browserUI:true,document:{querySelectorAll:()=>['guide','plugins'].map(tab=>({classList:{toggle(){}},dataset:{tab}}))},window:{},liveOn:false,closeInfo(){}})
assert.deepEqual(commands,['field','knls','hide','knls','knl-shanti','ref-qatsi'])
assert.equal($('chooseField')['aria-pressed'],'true')
console.log('Guide switching, deep links and menu order OK')
const knls=fs.readFileSync('docs/knl/index.html','utf8')
const screens=[...knls.matchAll(/(?:src|srcset)="(screens\/[^"]+\.svg)"/g)].map(m=>m[1])
assert(screens.includes('screens/shanti.svg') && screens.includes('screens/capture.svg'))
// The macOS inspector screenshot is shared with the app site. OP-1 stills stay vector.
const inspectorImage='src="../plugins.png"'
assert(knls.split('<section id="qennel">')[1].split('</section>')[0].includes(inspectorImage))
assert(fs.existsSync('docs/plugins.png'))
assert.doesNotMatch(knls.replace(inspectorImage,''),/(?:src|href|srcset)="[^"]+\.(?:png|jpe?g|webp)\b/i)
for(const file of screens){
 const svg=fs.readFileSync('docs/knl/'+file,'utf8')
 assert.doesNotMatch(svg,/<(?:text|image|foreignObject)\b|font-family|data:image/i,file)
 const ids=new Set([...svg.matchAll(/\bid="([^"]+)"/g)].map(m=>m[1]))
 for(const [,id] of svg.matchAll(/href="#([^"]+)"/g))assert(ids.has(id),file+' missing '+id)
}
console.log(screens.length+' vector previews checked')
const section=vm.runInNewContext(app.slice(app.indexOf('const knlSections='),app.indexOf('function showItem('))+';knlSection')
const entries=[...knls.matchAll(/<article id="([^"]+)"/g)].map(m=>m[1])
for(const key of entries)assert.equal(section(key,''),key)
assert.equal(section('Expression','plugins/expression.knl'),'expression-keyboard')
assert.equal(section('shanti','plugins/tanpura-shanti.knl'),'shanti')
assert.equal(section('other','plugins/other.knl'),'')
assert.equal(section('Clip Editor',''),'clipeditor')
console.log(entries.length,'inspector destinations verified')
