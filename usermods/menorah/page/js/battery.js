/* Settings: the battery, and power save. The menorah does what the schedule says (firmware/saving.h), here it is set, and how long a battery lasts is worked out */
/* S.ps = the schedule and S.bt = the battery, as text, the same as in firmware/settings.h. on = lights, l = brightness 0-5, b = bulbs, at = minutes after midnight */
const psRead=t=>{const[h,...r]=t.split(';'),[a,b]=h.split(',').map(Number),row=(v,k)=>{const n=v.split('.').map(Number);return k<3?{on:n[0],l:n[1],b:n[2]}:{at:n[0],on:n[1],l:n[2],b:n[3]}},L=r.map(row);return{timed:a,hours:b,part:L.slice(0,3),time:L.slice(3)}};
const psText=p=>[p.timed+','+p.hours,...p.part.map(r=>[r.on,r.l,r.b].join('.')),...p.time.map(r=>[r.at,r.on,r.l,r.b].join('.'))].join(';');
const BATS=['LiFePO4','Lithium-ion','Lead-acid (AGM, gel, car)'],LEFT=[[10,20,30],[10,20,30],[50,60,70]]; /* percent that stays in the battery, for each protection level */
/* custom (Aharon, Jan 1): the owner's own percent, 5 to 95, the fifth part of S.bt. Less than Low keeps for that type warns, because it can damage the battery for good */
const KEEP=[5,95],keepOf=(chem,prot,own)=>prot===3?own:LEFT[chem][prot];
/* pow = from poll(): sn = minutes since nightfall, -1 day, -2 not known. nf = minutes until the next one, -1 = the sensor decides. lm = the menorah's clock, minutes, -1 = not known.
   ed = what the strips take in this effect at 100%, on average, er = 1: that is from how it looks now. eb = tonight's bulbs, ei = all dark. mA, -1 = not known */
let pow={sn:-2,nf:-1,lm:-1,ed:-1,er:0,eb:-1,ei:-1};
const nightLong=()=>+S.tunes.split(',')[16],rowTakes=r=>r.on?pow.ei+pow.ed*r.l/5+(r.b?pow.eb:0):0;
/* the day as pieces of [row, minutes], from nightfall or from midnight, and where in it we are now. now = -1: nobody can know, so only the average counts */
const dayParts=p=>{if(p.timed){const T=p.time,L=T.map((r,i)=>[i+3,(T[i+1]?.at??1440)-r.at]);if(T[0].at)L.unshift([T.length+2,T[0].at]);return{L,now:pow.lm}}
  const n=nightLong()*60,x=Math.min(p.hours*60,n);return{L:[[1,x],[2,n-x],[0,1440-n]],now:(S.mode==='24'||S.mode==='date')&&pow.nf>=0?(1440-pow.nf)%1440:-1}};
const rowIs=(p,i)=>i<3?p.part[i]:p.time[i-3],average=(p,L)=>L.reduce((a,[i,m])=>a+rowTakes(rowIs(p,i))*m,0)/1440;
/* hours until the battery is down to what the protection level keeps. Infinity = it takes nothing */
const lasts=(p,D,mAh)=>{const avg=average(p,D.L);if(!avg)return Infinity;if(D.now<0)return mAh/avg;const day=avg*24,whole=Math.max(0,Math.floor(mAh/day)-1);let left=mAh-whole*day,h=whole*24,k=0,m=D.now;while(m>=D.L[k][1]){m-=D.L[k][1];k=(k+1)%D.L.length}
  for(;;){const[i,len]=D.L[k],a=rowTakes(rowIs(p,i)),t=(len-m)/60;if(a*t>=left&&a)return h+left/a;left-=a*t;h+=t;m=0;k=(k+1)%D.L.length}};
const longText=h=>h===Infinity||h>24*365?tr('more than a year'):h<48?_`${Math.floor(h)} hours`:_`${Math.floor(h/24)} days and ${Math.floor(h%24)} hours`,clockText=m=>String(m/60|0).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
const rowNowIs=p=>{if(p.timed){if(pow.lm<0)return-1;let k=p.time.length-1;p.time.forEach((r,i)=>{if(r.at<=pow.lm)k=i});return k+3}return pow.sn===-2?-1:pow.sn<0?0:pow.sn<p.hours*60?1:2};
let psDrawn='';
const powRows=p=>{const key=S.ps+lang;if(key===psDrawn)return;psDrawn=key;const f=document.activeElement?.dataset?.pk;
  const one=(r,i)=>`<div class="pr" data-r="${i}"><div data-now="${tr('Now')}">${i>2?`<input type="time" data-pk="${i}t" value="${clockText(r.at)}" aria-label="${tr('From')}">${p.time.length>1?`<button type="button" data-pk="${i}x">${tr('Remove')}</button>`:''}`:i===1?`<span>${tr('Night, hours after nightfall')}</span><select data-pk="1h" aria-label="${tr('Night, hours after nightfall')}">${Array.from({length:14},(_,h)=>`<option${h+1===p.hours?' selected':''}>${h+1}</option>`).join('')}</select>`:tr(i?'Late night':'Day')}</div>
    <button type="button" data-pk="${i}p" aria-pressed="${!!r.on}" aria-label="${tr('Power')}">${tr(r.on?'On':'Off')}</button><select class="sel" data-pk="${i}l" aria-label="${tr('Brightness')}"${r.on?'':' disabled'}>${[5,4,3,2,1,0].map(l=>`<option value="${l}"${l===r.l?' selected':''}>${l*20}%</option>`).join('')}</select><button type="button" data-pk="${i}b" aria-pressed="${!!(r.on&&r.b)}" aria-label="${tr('Bulbs')}"${r.on?'':' disabled'}>${tr(r.b?'On':'Off')}</button><output data-a="${i}"></output></div>`;
  $('ba6').innerHTML=`<div class="ph">${['Power','Brightness','Bulbs','Current'].map(t=>`<span>${tr(t)}</span>`).join('')}</div>`+(p.timed?p.time.map((r,i)=>one(r,i+3)):p.part.map(one)).join('');if(f)$('ba6').querySelector(`[data-pk="${f}"]`)?.focus()};
