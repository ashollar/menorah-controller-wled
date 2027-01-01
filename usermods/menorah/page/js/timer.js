/* Settings: when the night moves on, delay */
/* same rules as the buttons on the box: the delay is for this run only, and changing the mode clears it */
function setup(){
  pairUi();lockUi();verUi();homeUi();chipUi();
  const m=S.mode,d=S.delay;document.querySelectorAll('[data-m]').forEach(b=>b.setAttribute('aria-pressed',b.dataset.m===m));
  const by=m==='off'||m==='date';dateUi();$('dl').hidden=by;$('dl').style.display=by?'none':'';$('dm').disabled=!d;$('dp').disabled=d>7;$('dv').textContent=m==='sun'?d===1?tr('1 sunset'):_`${d} sunsets`:d===1?tr('1 hour'):_`${d} hours`;
  const noSun=!!DEV&&!!link&&sense.uv<0;document.querySelector('[data-m="sun"]').disabled=noSun&&m!=='sun';
  $('dt').textContent=m==='sun'&&noSun?tr('This menorah has no UV sensor, so nothing happens at sunset. Pick another way.'):m==='date'?tr('Knows by itself which night of Chanukah it is, and lights it at the time you set. The lights go on too, if they were off. After the eighth night everything stays on for a month.'):m==='off'?tr('The night changes only when someone presses the moon button.'):m==='sun'?(d>1?_`Skips the next ${d} sunsets, then adds a night at each one. Good for setting up early.`:d?tr('Skips the next sunset, then adds a night at each one. Good for setting up early.'):tr('Adds a night at every sunset.')):d?_`Waits ${24+d} hours the first time, then 24 hours each time.`:tr('Adds a night every 24 hours, counting from when you turn this on.');
  powUi();
}
/* by date. Without a clock chip it shows greyed out (Aharon, Jan 1), because without one the date is gone when the plug comes out. One that is already on stays usable, so it can be changed. clk = the chip: 0 none, 1 lost its time, 2 ok, 3 runs, but without the real time yet. now, next = seconds since 1970, candle = the one it lights next */
let clk={chip:0,now:0,next:0,candle:0};
const when=(t,o)=>new Date(t*1000).toLocaleString(lang==='he'?'he-IL':lang==='zh'?'zh-CN':'en-US',o);
const dateUi=()=>{const on=S.mode==='date',noChip=!!DEV&&!clk.chip;$('bd').disabled=noChip&&!on;$('bdn').hidden=!noChip;$('dd').hidden=!on;nextUi();if(!on)return;
  for(const e of document.querySelectorAll('[data-at]'))if(e!==document.activeElement){const v=S.light[e.dataset.at];e.value=String(v/60|0).padStart(2,'0')+':'+String(v%60).padStart(2,'0')}
  $('dc').textContent=(clk.now?_`The menorah's clock: ${when(clk.now,{weekday:'short',month:'short',day:'numeric',hour:'numeric',minute:'2-digit'})}. The phone sets it each time this page connects, and the internet when the menorah is on Wi-Fi.`:'')+(DEV&&!clk.chip?' '+tr("No clock chip found. The date is gone when the plug comes out."):'')};
/* when the next night comes, in every way (Aharon, Jan 1). tn = seconds until the 24-hour timer moves it on, from the menorah, tnAt = when that came */
let tn=-1,tnAt=0;const nightTake=v=>{if(v===undefined)return;const was=tn;tn=v;tnAt=performance.now();if((was<0)!==(v<0)||Math.abs(was-v)>90)nextUi()};
const nextUi=()=>{const m=S.mode,d=S.delay,full={weekday:'long',month:'long',day:'numeric',hour:'numeric',minute:'2-digit'};let t='';
  if(m==='date')t=clk.next?_`Next night: ${clk.candle}, ${when(clk.next,full)}`:DEV&&!clk.now?tr("The menorah doesn't know the date yet."):'';
  else if(m==='24')t=DEV&&tn>=0?_`Next night: ${when(Date.now()/1000+tn-(performance.now()-tnAt)/1000,full)}`:tr('Next night: 24 hours after the menorah was turned on.');
  else if(m==='sun')t=DEV&&!!link&&sense.uv<0?'':d?_`Next night: at sunset number ${d+1} from now.`:tr('Next night: at the next sunset.');
  else t=tr('Next night: when someone presses the moon button.');
  $('nn').textContent=t;$('nn').hidden=!t};
const dateTake=(chip,now,next,candle)=>{const m=t=>Math.floor(t/60),new_=chip!==clk.chip||m(now)!==m(clk.now)||next!==clk.next;clk={chip,now,next,candle};if(new_)dateUi()};
for(const e of document.querySelectorAll('[data-at]'))e.onchange=()=>{const v=e.value.split(':').map(Number);if(v.length<2||v.some(isNaN))return dateUi();S.light=S.light.map((x,i)=>i===+e.dataset.at?v[0]*60+v[1]:x);if(!DEV)clkSay();ui()};
/* the preview has no menorah to ask, so it looks in this device's own Jewish calendar */
const clkSay=()=>{const f=new Intl.DateTimeFormat('en-u-ca-hebrew',{day:'numeric',month:'long'}),now=new Date;for(let i=-9;i<420;i++){const d=new Date(now.getFullYear(),now.getMonth(),now.getDate()+i,12),p=Object.fromEntries(f.formatToParts(d).map(x=>[x.type,x.value]));if(p.month!=='Kislev'||p.day!=='24')continue;
  for(let n=1;n<9;n++){const e=new Date(d);e.setDate(d.getDate()+n-1);const v=S.light[e.getDay()===5?1:e.getDay()===6?2:0];e.setHours(v/60|0,v%60,0,0);if(e>now)return clk={chip:2,now:now/1000,next:e/1000,candle:n}}}};
if(!DEV)try{clkSay()}catch(e){}
document.querySelectorAll('[data-m]').forEach(b=>b.onclick=()=>{if(S.mode!==b.dataset.m)S.delay=0;S.mode=b.dataset.m;ui()});document.querySelectorAll('[data-e]').forEach(b=>b.onclick=()=>{S.eco=b.dataset.e;ui()});
$('dm').onclick=()=>{S.delay=Math.max(0,S.delay-1);ui()};$('dp').onclick=()=>{S.delay=Math.min(8,S.delay+1);ui()};
