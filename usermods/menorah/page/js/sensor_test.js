/* Advanced: the sensor test (Aharon, Jan 1). Made-up volts, amps, UV and time go into the same values that the real chips fill, see fakeNow() in firmware/requests.h.
   An empty box keeps the real reading. It ends by itself after 10 minutes and at a restart. While it is on, a bar on every page says so, with Stop. fk = seconds left from the menorah, -1 = off */
let fk=-1,fkAt=0;
const fakeLeftNow=()=>fk<0?-1:Math.max(0,fk-((performance.now()-fkAt)/1000|0));
const fakeUi=()=>{const on=fk>=0;$('sxb').hidden=$('sxh').hidden=!on;$('sxg').textContent=on?tr('Start with these numbers'):tr('Start the test');$('sxs').textContent=on?_`On, ${Math.max(1,Math.ceil(fakeLeftNow()/60))} minutes left`:''};
const fakeTake=v=>{if(v===undefined)return;const was=fk;fk=v;fkAt=performance.now();if((was<0)!==(v<0))fakeUi()};
setInterval(()=>{if(fk>=0)fakeUi()},15000);
const fakeNum=(id,k)=>{const t=$(id).value.trim().replace(',','.');if(!t)return null;const v=Number(t);return isFinite(v)&&v>=0?Math.round(v*k):NaN};
$('sxg').onclick=async()=>{if(!DEV)return toast(tr('Only on the menorah itself'),null);
  const v=fakeNum('sxv',1000),i=fakeNum('sxi',1000),u=fakeNum('sxu',1),d=$('sxt').value?new Date($('sxt').value).getTime():NaN,t=isFinite(d)?Math.floor(d/1000):null;
  if([v,i,u].some(x=>Number.isNaN(x))||v>60000||i>40000||u>1000000)return toast(tr("One of the numbers isn't right."),null);
  if(v==null&&i==null&&u==null&&t==null)return toast(tr('Fill in at least one reading.'),null);
  const p={fake:1};if(v!=null)p.fv=v;if(i!=null)p.fi=i;if(u!=null)p.fu=u;if(t!=null)p.fz=t;
  try{await ask({method:'POST',body:new URLSearchParams(p)});fakeTake(600);log('system',tr('Sensor test on'))}catch(e){toast(tr(LOST),null)}};
const fakeStop=async()=>{try{await ask({method:'POST',body:new URLSearchParams({fake:0})});fakeTake(-1);log('system',tr('Sensor test off'))}catch(e){toast(tr(LOST),null)}};
$('sxh').onclick=fakeStop;$('sxx').onclick=fakeStop;
fakeUi();
