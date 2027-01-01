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
/* the visual check (Aharon, Jan 1): runs by itself on the menorah, nothing to press. 10 s level lines a few rows apart, all moving up, 10 s upright lines, all moving across,
   10 s a red dot on the lowest and the highest LED of every branch and the stem. The same drawing is in firmware/tools.h. vis.at = when it started, on this phone's clock */
let vis=null,visEnds=null,visFor=null;const VP=10000,VMOVE=3000,VGY=1/6,VGX=.4;
const visNear=(v,off,gap)=>{const d=((v-off)%gap+gap)%gap;return Math.min(d,gap-d)};
const visPart=()=>Math.min(2,Math.floor((performance.now()-vis.at)/VP));
const visualC=p=>{const t=performance.now()-vis.at,part=visPart();if(part===2){if(visFor!==LED){const lo={},hi={};for(const q of LED){if(!lo[q.a]||q.u<lo[q.a].u)lo[q.a]=q;if(!hi[q.a]||q.u>hi[q.a].u)hi[q.a]=q}visEnds=new Set([...Object.values(lo),...Object.values(hi)]);visFor=LED}return visEnds.has(p)?[0,255,0]:[0,0,0]}
  const m=t%VMOVE/VMOVE;return(part===0?visNear(p.y,m*VGY,VGY)<.03:visNear(p.x,m*VGX,VGX)<.04)?W3:[0,0,0]};
const visUi=()=>{$('vis').disabled=!!vis;$('vis1').hidden=$('vis2').hidden=!vis;if(!vis)return;const left=Math.max(0,Math.ceil((3*VP-(performance.now()-vis.at))/1000));$('vis1').textContent=`${[tr('Level lines moving up'),tr('Upright lines moving across'),tr('Green on every end, red past it')][visPart()]} · ${_`${left} seconds left`}`};
/* from the menorah: vc = ms since it started, -1 = not now. It may wait a moment for the current to be measured first */
const visTake=vc=>{if(vc===undefined)return;const was=!!vis;if(vc>=0){const at=performance.now()-vc;if(!vis||Math.abs(vis.at-at)>1500)vis={at}}else vis=null;if(was!==!!vis)setTimeout(ui)};
let visEnd=0;const visLocal=on=>{clearTimeout(visEnd);vis=on?{at:performance.now()}:null;if(on)visEnd=setTimeout(()=>visLocal(false),3*VP);ui()}; // the preview without a menorah
$('vis').onclick=async()=>{test=null;demoStop();log('system',tr('Visual check'));if(!DEV)return visLocal(true);try{await ask({method:'POST',body:new URLSearchParams({visual:1})});visTake(0)}catch(e){toast(tr(LOST),null)}};
$('vis2').onclick=async()=>{if(!DEV)return visLocal(false);try{await ask({method:'POST',body:new URLSearchParams({visual:0})});visTake(-1)}catch(e){toast(tr(LOST),null)}};
setInterval(()=>{if(vis)visUi()},1000);
