const assert=require('node:assert/strict'), fs=require('node:fs'),vm=require('node:vm')
const html=fs.readFileSync('Qennel.html','utf8')
const {storeFiles,storeChoices}=vm.runInNewContext(html.slice(html.indexOf('function latestFiles'),html.indexOf('function setupOplug'))+';({storeFiles,storeChoices})')
const file=(format,firmware)=>({filename:'sample.'+format,format,firmwares:[firmware]})
const knl=file('knl','hundekraft'),opus=file('opmod','opus'),other=file('op1p','op1r')
const p={latest_version:'2',releases:[{version:'1',withdrawn:false,files:[knl]},{version:'2',withdrawn:false,files:[knl,opus,other]}]}
assert.deepEqual(storeFiles(p,''),[knl,opus,other])
assert.deepEqual(storeChoices(p),[knl,opus])
assert.deepEqual(storeChoices(p,'hundekraft'),[knl])
assert.deepEqual(storeChoices(p,'opus'),[opus])
assert.deepEqual(storeChoices(p,'op1r'),[])
p.releases[1].withdrawn=true
assert.equal(storeChoices(p).length,0)
