const assert=require('node:assert/strict'),fs=require('node:fs'),window=globalThis,els={}
const element=()=>({append(){},replaceChildren(){},removeAttribute(k){delete this[k]},value:'',selectedIndex:0})
const document={getElementById:id=>els[id]??=element(),createElement:element}
const script=fs.readFileSync('Qennel.html','utf8').split('<script>')[1].split('</script>')[0]
eval(script+'\n;('+function(){
 inventory=sample()
 function inspect(name){
  showItem(['feature',name,'knl','content/'+name+'.knl','','',123,'','loaded'])
  return $('itemDescription').textContent
 }
 for(const id of [...Object.keys(descriptions),...inventory.rows.map(r=>r[1]),...process.argv.slice(2)]){
  const text=inspect(id)
  assert.ok(text&&!$('itemDescription').hidden,id)
  assert.equal(text,text.toLowerCase(),id)
 }
 assert.match(inspect('qatsi'),/chord/)
 assert.ok($('itemArt').src)
 assert.match(inspect('FXPRESETS'),/endless/)
 assert.equal($('itemArt').src,undefined)
 assert.match(inspect('tape'),/echo/)
 for(const name of ['unknown_knl','constructor','__proto__']){
  assert.equal(inspect(name),'')
  assert.ok($('itemDescription').hidden)
 }
 console.log(Object.keys(descriptions).length+' descriptions, demo, aliases and inspector reset passed')
}.toString()+')()')
