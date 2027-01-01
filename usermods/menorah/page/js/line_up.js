/* Advanced: line up the lights (calibration) */
/* calibration: 10 sections, each with a shift in LEDs, a count, a direction, and 1 if it has a bulb where this menorah normally doesn't, or the other way around. Section 4 is the stem, 9 is the top foot that comes off. In the preview the settings only show inside calibration */
let cal=null;const fresh=()=>SEC.map(()=>[0,0,0,0]);
const calC=p=>{const q=SEC[p.sec],N=q.L.length,[o,d,f]=cal.v[p.sec],i=f?N-1-p.k:p.k,a=q.L[0].y*H,b=q.L[N-1].y*H,y=a+(b-a)*(i-o)/(N+d-1),line=(96.5+(still?0:4*Math.sin(performance.now()/1100)))*H/120,me=p.sec===cal.s;return Math.abs(y-line)<H/60?me?[255,200,0]:W3:me?[60,42,0]:[0,0,0]};
function calUi(){const[o,d,f]=cal.v[cal.s];$('kp').innerHTML=secs().map(i=>`<button data-s="${i}" aria-pressed="${i===cal.s}">${SEC[i].n}${cal.v[i].slice(0,3).some(Boolean)?' *':''}</button>`).join('');$('ko').textContent=(o>0?'+':'')+o;$('kn').textContent=SEC[cal.s].L.length+d;$('kb').textContent=_`Built in for the ${MODELS[S.ft].n}: ${SEC[cal.s].L.length}.`+' '+(SEC[cal.s].bulb?tr('The bulb is not counted. It comes first, as pixel 0.'):tr('This section has no bulb.'));push();press('kf',f);$('kr0').disabled=!cal.v[cal.s].slice(0,3).some(Boolean);$('kra').disabled=!cal.v.some(v=>v.slice(0,3).some(Boolean))}
const calSet=(i,v)=>{cal.v[cal.s][i]=v;calUi()};
$('cal').onclick=()=>{test=null;demoStop();cal={s:secs()[0],v:(S.cal||fresh()).map(v=>[...v])};calUi();ui();$('kd').showModal();$('kd').scrollTop=0;$('kp').scrollLeft=0};
$('kp').onclick=e=>{const i=e.target.dataset.s;if(i){const x=$('kp').scrollLeft;cal.s=+i;calUi();$('kp').scrollLeft=x}};
$('kd1').onclick=()=>calSet(0,Math.max(-20,cal.v[cal.s][0]-1));$('ku1').onclick=()=>calSet(0,Math.min(20,cal.v[cal.s][0]+1));$('kc0').onclick=()=>calSet(1,Math.max(2-SEC[cal.s].L.length,cal.v[cal.s][1]-1));$('kc1').onclick=()=>calSet(1,Math.min(CMAX-SEC[cal.s].L.length,cal.v[cal.s][1]+1));$('kf').onclick=()=>calSet(2,cal.v[cal.s][2]?0:1);
$('kr0').onclick=()=>{cal.v[cal.s]=[0,0,0,cal.v[cal.s][3]];calUi()};$('kra').onclick=()=>{cal.v=fresh().map((v,i)=>[0,0,0,cal.v[i][3]]);cal.z=1;calUi()};
$('kx').onclick=()=>$('kd').close();$('kg').onclick=()=>{S.cal=cal.v;if(S.cnt)for(const i in S.cnt)if(!cal.v[i][1]&&!cal.v[i][0]&&!cal.v[i][2]&&cal.z)delete S.cnt[i];$('kd').close();toast(tr('Calibration saved'),null)};$('kd').onclose=()=>{cal=null;ui()};
/* the alignment check: level lines low to high, upright lines left to right, then one of each moving. Only to look at. The same drawing as drawTool() in firmware/tools.h */
/* the alignment check (Aharon, Jan 1), only to look at: 0 = level lines a few rows apart, all moving up, 1 = upright lines, all moving across. Then one still line at a time, to find where a bend is. The same drawing is in firmware/tools.h */
let aln=null;const AM=2,AL=8,ALS=AM+2*AL,AGY=1/6,AGX=.4,APER=3000,ALT=1500;
const alnNear=(v,off,gap)=>{const d=((v-off)%gap+gap)%gap;return Math.min(d,gap-d)};
const alnOn=(n,p,t)=>{const m=t%APER/APER;return n===0?alnNear(p.y,m*AGY,AGY)<.03:n===1?alnNear(p.x,m*AGX,AGX)<.04:n<AM+AL?Math.abs(p.y-(n-AM+1)/(AL+1))<.03:Math.abs(p.x-(-1+2*(n-AM-AL+1)/(AL+1)))<.04};
const alnC=p=>alnOn(aln.n,p,performance.now())?W3:[0,0,0];
const alnUi=()=>{const n=aln.n;$('ads').textContent=n===0?tr('Level lines moving up'):n===1?tr('Upright lines moving across'):n<AM+AL?_`Level line ${n-AM+1} of ${AL}`:_`Upright line ${n-AM-AL+1} of ${AL}`;$('adm').hidden=n!==1;$('adp').value=n;$('adh').hidden=n<AM;$('adh').textContent=aln.hold?tr('Go on'):tr('Hold');$('adb').disabled=!n;$('adn').disabled=n>=ALS-1;push();ui()};
const alnTick=()=>{clearTimeout(aln.w);if(aln.hold||aln.n<AM)return;aln.w=setTimeout(()=>{if(!aln||aln.hold)return;if(aln.n>=ALS-1)return $('ad').close();aln.n++;alnUi();alnTick()},ALT)};
const alnGo=n=>{aln.n=Math.max(0,Math.min(ALS-1,n));alnUi();alnTick()};
$('aln').onclick=()=>{test=null;demoStop();ends=false;aln={n:0,hold:false,w:0};alnUi();alnTick();$('ad').showModal();$('ad').scrollTop=0};
$('adb').onclick=()=>alnGo(aln.n-1);$('adn').onclick=()=>alnGo(aln.n+1);$('adh').onclick=()=>{aln.hold=!aln.hold;alnUi();alnTick()};
$('adx').onclick=()=>$('ad').close();$('ad').onclose=()=>{if(aln)clearTimeout(aln.w);aln=null;push();ui()};
/* the ends check (Aharon, Jan 1): a red dot on the lowest and the highest LED of every branch and the stem. The same is in firmware/tools.h */
let ends=false,endSet=new Set();
const endC=p=>endSet.has(p)?[255,0,0]:[0,0,0];
$('edo').onclick=()=>{test=null;demoStop();const lo={},hi={};for(const p of LED){if(!lo[p.a]||p.u<lo[p.a].u)lo[p.a]=p;if(!hi[p.a]||p.u>hi[p.a].u)hi[p.a]=p}endSet=new Set([...Object.values(lo),...Object.values(hi)]);ends=true;push();ui();$('ed').showModal()};
$('edx').onclick=()=>$('ed').close();$('ed').onclose=()=>{ends=false;push();ui()};
