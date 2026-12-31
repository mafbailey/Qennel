;(()=>{
 const groups=['clips','loops','recordings','files'],rate=44100
 let page='',data={},demo=null,epoch=0,working=false,ctx,token=0,sources=[],playing=false,offset=0,origin=0,limit=0
 let group='clips',chosen=null,clip=-1,muted=new Set(),solo=-1,filter='',peakCache=new Map(),waveID=0
 const sec=f=>f.frames/f.rate,tracks=()=>data.rows.filter(r=>r.group==='tape')
 const clock=s=>Math.floor(s/60)+':'+String(Math.floor(s%60)).padStart(2,'0')
 const duration=()=>page==='tape'?Math.max(...tracks().map(sec)):chosen?sec(chosen):0
 function el(p,t,text='',c=''){let e=document.createElement(t);if(c)e.className=c;e.textContent=text;p.append(e);return e}
 function button(p,text,fn,c=''){let b=el(p,'button',text,c);b.onclick=fn;return b}
 function note(s){if($('dmNotice'))$('dmNotice').textContent=s}
 const call=(diskMedia,more={})=>mock?Promise.reject(Error('demo only')):bridge({diskMedia,...more})
 function simulation(){
  const rows=[],clips=[]
  function add(group,name,n){rows.push({group,name,id:'d'+rows.length,rate,frames:n*rate,bytes:n*rate*2*(group==='loops'?4:1),path:group+'/'+name})}
  for(let i=0;i<4;i++)add('tape','track_'+(i+1)+'.aif',60)
  ;[[0,8,9,16,16,24,28,44,44,58],[0,12,14,21,24,36,38,58],[4,15,16,36,40,48,49,56],[0,4,6,10,12,20,26,33,36,52,53,58]].forEach((a,t)=>{for(let j=0;j<a.length;j+=2)clips.push([clips.length+1,t,a[j]*rate,a[j+1]*rate])})
  ;[['barbican','metal tap','sub pulse','white noise','glass'],['studio 01','late shift','loop 03'],['take 001','take 002','take 003'],['room tone','metro']].forEach((a,k)=>a.forEach((n,i)=>add(groups[k],n+(k===1?'.loop':'.wav'),[4,8,12,6,2][i]+2*k)))
  return {rows,clips,indexed:true,markers:[1,4*rate,16*rate],folders:groups}
 }
 function signal(f,at,count){
  const a=new Float32Array(count),k=Number(f.id.slice(1)),ch=k%4
  const cuts=f.group==='tape'?demo.clips.filter(c=>c[1]===ch):null
  let seed=at+k+1
  for(let i=0;i<count;i++){
   const j=i+at,t=j/rate,p=t%[.5,.25,.75,1][ch]
   if(cuts&&!cuts.some(c=>j>=c[2]&&j<c[3]))continue
   seed=(Math.imul(seed,1664525)+1013904223)>>>0
   a[i]=.47*Math.exp(-p*(8+ch*7))*(ch===1?seed/2147483648-1:Math.sin((380+ch*613+k*11)*p+12*(1-Math.exp(-48*p))))
  }
  return a
 }
 async function samples(f,start,count){
  if(mock)return signal(f,start,count)
  const raw=atob(await call('pcm',{id:f.id,start,count})),a=new Float32Array(raw.length/2)
  for(let i=0;i<a.length;i++)a[i]=((raw.charCodeAt(2*i)|(raw.charCodeAt(2*i+1)<<8))<<16>>16)/32768
  return a
 }
 // Match Clip Editor's TE_PK positive peaks, 4096 minimum scale and
 // five-column holds. Keep the horizontal density constant across windows.
 function remember(f,start,a){
  let bins=peakCache.get(f.id)
  if(!bins){bins=new Float32Array(Math.ceil(f.frames/256));bins.fill(-1);peakCache.set(f.id,bins)}
  for(let j=0;j<a.length;){
   const i=Math.floor((start+j)/256),end=Math.min(a.length,(i+1)*256-start)
   let peak=Math.max(0,bins[i])
   while(j<end)peak=Math.max(peak,a[j++])
   bins[i]=peak
  }
 }
 function contour(bins,start,end,cols){
  const step=end-start>cols*128?5:1,levels=[]
  let peak=.125
  for(let x=0;x<cols;x+=step){
   const lo=Math.floor((start+(end-start)*x/cols)/256)
   const hi=Math.ceil((start+(end-start)*Math.min(cols,x+step)/cols)/256)
   let v=-1
   for(let i=lo;i<hi&&i<bins.length;i++)v=Math.max(v,bins[i])
   levels.push(v);peak=Math.max(peak,v)
  }
  const edge=[]
  for(let j=0;j<levels.length;j++){
   const v=levels[j],prev=j&&levels[j-1]>=0?levels[j-1]:v
   if(step===1){edge.push(v<0?null:v/peak);continue}
   for(const weight of [0,12,244,256,256]){
    if(edge.length===cols)break
    edge.push(v<0?null:(prev+(v-prev)*weight/256)/peak)
   }
  }
  return edge
 }
 function wave(canvas,f,start,end){
  canvas._wave=[f,start,end]
  const w=canvas.clientWidth,h=canvas.clientHeight
  if(!w||!h)return
  const scale=window.devicePixelRatio||1
  canvas.width=Math.round(w*scale);canvas.height=Math.round(h*scale)
  const g=canvas.getContext('2d'),active=f.group!=='tape'||canvas.parentElement.classList.contains('on')
  g.scale(scale,scale)
  const marks=active&&w>40,pad=marks?7:2,base=h-8,span=Math.max(1,base-9)
  const cols=Math.max(2,Math.round(w-2*pad)),x=i=>pad+i*(w-2*pad)/(cols-1),y=v=>base-v*span
  const dim='#265e6e'
  g.fillStyle=dim;g.fillRect(pad,base,w-2*pad,1)
  if(mock&&!peakCache.has(f.id)){
   for(let j=0;j<f.frames;j+=65536)remember(f,j,signal(f,j,Math.min(65536,f.frames-j)))
  }
  const bins=peakCache.get(f.id)
  if(!bins)return
  const edge=contour(bins,start,end,cols)
  g.lineJoin='round';g.lineCap='round';g.lineWidth=active?2:1.7
  g.strokeStyle=active?'#00ed95':'#5792a2'
  g.beginPath()
  for(let i=0;i<cols;i++){
   if(edge[i]==null)continue
   if(!i||edge[i-1]==null)g.moveTo(x(i),y(edge[i]))
   else g.lineTo(x(i),y(edge[i]))
  }
  g.stroke()
  if(marks)for(const i of [0,cols-1]){
   g.fillStyle=dim
   for(let j=3;j<base;j+=5)g.fillRect(x(i),j,1,3)
   if(edge[i]==null)continue
   g.beginPath();g.arc(x(i),y(edge[i]),4,0,Math.PI*2)
   g.fillStyle='#010101';g.fill();g.strokeStyle=i?'#fff':'#4d9eff';g.stroke()
  }
 }
 // Prime the start of the selected sound without delaying the file list.
 async function prime(f){
  const id=++waveID
  if(mock||peakCache.has(f.id))return
  try{
   const a=await samples(f,0,Math.min(f.frames,Math.round(2*f.rate)))
   if(id===waveID && f===chosen && page==='library'){remember(f,0,a);redraw()}
  }catch(e){if(id===waveID&&f===chosen)note(e.message)}
 }
 function redraw(){if(page)for(const c of $(page).querySelectorAll('canvas'))if(c._wave)wave(c,...c._wave)}
 window.addEventListener('resize',redraw)
 matchMedia('(prefers-color-scheme:dark)').addEventListener('change',redraw)
 function position(){
  if(playing)offset=Math.min(limit,Math.max(offset,ctx.currentTime-origin))
  const time=$('dmClock')
  if(time)time.textContent=clock(offset)+' / '+clock(duration())
  if(page)for(const h of $(page).querySelectorAll('.dmHead'))h.style.left=(100*offset/duration())+'%'
 }
 function stop(){
  token++;playing=false
  for(const s of sources)s.node.stop()
  sources=[];if($('dmPlay'))$('dmPlay').textContent='▷  play'
  if(page)for(const b of $(page).querySelectorAll('.dmEntry .dmFlat'))b.textContent='▷'
 }
 function mix(){
  const audible=i=>page!=='tape'||(solo<0?!muted.has(i):i===solo)
  for(const s of sources)s.gain.gain.value=audible(s.i)?(page==='tape'&&solo<0?.46:.86):0
  if(page==='tape')$(page).querySelectorAll('.dmLane').forEach((l,i)=>l.classList.toggle('dim',!audible(i)))
 }
 async function play(){
  if(playing){position();stop();return}
  if(working||!page||!data.rows||!duration())return
  stop();const t=token,files=page==='tape'?tracks():[chosen]
  if(offset>=duration()-.001)offset=0
  const first=offset
  try{
   ctx??=new AudioContext()
   await ctx.resume()
   let cursor=first,started=false
   while(cursor<duration()&&t===token){
    const end=Math.min(duration(),cursor+3)
    const batch=await Promise.all(files.map(async(f,i)=>{
     const at=Math.round(cursor*f.rate),count=Math.min(f.frames,Math.round(end*f.rate))-at
     if(count<=0)return null
     const a=await samples(f,at,count)
     if(t!==token)return null
     remember(f,at,a)
     const buf=ctx.createBuffer(1,a.length,f.rate),node=ctx.createBufferSource(),gain=ctx.createGain()
     buf.copyToChannel(a,0);node.buffer=buf;node.connect(gain);gain.connect(ctx.destination)
     return {node,gain,i}
    }))
    if(t!==token)return
    if(!started){
     started=playing=true;origin=ctx.currentTime+.045-first
     $('dmPlay').textContent='Ⅱ  pause'
     const active=$(page).querySelector('.dmEntry.on button');if(active)active.textContent='■'
     const tick=()=>{if(t!==token)return;position();if(offset>=duration()-.00001){stop();offset=0;position()}else requestAnimationFrame(tick)}
     limit=end;requestAnimationFrame(tick)
    }
    if(origin+cursor<ctx.currentTime)origin=ctx.currentTime+.04-cursor
    limit=end
    for(const s of batch)if(s){sources.push(s);s.node.onended=()=>{sources=sources.filter(j=>j!==s)};s.node.start(origin+cursor)}
    mix();redraw();cursor=end
    while(t===token&&origin+cursor-ctx.currentTime>1.6)await new Promise(r=>setTimeout(r,100))
   }
  }catch(e){if(t===token){stop();note(e.message)}}
 }
 function seek(s){const resume=playing;stop();offset=Math.max(0,Math.min(s,duration()));position();if(resume)play()}
 function transport(p){
  button(p,'▷  play',play,'black').id='dmPlay';button(p,'↤',()=>seek(0)).title='return to start'
  el(p,'span','','dmTime').id='dmClock'
 }
 function tape(p){
  const length=duration(),bar=el(p,'div','','dmLine')
  transport(bar)
  el(bar,'span',data.indexed?data.clips.length+' clips':'raw tracks','dmPush')
  button(bar,'back up tape ↗',()=>action('backup'))
  const ruler=el(p,'div','','dmRuler')
  for(let j=0;j<=10;j++)el(ruler,'span',clock(j*length/10))
  const [loop,a,b]=data.markers
  if(loop&&a>=0&&b>a&&b<=length*rate){const m=el(ruler,'i','','dmLoop');m.style.left=a/rate/length*100+'%';m.style.width=(b-a)/rate/length*100+'%';m.title='loop · '+clock(a/rate)+' – '+clock(b/rate)}
  const jump=e=>{const r=e.currentTarget.getBoundingClientRect();seek((e.clientX-r.left)/r.width*length)}
  ruler.onclick=jump
  const lanes=el(p,'div')
  const detail=el(p,'div','','dmLine')
  function selection(){
   detail.replaceChildren()
   const c=data.clips[clip]
   el(detail,'span',c?'track '+(c[1]+1)+'   /   clip '+c[0]+'   ·   '+clock(c[2]/rate)+' – '+clock(c[3]/rate)+'   ·   '+((c[3]-c[2])/rate).toFixed(2)+' s':data.indexed?'select a clip to export it, or click the ruler to seek.':'tape.db unavailable. playing the four raw tracks.')
   if(c)button(detail,'export clip ↗',()=>action('clip',{id:tracks()[c[1]].id,clip}),'dmPush')
   lanes.querySelectorAll('.dmClip').forEach(x=>x.classList.toggle('on',clip>=0&&+x.dataset.cut===clip))
  }
  tracks().forEach((f,i)=>{
   const r=el(lanes,'div','','dmTrack'),buttons=el(r,'div','','dmControls')
   el(buttons,'strong','0'+(i+1))
   const mute=button(buttons,'m',()=>{muted.has(i)?muted.delete(i):muted.add(i);mute.classList.toggle('black',muted.has(i));mix()},muted.has(i)?'black':'')
   mute.title='mute track '+(i+1)
   const s=button(buttons,'s',()=>{solo=solo===i?-1:i;lanes.querySelectorAll('.solo').forEach((b,j)=>b.classList.toggle('black',j===solo));mix()},'solo'+(solo===i?' black':''))
   s.title='solo track '+(i+1)
   const lane=el(r,'div','','dmLane');lane.onclick=jump
   el(lane,'i','','dmHead')
   const cuts=data.indexed?data.clips:[[0,i,0,f.frames]]
   cuts.forEach(([id,ch,start,end],j)=>{
    if(ch!==i)return
    const b=button(lane,'',e=>{if(data.indexed){e.stopPropagation();clip=j;selection();redraw();seek(start/rate)}},'dmClip')
    b.dataset.cut=data.indexed?j:-1;b.title='track '+(i+1)+' · '+(data.indexed?'clip '+id+' · ':'')+clock(start/rate)+' – '+clock(end/rate)
    b.style.left=start/rate/length*100+'%';b.style.width=(end-start)/rate/length*100+'%'
    wave(el(b,'canvas'),f,start,end)
   })
  })
  selection();mix()
 }
 function library(p){
  const files=data.rows.filter(f=>f.group!=='tape')
  if(!mock&&!data.folders.length){el(p,'p','library folders unavailable. load library.knl on your op-1, then enter disk mode again.');return}
  const bar=el(p,'div','','dmLine')
  for(const k of groups)button(bar,k+'  '+files.filter(f=>f.group===k).length,()=>{stop();group=k;filter='';offset=0;chosen=null;draw()},'dmFlat'+(group===k?' on':''))
  const search=el(bar,'input','','dmPush');search.type='search';search.placeholder='search '+group;search.value=filter
  if(data.folders.includes('files'))button(bar,'+ add to files',()=>action('import'))
  const list=el(p,'div','','dmList'),panel=el(p,'div')
  let rows=[]
  function select(f,listen=false){
   const same=chosen===f
   if(!same){stop();chosen=f;offset=0}
   list.querySelectorAll('.dmEntry').forEach((r,i)=>r.classList.toggle('on',rows[i]===f))
   if(!same||!panel.children.length){
    panel.replaceChildren()
    if(!f)return
    const controls=el(panel,'div','','dmLine')
    transport(controls)
    el(controls,'span',f.path,'dmPush')
    const lane=el(panel,'div','','dmWave')
    wave(el(lane,'canvas'),f,0,f.frames);if(!listen)prime(f);el(lane,'i','','dmHead')
    lane.onclick=e=>seek((e.clientX-lane.getBoundingClientRect().left)/lane.clientWidth*sec(f))
    const actions=el(panel,'div','','dmLine')
    const input=el(actions,'input');input.value=f.name.replace(/\.[^.]+$/,'');input.maxLength=14;input.setAttribute('aria-label','file name')
    button(actions,'rename…',()=>action('rename',{id:f.id,name:input.value}))
    button(actions,'delete…',()=>action('delete',{id:f.id}),'dmFlat')
    button(actions,'export original ↗',()=>action('export',{id:f.id}),'dmPush')
    position()
   }
   if(listen)play()
  }
  function fill(){
   list.replaceChildren()
   rows=files.filter(f=>f.group===group&&f.path.toLowerCase().includes(filter.toLowerCase())).sort((a,b)=>a.path.localeCompare(b.path,undefined,{numeric:true}))
   if(!rows.length)el(list,'p',filter?'no matching files':'no '+group+' yet')
   for(const f of rows){
    const r=el(list,'div','','dmEntry')
    r.onclick=()=>select(f);r.title=f.path
    button(r,'▷',e=>{e.stopPropagation();select(f,true)},'dmFlat').setAttribute('aria-label','play '+f.name)
    el(r,'div',f.name);el(r,'span',clock(sec(f))+' · '+(f.rate/1000)+' khz')
    el(r,'span',(f.bytes/1048576).toFixed(2)+' mb');el(r,'span',f.group==='loops'?'4 tracks':f.name.split('.').pop())
   }
   select(rows.includes(chosen)?chosen:rows[0])
  }
  search.oninput=()=>{filter=search.value;fill()}
  fill()
  p._move=dir=>{if(!rows.length)return;const next=rows[Math.min(rows.length-1,Math.max(0,rows.indexOf(chosen)+dir))];if(next!==chosen)select(next,true);list.querySelector('.on')?.scrollIntoView({block:'nearest'})}
 }
 function draw(){
  if(!page)return
  const p=$(page);p.replaceChildren();p._move=null
  const head=el(p,'div','','dmBar');el(head,'h1',page)
  el(head,'span',(mock?'demo':data.rows?'op-1 / disk':'offline')+(page==='tape'?'   ·   read only':''),'dmPush')
  if(!mock){
   button(head,'refresh',()=>scan())
   if(data.rows)button(head,'eject ↗',()=>action('eject'))
  }
  if(!data.rows){
   const box=el(p,'div','','dmWelcome')
   el(box,'h2','connect in disk mode')
   el(box,'p',page==='tape'?'open the active tape on your original op-1. listen to all four tracks, solo a part or export a clip.':'browse clips, loops, recordings and files. library.knl must be loaded when you enter disk mode.')
   if(!inventory||offline)button(box,'try demo',()=>$('demo').click(),'black')
  }else{
   if(page==='tape')tape(p);else library(p)
   position()
  }
  el(p,'p','','dmNote').id='dmNotice'
  note(mock?'simulation only · no changes to your op-1 or mac':!data.rows?'waiting for an original op-1…':page==='tape'?'space to play or pause · waveforms build as you listen · exports in music/qennel':(data.skipped?data.skipped+' unreadable files · ':'')+'↑ ↓ to audition · space to play or pause · eject before leaving disk mode to apply changes')
 }
 async function scan(){
  if(working||!page)return
  const id=++epoch
  stop();chosen=null;clip=-1;offset=0;peakCache.clear()
  note('reading disk…')
  try{
   const result=mock?(demo??=simulation()):await call('scan')
   if(id!==epoch)return
   data=result;draw()
  }catch(e){if(id===epoch){data={};draw();note(e.message)}}
 }
 async function action(kind,params={}){
  if(working||!page)return
  const id=epoch
  stop()
  if(kind==='rename'&&(!/^[a-z0-9_-][a-z0-9_. -]{0,13}$/i.test(params.name)||/[. ]$/.test(params.name)))return note('use 1–14 letters, digits, spaces, dots, underscores or hyphens.')
  if(['rename','delete','eject'].includes(kind)){
   if(!await confirmAction(kind==='eject'?'eject op-1?':kind+' '+chosen.name+'?',kind==='eject'?'wait for ejection before leaving disk mode.':(kind==='rename'?'new name · '+params.name+'\n':'')+(mock?'simulation only':'a verified copy will be kept in music/qennel. eject to apply changes.'))||id!==epoch)return
  }
  working=true;note('working…')
  let result=true
  try{
   if(mock){
    if(kind==='delete')data.rows=data.rows.filter(f=>f!==chosen)
    if(kind==='rename'){
     const name=params.name+'.'+chosen.name.split('.').pop()
     if(data.rows.some(f=>f.group===group&&f.name.toLowerCase()===name.toLowerCase()))throw Error('name already taken')
     chosen.name=name;chosen.path=group+'/'+name
    }
    if(kind==='import'){group='files';filter='';data.rows.push({name:'sample '+data.rows.length+'.wav',path:'files/sample '+data.rows.length+'.wav',group,id:'d'+(100+Date.now()%10000),rate,frames:rate*5,bytes:rate*10})}
   }else result=await call(kind,params)
  }catch(e){note(e.message);return}finally{working=false}
  if(!page||!result){note('cancelled');return}
  if(kind==='import'){group='files';filter=''}
  if(['delete','rename','import','eject'].includes(kind)||id!==epoch)await scan()
  note((mock?'demo · ':'')+({backup:'tape backed up',export:'original exported',clip:'clip exported',delete:'deleted',rename:'renamed',import:'added to files',eject:'ejected · leave disk mode on your op-1'})[kind]+(!mock&&['rename','delete','import'].includes(kind)?' · eject before leaving disk mode':''))
 }
 window.diskActive=()=>page
 window.diskTab=id=>{
  ++epoch;++waveID;stop()
  if(page)$(page).replaceChildren()
  page=['tape','library'].includes(id)?id:''
  data={};offset=0;chosen=null;clip=-1;muted.clear();solo=-1;filter=''
  if(!mock)demo=null
  if(page){draw();if(!working)scan()}
 }
 let polling=false
 setInterval(async()=>{
  if(!page||mock||working||polling||playing)return
  polling=true
  const id=epoch
  try{const r=await call('poll');if(id===epoch&&r.mounted!==data.mounted)await scan()}catch{}finally{polling=false}
 },2200)
 window.addEventListener('keydown',e=>{
  if(!page||working||!data.rows||document.querySelector('dialog[open]')||e.target.closest('input,textarea,select')||e.metaKey||e.altKey||e.ctrlKey)return
  if(e.code==='Space'){e.preventDefault();if(!e.repeat)play()}
  if(page==='library'&&['ArrowUp','ArrowDown'].includes(e.key)){e.preventDefault();$(page)._move?.(e.key==='ArrowUp'?-1:1)}
 })
})()
