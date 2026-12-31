/* One place for every message that lies over the page. One at a time, the most urgent first, the next one when it is closed */
/* popSet(id, message) puts one up, popSet(id) takes it away again, also while it shows. message = {rank: higher comes first, key: closed stays closed until this is another one, code, title, text, list: [heading, lines], bad: 1 = a yellow border, buttons: [[text, what it does, 1 = the main one], ...], shut: what happens when it is closed without a button} */
const POP=new Map,popShut={};let popAt=null;
const popClose=()=>{popAt=null;if($('po').open)$('po').close()};
const popUi=()=>{const other=[...document.querySelectorAll('dialog[open]')].some(d=>d.id!=='po');let best=null;if(!other&&!upping&&!test)for(const[id,p]of POP)if(popShut[id]!==p.key&&(!best||p.rank>best[1].rank))best=[id,p];
  if(!best)return popClose();const[id,p]=best,is=JSON.stringify([id,p.key,p.code,p.title,p.text,p.list,p.buttons.map(b=>b[0])]);if(is===popAt&&$('po').open)return;popAt=is;
  $('po').dataset.id=id;$('po').className=p.bad?'bad':'';$('poc').textContent=p.code?_`Code ${p.code}`:'';$('pot').textContent=p.title;$('pox').textContent=p.text;$('pol').innerHTML=p.list?.[1].length?`<b>${esc(p.list[0])}</b><ul>${p.list[1].map(t=>`<li>${esc(t)}</li>`).join('')}</ul>`:'';
  $('por').innerHTML=p.buttons.map((b,i)=>`<button data-k="${i}"${b[2]?' class="go"':''}>${esc(b[0])}</button>`).join('');if(!$('po').open)$('po').showModal()};
const popSet=(id,p)=>{if(p)POP.set(id,p);else if(!POP.delete(id))return;else delete popShut[id];popUi()};
const popShutNow=()=>{const id=$('po').dataset.id,p=POP.get(id);if(p)popShut[id]=p.key;return p};
$('por').onclick=e=>{const k=e.target.dataset.k;if(k==null)return;const p=popShutNow();popClose();p?.buttons[k][1]?.();popUi()};
$('po').onclose=()=>{if($('po').open||!popAt)return; /* this comes a moment late: we closed it, or the next one is there already */
  popShutNow()?.shut?.();popAt=null;setTimeout(popUi,50)}; /* the phone's back button, or Escape */
setInterval(popUi,1000);

/* what is wrong, as messages. How bad it is and whether someone has seen it already comes from the menorah, so every phone shows the same. The words are in current.js */
/* Got it = this one is known: no message anymore on any phone, and the box doesn't flash for it. It comes back when something else is wrong with it */
const seenIt=L=>ask({method:'POST',body:new URLSearchParams({seen:L.join()})}).catch(()=>toast(tr(LOST),null));
const goLog=()=>{if(pg!=='help'){if(pg==='home')open('set');if(pg==='adv')show('set',true);open('help')}$('hs').scrollIntoView({block:'center'})};
/* a part that is missing or stopped only after some seconds, it may need a moment */
let missAt=0;const errorsUi=()=>{if(!DEV||!link)return;const c=cur,L=c.es.filter(e=>ERR[e[0]]&&!e[2]),miss=L.some(e=>e[0]===301||e[0]===302);missAt=miss?missAt||Date.now():0;
  for(const code in ERR){const i=L.findIndex(e=>e[0]===+code),e=L[i];if(!e||((e[0]===301||e[0]===302)&&Date.now()-missAt<6000)){popSet('e'+code);continue}const[title,text]=errText(e),lv=e[1];
    popSet('e'+code,{rank:(lv===3?100:lv===2?60:50)-i/100,key:e[3]+(lv===3?':'+c.ac:''),code:'E'+code,title:tr(title),text,...(e[0]===206?{list:[tr('Dead LEDs'),deadList()]}:{}),bad:1,buttons:[...(e[0]===102?[[tr('Start again'),startAgain,1],[tr('Close')]]:lv===3?[[tr('OK'),null,1]]:lv===2||e[0]===207?[[tr('Got it'),()=>seenIt([e[0]]),1]]:[[tr('OK'),null,1],[tr("Don't show this again"),()=>seenIt([e[0]])]]),...([102,206,207,305].includes(e[0])?[]:[[tr('Get the log'),goLog]])]})}
  popSet('battery',c.fl&4&&S.bt[0]!=='1'&&!S.noBat?{rank:20,key:1,title:tr('Does this menorah run on a battery?'),text:tr('It looks like it. Tell it which one, and the app shows how long it lasts.'),buttons:[[tr('Yes, set it up'),()=>document.querySelector('[data-src="1"]').click(),1],[tr('No, a power supply'),()=>{S.noBat=1;ui()}]]}:null)};
setInterval(errorsUi,1000);
