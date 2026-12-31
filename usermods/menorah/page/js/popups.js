/* One place for every message that lies over the page. One at a time, the most urgent first, the next one when it is closed */
/* popSet(id, message) puts one up, popSet(id) takes it away again, also while it shows. message = {rank: higher comes first, key: closed stays closed until this is another one, code, title, text, list: [heading, lines], bad: 1 = a yellow border, buttons: [[text, what it does, 1 = the main one], ...], shut: what happens when it is closed without a button} */
const POP=new Map,popShut={};let popAt=null,popBusy=false;
const popClose=()=>{if($('po').open){popBusy=true;$('po').close();popBusy=false}popAt=null};
const popUi=()=>{const other=[...document.querySelectorAll('dialog[open]')].some(d=>d.id!=='po');let best=null;if(!other&&!upping&&!test)for(const[id,p]of POP)if(popShut[id]!==p.key&&(!best||p.rank>best[1].rank))best=[id,p];
  if(!best)return popClose();const[id,p]=best,is=JSON.stringify([id,p.key,p.code,p.title,p.text,p.list,p.buttons.map(b=>b[0])]);if(is===popAt&&$('po').open)return;popAt=is;
  $('po').dataset.id=id;$('po').className=p.bad?'bad':'';$('poc').textContent=p.code?_`Code ${p.code}`:'';$('pot').textContent=p.title;$('pox').textContent=p.text;$('pol').innerHTML=p.list?.[1].length?`<b>${esc(p.list[0])}</b><ul>${p.list[1].map(t=>`<li>${esc(t)}</li>`).join('')}</ul>`:'';
  $('por').innerHTML=p.buttons.map((b,i)=>`<button data-k="${i}"${b[2]?' class="go"':''}>${esc(b[0])}</button>`).join('');if(!$('po').open)$('po').showModal()};
const popSet=(id,p)=>{if(p)POP.set(id,p);else if(!POP.delete(id))return;else delete popShut[id];popUi()};
const popShutNow=()=>{const id=$('po').dataset.id,p=POP.get(id);if(p)popShut[id]=p.key;return p};
$('por').onclick=e=>{const k=e.target.dataset.k;if(k==null)return;const p=popShutNow();popClose();p?.buttons[k][1]?.();popUi()};
$('po').onclose=()=>{if(popBusy)return;popShutNow()?.shut?.();popAt=null;setTimeout(popUi,50)}; /* the phone's back button, or Escape */
setInterval(popUi,1000);

/* what is wrong, as messages. The codes are in docs/error-codes.md and in the log on the chip. Never use a number twice */
/* S.mute = codes that this phone doesn't want to see again */
const muted=c=>(S.mute||[]).includes(c),muteIt=L=>{S.mute=[...new Set([...(S.mute||[]),...L])];ui()},OKAY=()=>[tr('OK'),null,1];
const goLog=()=>{if(pg==='home')open('set');$('sw').scrollIntoView({block:'center'})};
let missAt=0;const errorsUi=()=>{if(!DEV||!link)return;const c=cur,[code,title]=wrongOf(c);
  popSet('error',code&&!muted(code)?{rank:severe(c)?100:60,key:code+':'+c.an+':'+c.ac,code:'E'+code,title:tr(title),text:wrongText(c),bad:1,buttons:c.fl&8?[[tr('Start again'),startAgain,1],[tr('Close')]]:[OKAY(),[tr('Get the log'),goLog],...(code===204?[[tr("Don't show this again"),()=>muteIt([204])]]:[])]}:null);
  const L=badL?secs().filter(i=>badL>>i&1).map(i=>SEC[i].n):[];popSet('lines',L.length?{rank:70,key:badL,code:'E305',title:tr('A data line could not start'),text:_`${L.join(', ')}: pick another pin, in Advanced.`,bad:1,buttons:[OKAY()]}:null);
  popSet('clock',clk.chip===1&&!muted(303)?{rank:40,key:1,code:'E303',title:tr("The clock's battery is empty"),text:tr('The menorah forgets the time when the plug comes out. Change the small round battery in the box (CR2032).'),bad:1,buttons:[OKAY(),[tr("Don't show this again"),()=>muteIt([303])]]}:null);
  /* parts that are not there. Only after some seconds, they need a moment after the start */
  const M=[[301,'Power meter',sense.mv<0&&!(c.fl&32)],[302,'Clock chip',!clk.chip],[304,'UV sensor',sense.uv<0]].filter(m=>m[2]&&!muted(m[0]));if(!M.length)missAt=0;else missAt=missAt||Date.now();
  popSet('parts',M.length&&Date.now()-missAt>6000?{rank:50,key:M.map(m=>m[0]).join(),code:M.map(m=>'E'+m[0]).join(', '),title:tr('Parts not found'),text:tr('These parts in the box do not answer. Without them the menorah still lights, but it knows less.'),list:[tr('Not found'),M.map(m=>tr(m[1]))],bad:1,buttons:[OKAY(),[tr("This menorah doesn't have them"),()=>muteIt(M.map(m=>m[0]))]]}:null);
  popSet('battery',c.fl&4&&S.bt[0]!=='1'&&!S.noBat?{rank:20,key:1,title:tr('Does this menorah run on a battery?'),text:tr('It looks like it. Tell it which one, and the app shows how long it lasts.'),buttons:[[tr('Yes, set it up'),()=>document.querySelector('[data-src="1"]').click(),1],[tr('No, a power supply'),()=>{S.noBat=1;ui()}]]}:null)};
setInterval(errorsUi,1000);