const powUi=()=>{const p=psRead(S.ps),[used,chem,cap,prot,own]=S.bt.split(',').map(Number),known=pow.ei>=0&&pow.ed>=0,on=S.eco==='eco',keeps=keepOf(chem,prot,own),set=(q,v)=>document.querySelectorAll(q).forEach(b=>b.setAttribute('aria-pressed',Object.values(b.dataset)[0]===v));
  set('[data-src]',String(used));set('[data-pt]',String(prot));set('[data-ps]',String(p.timed));set('[data-e]',S.eco);$('ba1').hidden=!used;$('ba7').hidden=!p.timed||p.time.length>5;
  for(const e of[$('ba2'),$('ba9')])if(e.dataset.l!==lang){e.dataset.l=lang;const v=e.value;e.innerHTML=(e.id==='ba9'?`<option value="">${tr('Choose')}</option>`:'')+BATS.map((b,i)=>`<option value="${i}">${tr(b)}</option>`).join('');e.value=v}
  $('bak').hidden=prot!==3;if(prot===3&&$('bakv')!==document.activeElement)$('bakv').value=own;keepWarn(used,chem,prot,own);if($('ba2')!==document.activeElement)$('ba2').value=chem;if($('ba3')!==document.activeElement)$('ba3').value=cap/10;$('ba4').textContent=_`${keeps}% stays in the battery. For now this only counts for how long it lasts, the menorah doesn't turn off by itself at that point.`;
  const uvOff=!S.sun||sense.uv<0;$('ba5').textContent=p.timed?DEV&&pow.lm<0?tr("The menorah doesn't know the time yet, so nothing happens."):tr('Each one lasts until the next.'):S.mode==='24'?tr('Each round of the 24-hour timer begins with the night.'):S.mode==='date'?tr('The night begins when the candles are lit.'):!DEV||pow.sn>-2?tr('Day and night come from the UV sensor.'):uvOff?tr('Needs the UV sensor, and how dark it has to be, on the Advanced page. Until then nothing happens.'):tr('The sensor needs 10 minutes after the start to be sure.');
  powRows(p);const is=on?rowNowIs(p):-1;for(const r of $('ba6').querySelectorAll('.pr'))r.classList.toggle('now',+r.dataset.r===is);
  for(const e of $('ba6').querySelectorAll('[data-a]')){const r=rowIs(p,+e.dataset.a);e.textContent=!r.on?amps(0)+' A':known?amps(rowTakes(r))+' A':'–'}
  const D=dayParts(p),n=nightLong(),mAh=cap*(100-keeps),say=[];
  if(!known)say.push(!DEV?tr('The numbers only show on the menorah itself.'):sense.mv<0?tr('How much it takes only shows with a power meter.'):pow.ei<0?tr('Measure the current once first, on the Advanced page.'):tr('Play this effect for a few seconds, with the lights on, to measure it.'));
  else{if(!on){const all={on:1,l:S.bri,b:1};say.push(_`Power save is off: about ${amps(rowTakes(all))} A all the time.`+(used?' '+_`A full battery lasts ${longText(mAh/Math.max(1,rowTakes(all)))}.`:''))}
    say.push(`<b>${_`Average with this schedule: ${amps(average(p,D.L))} A.`}${used?' '+_`A full battery lasts ${longText(lasts(p,D,mAh))}.`:''}</b>`);
    say.push(_`Based on live effect: ${by[S.fx].name}`+(pow.er?'':' · '+tr('measuring, this is from the last time')));
    say.push(p.timed?pow.lm<0?tr('Counted for whole days, by your times.'):_`Counted from now, ${clockText(pow.lm)}, by your times.`:D.now<0?_`Assuming ${n} h night / ${24-n} h day`:_`Assuming ${n} h night / ${24-n} h day, counted from now. The next night begins in ${clockText(pow.nf)} hours.`)}
  const h=say.map((t,i)=>`<p${t[0]==='<'?'':' class="soft"'}>${t}</p>`).join('');if($('ba8').dataset.h!==h){$('ba8').dataset.h=h;$('ba8').innerHTML=h}};
