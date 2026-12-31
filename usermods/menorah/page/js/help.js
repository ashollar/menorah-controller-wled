/* Troubleshooting, inside Settings: what is wrong, what is set in a way that looks broken, and what to do about it */
/* what can confuse someone: [is it so, what to say, the button, what it does] */
const CONFUSING=()=>[
  [!S.on,tr('The lights are off.'),tr('Turn on'),()=>S.on=1],
  [S.on&&!S.bri,tr('The brightness is 0%. Only the bulbs light.'),tr('Full brightness'),()=>S.bri=5],
  [S.on&&S.bri>0&&S.bri<3,_`The brightness is ${S.bri*20}%.`,tr('Full brightness'),()=>S.bri=5],
  [S.eco==='eco',tr('Power save is on. It can turn the lights down or off by itself.'),tr('Turn it off'),()=>S.eco='off'],
  [S.mode==='sun'&&DEV&&sense.uv<0,tr('The night moves on at sunset, but the box has no light sensor. So it never does.'),tr('Every 24 hours'),()=>S.mode='24'],
  [S.mode==='sun'&&DEV&&sense.uv>=0&&!S.sun,tr('The night moves on at sunset, but nobody set how dark that is. So it never does.'),tr('Every 24 hours'),()=>S.mode='24'],
  [S.mode==='date'&&DEV&&!clk.now,tr('The night goes by the date, but the menorah does not know the date yet. This phone tells it.')],
  [S.mode==='off',tr('The night only moves on by hand.')],
  [S.lockR,tr('The remotes are locked.'),tr('Unlock'),()=>S.lockR=0],
  [!S.lockR&&S.pair.length>0,tr('Only paired remotes work. Another remote does nothing.')],
  [S.lockB,tr('The buttons on the box are locked.'),tr('Unlock'),()=>S.lockB=0],
  [demo,tr('The effects change by themselves.'),tr('Stop'),()=>demoStop()],
  [chk.at>=0,tr('The self-check runs. Until it is done, the menorah is nearly dark, and buttons do nothing.')],
  [DEV&&one,tr('Only one strip is connected, for testing.')]].filter(q=>q[0]);
let helpWas='';
const helpUi=()=>{alarmUi();const L=cur.es.filter(e=>ERR[e[0]]),q=CONFUSING(),is=JSON.stringify([lang,q.map(x=>[x[1],x[2]]),L.map(e=>[e,errText(e)]),deadList(),DEV&&link]);if(is===helpWas)return;helpWas=is;
  $('he').innerHTML=L.map(e=>{const[t,x]=errText(e);return`<div class="${e[1]===3?'warn':''}" style="display:block;margin-bottom:10px"><b>${esc(tr(t))}</b> <small class="soft">E${e[0]}</small><br>${esc(x)}${e[0]===206?`<br>${deadList().map(esc).join('<br>')}`:''}</div>`}).join('')||`<p>${DEV&&!link?tr(LOST):tr('The menorah finds nothing wrong.')}</p>`;
  $('hq').innerHTML=q.map((x,i)=>`<div class="row" style="justify-content:space-between;flex-wrap:nowrap;margin-bottom:8px"><span>${esc(x[1])}</span>${x[2]?`<button data-q="${esc(x[1])}">${esc(x[2])}</button>`:''}</div>`).join('')||`<p>${tr('Nothing like that.')}</p>`};
$('hq').onclick=e=>{const t=e.target.dataset.q,q=t&&CONFUSING().find(x=>x[1]===t);if(q?.[3]){q[3]();ui()}};
$('hr1').onclick=()=>DEV?startAgain():toast(tr('Only on the menorah itself'),null);$('hr2').onclick=()=>$('hb').click();
/* one file with everything someone needs to help. No Wi-Fi names, no passwords: the names are cut out of the status here, the log never has them */
$('hs1').onclick=async()=>{if(!DEV)return toast(tr('Preview only: the file downloads from the menorah itself'),null);const b=$('hs1');b.disabled=true;
  const get=async(to,ms=6000)=>{const c=new AbortController(),w=setTimeout(()=>c.abort(),ms);try{const q=await fetch(to,{cache:'no-store',signal:c.signal});if(!q.ok)throw 0;return await q.text()}finally{clearTimeout(w)}},json=async to=>{try{return JSON.parse(await get(to))}catch(e){return null}};
  try{const now=await json('/menorah');if(!now)throw 0;for(const k of['wn','wa'])delete now[k];
    const f={what:'Beams of Light menorah support file',made:new Date().toISOString(),version:now.ver,errors:now.es,setup:setupFile(),status:now,calibration:await json('/currents'),check:await json('/check'),log:null};try{f.log=(await get('/logbook',30000)).split('\n')}catch(e){}
    const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([JSON.stringify(f,null,1)+'\n'],{type:'application/json'}));a.download=`menorah-support-${new Date().toLocaleDateString('en-CA')}.json`;document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(a.href),60000);toast(f.log?tr('Support file downloaded'):tr('Support file downloaded, but without the log'),null)}
  catch(e){toast(tr("The file didn't come through. Try again."),null)}b.disabled=false};
setInterval(()=>{if(pg==='help')helpUi()},1000);
