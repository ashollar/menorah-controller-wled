/* Advanced: the three chips that share two wires, and what they measure right now */
/* sense = from poll() in connection.js: uv = UV, lx = lux, mv, ma, mm = power now and the most so far. -1 = not there. S.sun = below this UV it is night, 0 = not set. S.shunt = the meter's resistor, tenths of a milliohm */
let sense={uv:-1,lx:-1,mv:-1,ma:0,mm:0};
const num1=(v,d=1)=>v.toLocaleString('en-US',{minimumFractionDigits:d,maximumFractionDigits:d});
const chipUi=()=>{const c=sense,no=DEV?tr('Not found'):tr('Only on the menorah itself'),row=(n,t,ok)=>`<div class="cp"><b class="${ok?'yes':''}"></b><span>${tr(n)}<small>${t}</small></span></div>`;
  $('nl2').innerHTML=row('Clock chip',!DEV?no:clk.chip===2?tr('Works'):clk.chip===3?tr('Works. It gets the real time from this phone or the internet.'):clk.chip?tr('Found, but it lost the time. Check its battery.'):no,DEV&&clk.chip>1)+
    row('UV sensor',c.uv<0?no:_`UV ${num1(c.uv,0)}, light ${num1(c.lx,0)} lux`,c.uv>=0)+
    row('Power meter',c.mv<0?no:_`${num1(c.mv/1000)} V, ${num1(c.ma/1000,2)} A, ${num1(c.mv*c.ma/1e6,0)} W. Most so far: ${num1(c.mm/1000,2)} A`,c.mv>=0);
  for(const[id,v]of[['nv',S.sun],['nr',S.shunt/10]])if($(id)!==document.activeElement)$(id).value=v;$('nw').disabled=c.uv<1;$('nst').textContent=S.sun?(c.uv<0?'':c.uv<S.sun?tr('Now it counts as night.'):tr('Now it counts as day.')):tr("Not set yet, so At sunset and saving power don't do anything.")};
const chipTake=c=>{const s=JSON.stringify(c);if(s!==JSON.stringify(sense)){const sun=c.uv<0!==sense.uv<0||c.mv<0!==sense.mv<0;sense=c;chipUi();curUi();if(sun)setTimeout(ui)}};
/* what a field may hold. Wrong = the old number comes back */
const chipSet=(id,k,max,by)=>$(id).onchange=()=>{const v=Math.round(+String($(id).value).replace(',','.')*by);if($(id).value.trim()!==''&&v>=(k==='sun'?0:1)&&v<=max)S[k]=v;else toast(tr('That number is not possible here'),null);$(id).blur();ui()};
chipSet('nv','sun',60000,1);chipSet('nr','shunt',1000,10);
$('nw').onclick=()=>{const was=S.sun;S.sun=Math.min(60000,sense.uv);ui();toast(_`Night starts below UV ${S.sun}`,()=>{S.sun=was;ui()})};