const powTake=v=>{if(JSON.stringify(v)!==JSON.stringify(pow)){pow=v;powUi()}};
const psSet=f=>{const p=psRead(S.ps);if(f(p)!==false)S.ps=psText(p);psDrawn='';ui()},btSet=(i,v)=>{const L=S.bt.split(',');L[i]=v;S.bt=L.join();ui()};
$('ba6').onclick=e=>{const k=e.target.closest('button')?.dataset.pk;if(!k)return;const i=parseInt(k);psSet(p=>{const r=rowIs(p,i);if(k.endsWith('p'))r.on=+!r.on;else if(k.endsWith('b'))r.b=+!r.b;else p.time.splice(i-3,1)})};
$('ba6').onchange=e=>{const k=e.target.dataset.pk,i=parseInt(k),v=e.target.value;psSet(p=>{if(k==='1h')p.hours=+v;else if(k.endsWith('l'))rowIs(p,i).l=+v;else{const[a,b]=v.split(':').map(Number),at=a*60+b;if(isNaN(at))return false;if(p.time.some((r,j)=>j!==i-3&&r.at===at)){toast(tr('There is already one at that time'),null);return false}p.time[i-3].at=at;p.time.sort((x,y)=>x.at-y.at)}})};
$('ba7').onclick=()=>psSet(p=>{let at=(p.time[p.time.length-1].at+60)%1440;while(p.time.some(r=>r.at===at))at=(at+30)%1440;p.time.push({at,on:1,l:5,b:1});p.time.sort((x,y)=>x.at-y.at)});
document.querySelectorAll('[data-ps]').forEach(b=>b.onclick=()=>psSet(p=>{p.timed=+b.dataset.ps}));
/* protection: Low, Medium, High, or Custom with its own percent. Custom starts at what Low keeps, and always says once what it risks */
const btProt=(prot,own)=>{const L=S.bt.split(',').slice(0,4);L[3]=prot;if(+prot===3)L.push(own);S.bt=L.join();ui()};
document.querySelectorAll('[data-pt]').forEach(b=>b.onclick=()=>{const[,chem,,prot,own]=S.bt.split(',').map(Number);if(b.dataset.pt!=='3')return btProt(b.dataset.pt);if(prot===3)return;btProt(3,LEFT[chem][0]);
  popSet('keep1',{rank:40,key:Date.now(),bad:1,title:tr('Your own protection level'),text:tr('Running a battery lower than its maker allows can damage it for good, and it may not take a full charge again. Keep at least 10% in LiFePO4 and lithium-ion batteries, and at least 50% in lead-acid ones.'),buttons:[[tr('I understand'),null,1]]})});
$('bakv').onchange=e=>{const v=Math.round(+e.target.value);e.target.blur();if(!(v>=KEEP[0]&&v<=KEEP[1])){toast(_`Type a number from ${KEEP[0]} to ${KEEP[1]}.`,null);return ui()}btProt(3,v)};
/* below what Low keeps for this type: a warning, once for every number */
const keepWarn=(used,chem,prot,own)=>{const low=LEFT[chem][0];popSet('keep2',used&&prot===3&&own<low?{rank:40,key:chem+':'+own,bad:1,title:tr('This can damage your battery'),text:_`Keeping only ${own}% in a ${tr(BATS[chem])} battery is less than its maker allows, ${low}%. Running it that low can damage it for good.`,buttons:[[tr('Keep it'),null],[_`Go back to ${low}%`,()=>btProt(3,low),1]]}:null)};
/* a battery only with its type and capacity, so choosing it asks for both */
const ahRead=t=>{const v=Math.round(parseFloat(t.replace(',','.'))*10);return v>=10&&v<=20000?v:0};
document.querySelectorAll('[data-src]').forEach(b=>b.onclick=()=>{if(b.dataset.src==='0')return btSet(0,0);if(S.bt[0]==='1')return;const[,c,a]=S.bt.split(',');$('ba9').value=+a?c:'';$('bah').value=+a?a/10:'';$('bae').textContent='';$('bad').showModal()});
$('bax').onclick=()=>$('bad').close();$('baf').onsubmit=e=>{e.preventDefault();const c=$('ba9').value,a=ahRead($('bah').value);if(!c||!a)return $('bae').textContent=tr(!c?'Choose the battery type.':'Type the capacity, from 1 to 2000 Ah.');S.bt=['1',c,a,...S.bt.split(',').slice(3)].join();$('bad').close();ui()};
$('ba2').onchange=e=>{btSet(1,e.target.value)};$('ba3').onchange=e=>{const a=ahRead(e.target.value);e.target.blur();if(a)btSet(2,a);else{toast(tr('Type the capacity, from 1 to 2000 Ah.'),null);ui()}};
