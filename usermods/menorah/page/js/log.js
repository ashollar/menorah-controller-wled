/* Advanced: the log */
/* the log, newest on top. On the controller, presses on real remotes come from the menorah itself (see heard). at = when it happened */
const LOG=[];let logK='all',logP=false,logW=null;
const logUi=()=>{const L=LOG.filter(e=>logK==='all'||e.k===logK);for(const b of $('lf').children)b.setAttribute('aria-pressed',b.dataset.k===logK);$('lp').textContent=logP?tr('Resume'):tr('Pause');press('lp',logP);$('lc').disabled=$('lx').disabled=!LOG.length;
  $('lg').innerHTML=L.map(e=>`<div><time>${e.t}</time><span class="${e.k}">${esc(e.m)}</span></div>`).join('')||`<p class="soft">${logK==='remote'?tr('No remote presses yet. Press any button on the remote.'):tr('Nothing here yet.')}</p>`};
const log=(k,m,at=Date.now())=>{if(logP)return;const i=LOG.findIndex(e=>e.at<=at);LOG.splice(i<0?LOG.length:i,0,{at,t:new Date(at).toTimeString().slice(0,8),k,m});if(LOG.length>200)LOG.pop();if(!$('advp').hidden)logUi()};
/* writes down whatever changed since last time, whoever changed it */
const watch=()=>{const f=by[S.fx],n={Lights:S.on?tr('on'):tr('off'),Effect:f.name,'Night':S.night,Brightness:S.bri*20+'%',Theme:nameC(),'Color A':hex(S.live[0]),"Color B":hex(S.live[1]),Speed:pct(tune(S.fx)[0]),Intensity:pct(tune(S.fx)[1]),Timer:tr({sun:'at sunset',24:'every 24 hours',date:'by date',off:'by hand'}[S.mode]),Delay:S.delay,'Saving power':tr({off:'off',eco:'eco'}[S.eco]),Remotes:tr(S.lockR?'locked':'unlocked'),'Box buttons':tr(S.lockB?'locked':'unlocked')},w=logW;logW=n;if(!w)return;
  for(const k in n)if(n[k]!==w[k]&&n[k]!==''&&!((k==='Speed'||k==='Intensity')&&n.Effect!==w.Effect))log('change',`${tr(k)}: ${w[k]===''?'':w[k]+(lang==='he'?' ← ':' → ')}${n[k]}`)};
$('lf').onclick=e=>{const k=e.target.dataset.k;if(k){logK=k;logUi();$('lg').scrollTop=0}};$('lp').onclick=()=>{logP=!logP;logUi()};$('lx').onclick=()=>{LOG.length=0;logUi()};
$('lc').onclick=async()=>{const t=LOG.filter(e=>logK==='all'||e.k===logK).map(e=>`${e.t}  ${e.k.padEnd(7)} ${e.m}`).join('\n');let ok=false;try{await navigator.clipboard.writeText(t);ok=true}catch(e){const a=document.createElement('textarea');a.value=t;document.body.append(a);a.select();try{ok=document.execCommand('copy')}catch(e){}a.remove()}$('lc').textContent=ok?tr('Copied'):tr("Can't copy here");setTimeout(()=>$('lc').textContent=tr('Copy'),2000)};
/* the log that the menorah keeps on its chip, see firmware/logbook.h. The same as 4.3.2.1/logbook */
for(const b of document.querySelectorAll('[data-book]'))b.onclick=async()=>{if(!DEV)return toast(tr('Preview only: the file downloads from the menorah itself'),null);b.disabled=true;
  try{const name=`menorah-log-${new Date().toLocaleDateString('en-CA')}.txt`;getFile('/logbook?dl='+encodeURIComponent(name),name);toast(tr('Log downloaded'),null)}
  catch(e){toast(tr("The log didn't come through. Try again."),null)}b.disabled=false};
/* more detail in the menorah's own log for 24 hours, see detailed() in firmware/requests.h. ld = seconds left from the menorah, -1 = off */
let ld=-1,ldAt=0;
const ldLeft=()=>ld<0?-1:Math.max(0,ld-((performance.now()-ldAt)/1000|0));
const ldUi=()=>{const on=ld>=0;press('ldb',on);$('lds').textContent=on?_`On, ${Math.max(1,Math.ceil(ldLeft()/3600))} hours left`:''};
const ldTake=v=>{if(v===undefined)return;const was=ld;ld=v;ldAt=performance.now();if((was<0)!==(v<0)||!$('advp').hidden)ldUi()};
$('ldb').onclick=async()=>{if(!DEV)return toast(tr('Preview only: the file downloads from the menorah itself'),null);const on=ld<0;try{await ask({method:'POST',body:new URLSearchParams({ld:on?1:0})});ldTake(on?86400:-1);log('system',tr(on?'More detail in the log: on':'More detail in the log: off'))}catch(e){toast(tr(LOST),null)}};
