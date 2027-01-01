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
let aln=null;const AL=8,ALS=2*AL+2,ALT=[1500,8000];
const alnAt=(n,t)=>{const w=Math.sin(t%4000/4000*2*Math.PI);return n<AL?(n+1)/(AL+1):n<2*AL?-1+2*(n-AL+1)/(AL+1):n===2*AL?.5+.45*w:.95*w},alnLevel=n=>n<AL||n===2*AL;
const alnC=p=>{const at=alnAt(aln.n,performance.now());return(alnLevel(aln.n)?Math.abs(p.y-at)<.03:Math.abs(p.x-at)<.04)?W3:[0,0,0]};
const alnUi=()=>{const n=aln.n;$('ads').textContent=n<AL?_`Level line ${n+1} of ${AL}`:n<2*AL?_`Upright line ${n-AL+1} of ${AL}`:n===2*AL?tr('A level line moving up and down'):tr('An upright line moving from side to side');$('adp').value=n;$('adh').textContent=aln.hold?tr('Go on'):tr('Hold');$('adb').disabled=!n;$('adn').disabled=n>=ALS-1;push();ui()};
const alnTick=()=>{clearTimeout(aln.w);if(aln.hold)return;aln.w=setTimeout(()=>{if(!aln||aln.hold)return;if(aln.n>=ALS-1)return $('ad').close();aln.n++;alnUi();alnTick()},aln.n<2*AL?ALT[0]:ALT[1])};
const alnGo=n=>{aln.n=Math.max(0,Math.min(ALS-1,n));alnUi();alnTick()};
$('aln').onclick=()=>{test=null;demoStop();aln={n:0,hold:false,w:0};alnUi();alnTick();$('ad').showModal();$('ad').scrollTop=0};
$('adb').onclick=()=>alnGo(aln.n-1);$('adn').onclick=()=>alnGo(aln.n+1);$('adh').onclick=()=>{aln.hold=!aln.hold;alnUi();alnTick()};
$('adx').onclick=()=>$('ad').close();$('ad').onclose=()=>{if(aln)clearTimeout(aln.w);aln=null;push();ui()};
