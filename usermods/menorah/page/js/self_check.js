/* Advanced: the full self-check. Settings: the alarm when a branch is taken. The menorah does both by itself, see firmware/self_check.h and alarm.h */
/* chk: at = percent, -1 = it doesn't run. auto = the very first start of a new menorah: then nobody can stop it. of = which result is on the menorah. res = that result, from /check */
let chk={at:-1,auto:0,of:0},res=null,resOf=0;
const checkTake=(at,auto,of)=>{if(of!==resOf){resOf=of;res=null;if(of)ask({},'/check').then(t=>{res=JSON.parse(t);ui()}).catch(()=>{resOf=0})}
  const was=chk;chk={at,auto,of};if(was.at!==at||was.auto!==auto||was.of!==of)setTimeout(ui)};
const checkSay=v=>{if(!DEV)return toast(tr('Only on the menorah itself'),null);return ask({method:'POST',body:new URLSearchParams({check:v})}).catch(()=>toast(tr(LOST),null))};
/* colors: one bit for red, green, blue, white */
const deadList=()=>{if(!res?.ok)return[];const all=res.dead.some(d=>d[2]&8)?15:7,by_={};for(const[s,p,c]of res.dead)(by_[s]??=[]).push(p+(c===all?'':` (${['red','green','blue','white'].filter((q,i)=>c>>i&1).map(q=>tr(q)).join(', ')})`));
  const L=Object.keys(by_).map(s=>`${SEC[s]?.n}: ${by_[s].join(', ')}`);if(res.n>res.dead.length)L.push(_`And ${res.n-res.dead.length} more.`);return L};
const checkUi=()=>{const on=chk.at>=0,no=DEV&&sense.mv<0,T=res?.ok?res:null,dead=deadList();
  $('fk1').hidden=!on&&!no;$('fk1').textContent=on?(chk.auto?tr('A new menorah checks itself at its first start.')+' ':'')+_`${chk.at}% done`:no?tr('It needs the power meter in the box, and there is none.'):'';
  $('fk2').hidden=!on;$('fk2').value=Math.max(0,chk.at);$('fk3').hidden=on;$('fk3').disabled=no;$('fk4').hidden=!on||!!chk.auto;$('fk5').hidden=on||!T;
  const L=T?T.rows.filter(r=>SEC[r[0]]):[];$('fk6').hidden=on||!L.some(r=>r[1]>0&&r[1]!==lenOf(r[0]));if(on||!T)return;
  $('fk5').innerHTML=`<p>${T.at?_`Last self-check: ${when(T.at,{month:'short',day:'numeric',hour:'numeric',minute:'2-digit'})}.`:tr('The last self-check:')} ${dead.length?'':tr('No dead LEDs.')}</p>${dead.length?`<b>${tr('Dead LEDs')}</b><ul>${dead.map(t=>`<li>${esc(t)}</li>`).join('')}</ul>`:''}
    <details><summary>${tr('Strip lengths')}</summary><table><tr><th>LEDs</th><th>${tr('Found')}</th><th>${tr('Set now')}</th></tr>${L.map(r=>`<tr><th>${SEC[r[0]].n}</th><td>${r[1]||'–'}${r[2]?` / ${r[2]}`:''}</td><td>${lenOf(r[0])}</td></tr>`).join('')}</table>${L.some(r=>r[2])?`<p class="soft">${tr('Two numbers: one of the two strips there is shorter. That is fine.')}</p>`:''}</details>`};
$('fk3').onclick=()=>checkSay(1);$('fk4').onclick=()=>checkSay(0);$('fk6').onclick=async()=>{await checkSay(2);if(DEV)toast(tr('The lengths are saved'),null)};
const alarmUi=()=>{press('va2',!!S.va);$('va2').textContent=S.va?tr('Turn the alarm off'):tr('Turn the alarm on');$('va1').textContent=DEV&&sense.mv<0?tr('It needs the power meter in the box, and there is none.'):S.va?tr('The alarm is on.'):tr('The alarm is off.')};
$('va2').onclick=()=>{S.va=S.va?0:1;ui()};
