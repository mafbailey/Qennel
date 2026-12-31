;(()=>{
 const groups=['clips','loops','recordings','files'],rate=44100
 let page='',data={},demo=null,epoch=0,working=false,ctx,token=0,sources=[],playing=false,offset=0,origin=0,limit=0
 let group='',chosen=null,clip=-1,muted=new Set(),solo=-1,filter='',peakCache=new Map(),waveID=0
 const sec=f=>f.frames/f.rate,tracks=()=>data.rows.filter(r=>r.group==='tape')
 const clock=s=>Math.floor(s/60)+':'+String(Math.floor(s%60)).padStart(2,'0')
 let deckNow='tape',saved={tape:0,library:0}
 const tapeLength=()=>Math.max(...tracks().map(sec))
 const duration=()=>deckNow==='tape'?tapeLength():chosen?sec(chosen):0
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
  add('files','kick.wav',2);rows.at(-1).path='files/drums/kick.wav'
  add('files','thames.wav',10);rows.at(-1).path='files/field/london/thames.wav'
  return {rows,clips,indexed:true,markers:[1,4*rate,16*rate],folders:[...groups,'files/drums','files/field','files/field/london']}
 }
 function signal(f,at,count){
  if(f.pcm)return f.pcm.subarray(at,at+count)
  if(f.source)return signal(f.source,f.start+at,count)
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
  const raw=atob(await call('pcm',{id:f.source?.id||f.id,start:start+(f.start||0),count})),a=new Float32Array(raw.length/2)
  for(let i=0;i<a.length;i++)a[i]=((raw.charCodeAt(2*i)|(raw.charCodeAt(2*i+1)<<8))<<16>>16)/32768
  return a
 }
 // Match Clip Editor's TE_PK positive peaks, 4096 minimum scale and
 // five-column holds. Keep the horizontal density constant across windows.
 function binsFor(f){
  let bins=peakCache.get(f.id)
  if(!bins){bins=new Float32Array(Math.ceil(f.frames/256));bins.fill(-1);peakCache.set(f.id,bins)}
  return bins
 }
 function remember(f,start,a){
  if(f.source)return remember(f.source,f.start+start,a)
  const bins=binsFor(f)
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
 const darkAudio=matchMedia('(prefers-color-scheme:dark)')
 const audioInk=(dark,active)=>dark?(active?'#4d9eff':'#699bce'):(active?'#1458cf':'#396aa9')
 const compactClip=height=>height<44
 function wave(canvas,f,start,end){
  canvas._wave=[f,start,end]
  if(f.group==='tape'){
   const clip=canvas.parentElement
   const compact=compactClip(clip.getBoundingClientRect?.().height??canvas.clientHeight)
   clip.classList.toggle('compact',compact)
   if(compact)return
  }
  const w=canvas.clientWidth,h=canvas.clientHeight
  if(!w||!h)return
  const scale=window.devicePixelRatio||1
  canvas.width=Math.round(w*scale);canvas.height=Math.round(h*scale)
  const g=canvas.getContext('2d'),active=f.group!=='tape'||canvas.parentElement.classList.contains('on')
  g.scale(scale,scale)
  const marks=active&&w>40,pad=marks?7:Math.min(2,w/4),base=h-8,span=Math.max(1,base-9)
  const cols=Math.max(2,Math.round(w-2*pad)),x=i=>pad+i*(w-2*pad)/(cols-1),y=v=>base-v*span
  const dark=darkAudio.matches,dim=dark?'#365477':'#9baaba'
  g.fillStyle=dim;g.fillRect(pad,base,w-2*pad,1)
  const source=f.source||f
  if(mock&&!peakCache.has(source.id)){
   for(let j=0;j<source.frames;j+=65536)remember(source,j,signal(source,j,Math.min(65536,source.frames-j)))
  }
  const bins=peakCache.get((f.source||f).id),at=f.source?f.start:0
  if(!bins)return
  const edge=contour(bins,start+at,end+at,cols)
  g.lineJoin='round';g.lineCap='round';g.lineWidth=active?2:1.7
  g.strokeStyle=audioInk(dark,active)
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
   g.fillStyle=dark?'#010101':'#f2f3f4';g.fill();g.strokeStyle=i?(dark?'#fff':'#252627'):audioInk(dark,true);g.stroke()
  }
 }
 // Prime the start of the selected sound without delaying the file list.
 async function prime(f){
  const id=++waveID
  if(mock||f.source||peakCache.has(f.id))return
  try{
   const a=await samples(f,0,Math.min(f.frames,Math.round(2*f.rate)))
   if(id===waveID && f===chosen && page){remember(f,0,a);redraw()}
  }catch(e){if(id===waveID&&f===chosen)note(e.message)}
 }
 function redraw(){if(page)for(const c of $(page).querySelectorAll('canvas'))if(c._wave)wave(c,...c._wave)}
 window.addEventListener('resize',()=>{if(page)$(page)._layout?.()})
 darkAudio.addEventListener('change',redraw)
 // Revisit the clip list only at a boundary or after a transport/mix change.
 function tapeLights(cuts){
  let last=-1,next=0
  return (frame,force=false)=>{
   if(!force&&frame>=last&&frame<next)return
   last=frame;next=Infinity
   for(const cut of cuts){
    const {start,end,lane,button}=cut
    if(frame<start)next=Math.min(next,start)
    else if(frame<end)next=Math.min(next,end)
    const lit=frame>=start&&frame<end&&audible(lane)
    if(lit!==cut.lit){button.classList.toggle('sounding',lit);cut.lit=lit}
   }
  }
 }
 const audible=i=>deckNow!=='tape'||(solo<0?!muted.has(i):i===solo)
 function highlight(force=false){
  if(page)$(page)._lights?.(playing&&deckNow==='tape'?Math.floor(offset*rate):-1,force)
 }
 function position(){
  if(playing)offset=Math.min(limit,Math.max(offset,ctx.currentTime-origin))
  if(!page||!data.rows)return
  saved[deckNow]=offset
  highlight()
  for(const deck of ['tape','library']){
   const end=deck==='tape'?tapeLength():chosen?sec(chosen):0
   const time=$(deck+'Clock')
   if(time)time.textContent=clock(saved[deck])+' / '+clock(end)
   for(const h of $(page).querySelectorAll((deck==='tape'?'.dmLane':'.dmWave')+' .dmHead'))h.style.left=(end?100*saved[deck]/end:0)+'%'
  }
 }
 function stop(){
  token++;playing=false;highlight(true)
  for(const s of sources)s.node.stop()
  sources=[];if($(deckNow+'Play'))$(deckNow+'Play').textContent='▷  play'
  if(page)for(const b of $(page).querySelectorAll('.dmEntry .dmFlat'))b.textContent='▷'
 }
 function mix(){
  highlight(true)
  for(const s of sources)s.gain.gain.value=audible(s.i)?(deckNow==='tape'&&solo<0?.46:.86):0
  if(page)$(page).querySelectorAll('.dmLane').forEach((l,i)=>l.classList.toggle('dim',!audible(i)))
 }
 async function play(){
  if(playing){position();stop();return}
  if(working||!page||!data.rows||!duration())return
  stop();const t=token,files=deckNow==='tape'?tracks():[chosen]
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
     $(deckNow+'Play').textContent='Ⅱ  pause'
     const active=$(page).querySelector('.dmEntry.on button');if(active&&deckNow==='library')active.textContent='■'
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
 function folderOf(f){return f.path.replace(/^library\//,'').split('/').slice(0,-1).join('/')}
 function encode(bytes){
  let s=''
  for(let i=0;i<bytes.length;i+=16384)s+=String.fromCharCode(...bytes.subarray(i,i+16384))
  return btoa(s)
 }
 function demoWave(f){
  const a=signal(f,0,f.frames),buf=new ArrayBuffer(44+2*a.length),d=new DataView(buf)
  function tag(pos,s){for(const c of s)d.setUint8(pos++,c.charCodeAt(0))}
  tag(0,'RIFF');d.setUint32(4,buf.byteLength-8,true);tag(8,'WAVEfmt ');d.setUint32(16,16,true)
  d.setUint16(20,1,true);d.setUint16(22,1,true);d.setUint32(24,f.rate,true);d.setUint32(28,2*f.rate,true)
  d.setUint16(32,2,true);d.setUint16(34,16,true);tag(36,'data');d.setUint32(40,2*a.length,true)
  for(let i=0;i<a.length;i++)d.setInt16(44+2*i,Math.round(Math.max(-1,Math.min(1,a[i]))*32767),true)
  return encode(new Uint8Array(buf))
 }
 function dragSource(row,f){
  row.onmousedown=e=>{
   if(e.button!==0||working||e.target.closest('input,.dmFlat'))return
   const id=epoch
   function clear(){window.removeEventListener('mousemove',move);window.removeEventListener('mouseup',clear)}
   function move(m){
    if(!m.buttons||id!==epoch)return clear()
    if(Math.hypot(m.clientX-e.clientX,m.clientY-e.clientY)<5)return
    clear();m.preventDefault()
    const req={diskMedia:'drag',id:f.source?.id||f.id,name:f.name}
    if(f.source)req.clip=f.cut
    if(mock){req.demoWav=demoWave(f);req.name=f.name.replace(/\.[^.]+$/,'.wav')}
    bridge(req).catch(err=>note(err.message))
   }
   window.addEventListener('mousemove',move);window.addEventListener('mouseup',clear)
  }
 }
 function cutFile(i){
  const [id,ch,start,end]=data.clips[i],source=tracks()[ch]
  return {id:'cut'+i,name:'track_'+(ch+1)+'_clip_'+id+'.wav',group:'cut',source,start,frames:end-start,rate,cut:i,bytes:(end-start)*2+44}
 }
 let previewCut=null,openFolders=new Set(['files']),lastPath='',seq=0
 function pickCut(i){
  previewCut=cutFile(i)
  $('audio')._select?.(previewCut)
 }
 function focusDeck(deck){
  if(deck===deckNow)return
  stop();saved[deckNow]=offset;deckNow=deck;offset=saved[deck]||0
  mix();position()
 }
 function transport(p,deck){
  button(p,'▷  play',()=>{focusDeck(deck);play()},'black').id=deck+'Play'
  button(p,'↤',()=>{focusDeck(deck);seek(0)}).title='return to start'
  el(p,'span',clock(saved[deck]||0)+' / '+clock(deck==='tape'?tapeLength():chosen?sec(chosen):0),'dmTime').id=deck+'Clock'
 }
 // Store fractions of the usable area. Zero follows the responsive default.
 let layout=[/*audio-layout*/]
 if(layout.length!==3)layout=[0,0,0]
 const clamp=(v,min,max)=>Math.max(min,Math.min(max,v))
 function dimensions(w,h,ratios,anchor=0){
  const small=h<=720,space=Math.max(334,h-(small?188:224))
  const minTrack=small?32:36,maxTrack=Math.max(minTrack,(space-(small?206:224))/4)
  const track=clamp(ratios[2]?space*ratios[2]/4:Math.min(small?48:90,h*(small?.064:.072)),minTrack,maxTrack)
  const minSide=130,minList=245,minPreview=w<980?270:310
  let side=ratios[0]?ratios[0]*w:clamp(w*.16,150,265)
  let preview=ratios[1]?ratios[1]*w:(w-side)/2.1
  if(anchor===1)preview=clamp(preview,minPreview,w-minSide-minList)
  side=clamp(side,minSide,w-minList-(anchor===1?preview:minPreview))
  preview=clamp(preview,minPreview,w-side-minList)
  return {side,preview,track,space}
 }
 function splitters(p,dock){
  if(!dock.getBoundingClientRect)return
  const handles=[],names=['folders','preview','tape']
  let drag=null,frame=0
  const save=()=>bridge({audioLayout:layout.slice()}).catch(()=>note('layout could not be saved'))
  function paint(){
   const w=dock.clientWidth,h=window.innerHeight
   if(!w)return
   const d=dimensions(w,h,layout,drag?.i===0?1:0)
   p.style.setProperty('--dm-track',d.track+'px')
   dock.style.setProperty('--tree',d.side+'px')
   dock.style.setProperty('--preview',d.preview+'px')
   dock.style.height=Math.max(h<=720?206:224,d.space-4*d.track)+'px'
   const values=[d.side/w,d.preview/w,4*d.track/d.space]
   handles.forEach((e,i)=>e.setAttribute('aria-valuenow',Math.round(values[i]*100)))
   if(!frame)frame=requestAnimationFrame(()=>{frame=0;if(p._layout===paint)redraw()})
   return {w,d,values}
  }
  p._layout=paint
  names.forEach((name,i)=>{
   const e=el(dock,'div','','dmSplit dmSplit'+i)
   handles.push(e)
   e.tabIndex=0;e.title='resize '+name+' · double-click to reset'
   e.setAttribute('role','separator');e.setAttribute('aria-label','resize '+name)
   e.setAttribute('aria-orientation',i===2?'horizontal':'vertical')
   const axis=i===2?'clientY':'clientX'
   const begin=ev=>{
    const {w,d,values}=paint()
    drag={i,start:ev[axis],value:values[i],scale:i===2?d.space:i===1?-w:w,values}
   }
   function move(delta){
    if(i!==2)layout[1-i]=drag.values[1-i]
    layout[i]=clamp(drag.value+delta/drag.scale,.01,.99)
    layout[i]=paint().values[i]
   }
   // WebKit can extend a selection across canvases despite pointer capture.
   e.onmousedown=ev=>ev.preventDefault()
   e.onselectstart=ev=>ev.preventDefault()
   e.onpointerdown=ev=>{
    if(ev.button!==0||drag)return
    ev.preventDefault()
    e.focus({preventScroll:true})
    window.getSelection()?.removeAllRanges()
    begin(ev);e.setPointerCapture(ev.pointerId)
    e.dataset.drag='true'
   }
   e.onpointermove=ev=>{if(drag?.i===i&&e.hasPointerCapture(ev.pointerId))move(ev[axis]-drag.start)}
   e.onpointerup=e.onpointercancel=e.onlostpointercapture=()=>{
    if(drag?.i!==i)return
    delete e.dataset.drag
    window.getSelection()?.removeAllRanges()
    drag=null;save()
   }
   e.ondblclick=()=>{layout[i]=0;paint();save()}
   e.onkeydown=ev=>{
    const keys=i===2?['ArrowUp','ArrowDown']:['ArrowLeft','ArrowRight']
    if(!keys.includes(ev.key)&&ev.key!=='Enter')return
    ev.stopPropagation();ev.preventDefault()
    if(ev.key==='Enter')return e.ondblclick()
    begin(ev);move(ev.key===keys[0]?-12:12);drag=null;save()
   }
  })
  paint()
 }
 function library(p){
  const files=data.rows.filter(f=>f.group!=='tape')
  if(!data.folders.length)el(p,'p','load library.knl and re-enter disk mode to browse library folders.')
  const dock=el(p,'div','','dmBrowser'),left=el(dock,'div','','dmTree'),middle=el(dock,'div','','dmMiddle'),panel=el(dock,'div','','dmInspect')
  splitters(p,dock)
  const bar=el(middle,'div','','dmTools')
  const search=el(bar,'input');search.type='search';search.placeholder='search library';search.value=filter
  const picker=el(bar,'input');picker.type='file';picker.hidden=true;picker.multiple=true;picker.accept='.aif,.aiff,.wav'
  picker.onchange=()=>{importFiles([...picker.files],group);picker.value=''}
  const add=button(bar,'+ import',()=>picker.click(),'dmPush')
  const list=el(middle,'div','','dmList')
  let rows=[]
  function tree(){
   left.replaceChildren()
   const top=el(left,'div','','dmTools');const root=button(top,'library',()=>{group=filter=search.value='';tree();fill()},'dmRoot'+(!group?' on':''))
   root.title='show all sounds · '+files.length
   root.setAttribute('aria-pressed',String(!group))
   if(!group)el(top,'span','all · '+files.length,'dmQuiet dmPush')
   search.placeholder='search '+(group.split('/').pop()||'library')
   if(group.split('/')[0]==='files')button(top,'+ folder',()=>{
    const field=el(top,'input');field.placeholder='name ↵';field.maxLength=14;field.focus()
    field.onkeydown=e=>{if(e.key==='Escape')field.remove();if(e.key==='Enter'){const name=field.value.trim();field.remove();newFolder(name)}}
    field.onblur=()=>field.remove()
   },'dmPush dmFlat')
   function branch(path,depth){
    const kids=data.folders.filter(x=>x.startsWith(path+'/')&&x.split('/').length===depth+2)
    const r=el(left,'div','','dmBranch'+(path===group?' on':''))
    r.style.paddingLeft=depth*13+'px'
    if(path!=='loops')r.dataset.folder=path
    const twist=button(r,kids.length?(openFolders.has(path)?'▾':'▸'):'',()=>{
     if(openFolders.has(path))openFolders.delete(path);else openFolders.add(path)
     tree()
    },'dmFlat')
    twist.disabled=!kids.length;twist.title='toggle '+path
    twist.setAttribute('aria-expanded',String(openFolders.has(path)))
    const name=button(r,path.split('/').pop(),()=>{
     group=path;filter=search.value='';openFolders.add(path);tree();fill()
    },'dmFolder')
    name.title=path
    el(r,'span',String(files.filter(f=>folderOf(f)===path||folderOf(f).startsWith(path+'/')).length))
    if(openFolders.has(path))for(const k of kids)branch(k,depth+1)
   }
   for(const k of groups)if(data.folders.includes(k))branch(k,0)
   add.title=group?'import into '+group:'select a destination folder to import'
   add.disabled=group==='loops'||!data.folders.includes(group)
   if(add.disabled)delete middle.dataset.folder;else middle.dataset.folder=group
  }
  function select(f,listen=false){
   const same=chosen===f
   if(!same){
    if(deckNow==='library'){stop();offset=0}
    saved.library=0;chosen=f
   }
   list.querySelectorAll('.dmEntry').forEach((r,i)=>r.classList.toggle('on',rows[i]===f))
   if(!same||!panel.children.length){
    panel.replaceChildren()
    if(!f){el(panel,'span','select a sound to preview','dmQuiet');return}
    const title=el(panel,'div','','dmTitle')
    const n=el(title,'strong',f.name);n.title=f.path||f.name
    el(title,'span',f.source?'tape · read only':(f.rate/1000)+' khz')
    dragSource(n,f)
    const lane=el(panel,'div','','dmWave')
    wave(el(lane,'canvas'),f,0,f.frames);if(!listen)prime(f)
    el(lane,'i','','dmHead')
    lane.onclick=e=>{focusDeck('library');seek((e.clientX-lane.getBoundingClientRect().left)/lane.clientWidth*sec(f))}
    const controls=el(panel,'div','','dmTools')
    transport(controls,'library')
    if(f.source)button(controls,'export ↗',()=>action('clip',{id:f.source.id,clip:f.cut}),'dmPush')
    else {
     button(controls,'export ↗',()=>action('export',{id:f.id}),'dmPush')
     const actions=el(panel,'div','','dmTools')
     const input=el(actions,'input');input.value=f.name.replace(/\.[^.]+$/,'');input.maxLength=['clips','loops'].includes(f.group)?14:42;input.setAttribute('aria-label','file name')
     const rename=()=>action('rename',{id:f.id,name:input.value})
     input.onkeydown=e=>{if(e.key==='Enter')rename()}
     button(actions,'rename…',rename,'dmFlat');button(actions,'delete…',()=>action('delete',{id:f.id}),'dmFlat')
    }
    position()
   }
   if(listen){focusDeck('library');play()}
  }
  p._select=select
  function fill(){
   list.replaceChildren()
   rows=files.filter(f=>(!group||folderOf(f)===group||folderOf(f).startsWith(group+'/'))&&f.path.toLowerCase().includes(filter.trim().toLowerCase())).sort((a,b)=>a.name.localeCompare(b.name,undefined,{numeric:true}))
   const paths=!group||rows.some(f=>folderOf(f)!==group)
   list.scrollTop=0
   const labels=el(list,'div','','dmLabels')
   for(const t of ['','name','time','size'])el(labels,'span',t)
   if(!rows.length)el(list,'p',filter?'no matching files':!group?'no sounds yet':group==='loops'?'no loops yet':'drop wav or aiff here','dmQuiet')
   for(const f of rows){
    const r=el(list,'div','','dmEntry')
    r.onclick=()=>{select(f);focusDeck('library')};r.title=f.path+' · drag to finder';dragSource(r,f)
    button(r,'▷',e=>{e.stopPropagation();select(f,true)},'dmFlat').setAttribute('aria-label','play '+f.name)
    const label=el(r,'div',f.name)
    if(paths){
     r.dataset.path=folderOf(f)
     const path=el(label,'span',r.dataset.path,'dmPath')
     path.title=r.dataset.path
    }
    el(r,'span',clock(sec(f)))
    el(r,'span',f.bytes<1048576?Math.ceil(f.bytes/1024)+' kb':(f.bytes/1048576).toFixed(1)+' mb')
   }
   select(rows.find(f=>f.path===lastPath)|| (rows.includes(chosen)?chosen:rows[0]));lastPath=''
  }
  search.oninput=()=>{filter=search.value;fill()}
  tree();fill()
  p._move=dir=>{if(!rows.length)return;const next=rows[Math.min(rows.length-1,Math.max(0,rows.indexOf(chosen)+dir))];if(next!==chosen)select(next,true);list.querySelector('.on')?.scrollIntoView({block:'nearest'})}
 }
 function openPath(path){
  group=path;filter=''
  let s=''
  for(const part of path.split('/')){s=s?s+'/'+part:part;openFolders.add(s)}
 }
 const valid=(s,max=14)=>s.length<=max&&/^[a-z0-9_-][a-z0-9_. -]*$/i.test(s)&&!/[. ]$/.test(s)
 async function newFolder(name){
  if(working||!page)return
  if(!valid(name))return note('use a short folder name · 1–14 characters')
  const path=group+'/'+name
  if(data.folders.some(d=>d.toLowerCase()===path.toLowerCase()))return note('name already taken')
  working=true
  try{
   if(mock)data.folders.push(path)
   else await call('folder',{folder:group,name})
   openPath(path)
  }catch(e){note(e.message);return}finally{working=false}
  await scan()
 }
 async function importFiles(files,folder){
  if(!files.length||working||!page||!data.folders?.includes(folder)||folder==='loops')return
  const id=epoch,mode=mock
  if(!mode&&!(await confirmAction('import '+files.length+' to '+folder+'?',files.map(f=>f.name).join('\n')+'\n\nexisting files will be kept. eject before leaving disk mode.')))return
  if(id!==epoch)return
  working=true;stop()
  let done=0,errors=[]
  try{
   for(const file of files){
    if(id!==epoch)break
    try{
     const name=file.name,stem=name.replace(/\.[^.]+$/,'')
     if(!/\.(aiff?|wav)$/i.test(name)||file.size>64000000||!valid(stem,folder==='clips'?14:42))throw Error('use wav or aiff · short name required')
     if(data.rows.some(f=>folderOf(f)===folder&&f.name.replace(/\.[^.]+$/,'').toLowerCase()===stem.toLowerCase()))throw Error('name already taken')
     note('reading '+name+'…')
     const raw=await file.arrayBuffer()
     if(id!==epoch)break
     if(mode){
      ctx??=new AudioContext()
      const audio=await ctx.decodeAudioData(raw)
      if(audio.duration>90||audio.numberOfChannels>2)throw Error('up to 90 seconds, mono or stereo')
      if(id!==epoch)break
      const pcm=audio.getChannelData(0).slice()
      if(audio.numberOfChannels===2){const right=audio.getChannelData(1);for(let i=0;i<pcm.length;i++)pcm[i]=(pcm[i]+right[i])/2}
      data.rows.push({id:'import'+(++seq),name,group:folder.split('/')[0],frames:pcm.length,rate:audio.sampleRate,pcm,path:folder+'/'+name,bytes:file.size})
     }else await call('drop',{name,folder,bytes:encode(new Uint8Array(raw))})
     done++;lastPath=(mode?'':'library/')+folder+'/'+name
    }catch(err){errors.push(file.name+' · '+err.message)}
   }
  }finally{working=false}
  if(id!==epoch){if(page)scan();return}
  if(done){openPath(folder);await scan()}
  note((mode?'demo · ':'')+done+' added to '+folder+(errors.length?' · '+errors.join(' / '):mode?' · temporary files only':' · eject to apply'))
 }
 let hover
 function unmark(){hover?.classList.remove('dmTarget');hover=null}
 for(const kind of ['dragover','drop','dragleave'])window.addEventListener(kind,e=>{
  if(!page)return
  e.preventDefault();e.stopImmediatePropagation()
  if(kind==='dragleave'){if(!e.relatedTarget)unmark();return}
  const target=e.target.closest('[data-folder]')
  unmark()
  if(!target){e.dataTransfer.dropEffect='none';if(kind==='drop')note('drop on clips, recordings or a folder in files');return}
  if(kind==='dragover'){e.dataTransfer.dropEffect='copy';hover=target;target.classList.add('dmTarget');return}
  return importFiles([...e.dataTransfer.files],target.dataset.folder)
 },true)
 function tape(p){
  const length=tapeLength(),bar=p.querySelector('.dmBar')||p
  transport(bar,'tape')
  el(bar,'span',tapeLabel(),'dmPush').id='tapeWaveStatus'
  button(bar,'back up tape ↗',()=>action('backup'))
  const ruler=el(p,'div','','dmRuler')
  for(let j=0;j<=10;j++)el(ruler,'span',clock(j*length/10))
  const [loop,a,b]=data.markers
  if(loop&&a>=0&&b>a&&b<=length*rate){const m=el(ruler,'i','','dmLoop');m.style.left=a/rate/length*100+'%';m.style.width=(b-a)/rate/length*100+'%';m.title='loop · '+clock(a/rate)+' – '+clock(b/rate)}
  const jump=e=>{focusDeck('tape');const r=e.currentTarget.getBoundingClientRect();seek((e.clientX-r.left)/r.width*length)}
  ruler.onclick=jump
  const lanes=el(p,'div'),regions=[]
  p._lights=tapeLights(regions)
  function selection(){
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
    const b=button(lane,'',e=>{if(data.indexed){e.stopPropagation();clip=j;focusDeck('tape');selection();pickCut(j);redraw();seek(start/rate)}},'dmClip')
    regions.push({start,end,lane:i,button:b,lit:false})
    if(data.indexed)dragSource(b,cutFile(j))
    b.dataset.cut=data.indexed?j:-1;b.title='track '+(i+1)+' · '+(data.indexed?'clip '+id+' · ':'')+clock(start/rate)+' – '+clock(end/rate)
    b.style.left=start/rate/length*100+'%';b.style.width=(end-start)/rate/length*100+'%'
    wave(el(b,'canvas'),f,start,end)
   })
  })
  selection();mix()
 }
 function draw(){
  if(!page)return
  const p=$(page);p.replaceChildren();p._move=null;p._select=null;p._layout=null;p._lights=null
  const head=el(p,'div','','dmBar');el(head,'h1',page)
  el(head,'span',mock?'demo · tape read only':data.rows?'op-1 / disk · tape read only':'offline')
  if(data.rows)tape(p)
  if(!mock){
   button(head,'refresh',()=>scan(true))
   if(data.rows)button(head,'eject ↗',()=>action('eject'))
  }
  if(!data.rows){
   const box=el(p,'div','','dmWelcome')
   el(box,'h2','connect in disk mode')
   el(box,'p','listen to the four tracks of your active tape. load library.knl before entering disk mode to browse clips, loops, recordings and files.')
   if(!inventory||offline)button(box,'try demo',()=>$('demo').click(),'black')
  }else{
   library(p)
   position()
  }
  el(p,'p','','dmNote').id='dmNotice'
  note(!data.rows?'waiting for an original op-1…':(mock?'demo · temporary library':(data.skipped?data.skipped+' files skipped · ':'')+'eject before leaving disk mode')+'   /   drop wav or aiff on a folder · drag a sound or tape clip to finder')
 }
 const tapeLabel=()=>data.indexed?data.clips.length+' clips':'raw tracks'
 // One native request in flight. Rotate lanes so a long first take cannot
 // hold up the other tracks. A tab change or refresh retires this scan.
 async function loadTape(id,force){
  const queue=tracks().map((f,i)=>({f,i})),progress=queue.map(()=>0)
  let failed=false
  while(queue.length&&page&&!mock&&id===epoch){
   if(working||playing){await new Promise(r=>setTimeout(r,150));continue}
   const item=queue.shift(),{f,i}=item
   try{
    const packet=await call('peaks',{id:f.id,force})
    if(id!==epoch||mock||!page)return
    const raw=atob(packet.peaks),bins=binsFor(f)
    for(let j=0;j<raw.length;j+=2)bins[packet.bin+j/2]=(raw.charCodeAt(j)+256*raw.charCodeAt(j+1))/32767
    const lo=packet.bin*256,hi=lo+raw.length*128
    for(const c of $(page).querySelectorAll('canvas')){
     if(!c._wave)continue
     const [file,start,end]=c._wave,at=file.source?file.start:0
     if((file.source||file)===f&&start+at<hi&&end+at>lo)wave(c,...c._wave)
    }
    progress[i]=packet.done?1:packet.progress
    if(!packet.done)queue.push(item)
   }catch(e){
    if(id!==epoch||mock||!page)return
    failed=true
    note('track '+(i+1)+' · '+e.message+' · refresh to retry')
   }
   const percent=Math.floor(100*progress.reduce((a,b)=>a+b,0)/progress.length)
   $('tapeWaveStatus').textContent=queue.length?'wave '+percent+'%':failed?'partial':tapeLabel()
  }
 }
 async function scan(force=false){
  if(working||!page)return
  const id=++epoch
  stop();chosen=null;clip=-1;offset=0;if(!mock)peakCache.clear();deckNow='tape';saved={tape:0,library:0}
  note('reading disk…')
  try{
   const result=mock?(demo??=simulation()):await call('scan')
   if(id!==epoch)return
   data=result;if(data.folders&&!data.folders.includes(group))group='';draw()
   if(!mock&&data.rows)void loadTape(id,force)
  }catch(e){if(id===epoch){data={};draw();note(e.message)}}
 }
 async function action(kind,params={}){
  if(working||!page)return
  const id=epoch
  stop()
  if(kind==='rename'&&!valid(params.name,['clips','loops'].includes(chosen.group)?14:42))return note('use a short name with letters, digits, spaces, dots, underscores or hyphens.')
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
     if(data.rows.some(f=>folderOf(f)===folderOf(chosen)&&f.name.toLowerCase()===name.toLowerCase()))throw Error('name already taken')
     chosen.name=name;chosen.path=folderOf(chosen)+'/'+name
    }
   }else result=await call(kind,params)
  }catch(e){note(e.message);return}finally{working=false}
  if(!page||!result){note('cancelled');return}
  if(['delete','rename','eject'].includes(kind)||id!==epoch)await scan()
  note((mock?'demo · ':'')+({backup:'tape backed up',export:'original exported',clip:'clip exported',delete:'deleted',rename:'renamed',import:'added to files',eject:'ejected · leave disk mode on your op-1'})[kind]+(!mock&&['rename','delete','import'].includes(kind)?' · eject before leaving disk mode':''))
 }
 window.diskActive=()=>page
 window.diskTab=id=>{
  ++epoch;++waveID;stop()
  if(page){$(page)._layout=null;$(page)._lights=null;$(page).replaceChildren()}
  page=id==='audio'?id:''
  data={};offset=0;chosen=null;clip=-1;muted.clear();solo=-1;filter=''
  if(!mock){demo=null;peakCache.clear()}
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
  if(['ArrowUp','ArrowDown'].includes(e.key)){e.preventDefault();$(page)._move?.(e.key==='ArrowUp'?-1:1)}
 })
})()
