(()=>{
 const trigger=document.getElementById('find')
 const panel=document.createElement('dialog')
 panel.id='site-search'
 panel.setAttribute('aria-label','search')
 panel.innerHTML='<form method="dialog"><input type="search" placeholder="search" aria-label="search" autofocus><button type="button" aria-label="close search">close ×</button></form><div></div>'
 document.body.append(panel)
 const input=panel.querySelector('input'), list=panel.querySelector('div')
 const entries=[...document.querySelectorAll('article[id],figure[id],.steps p[id],#install.chapter')].map(el=>{
   const label=el.querySelector('h3, strong, h2')
   const name=el.querySelector('h3 span:nth-child(2)')||label
   return {id:el.id,title:name?.textContent.trim()||el.id,text:(el.id+' '+(el.id==='install'&&el.matches('.chapter')?el.nextElementSibling.innerText:el.innerText)).toLowerCase()}
 })
 function filter(){
   const words=input.value.toLowerCase().trim().split(/\s+/)
   list.replaceChildren()
   for(const entry of entries){
     if(!words.every(word=>entry.text.includes(word)))continue
     const a=document.createElement('a')
     a.href='#'+entry.id
     a.textContent=entry.title
     a.onclick=()=>panel.close()
     list.append(a)
   }
   if(!list.children.length)list.textContent='no results'
   list.scrollTop=0
 }
 input.oninput=filter
 panel.querySelector('form').onsubmit=e=>{e.preventDefault();list.querySelector('a')?.click()}
 panel.querySelector('button').onclick=()=>panel.close()
 trigger.onclick=()=>{filter();panel.showModal();input.select()}
 document.addEventListener('keydown',e=>{
   if(e.key==='/'&&!document.querySelector('dialog[open]')&&!e.metaKey&&!e.ctrlKey){
     e.preventDefault();trigger.click()
   }
 })
})()
