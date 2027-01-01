/* Advanced, Sensors & clock: graphs of voltage, current and UV (Aharon, Jan 1). Live: the page keeps a point every 2 seconds from poll(), for 10 minutes, only while it is open.
   Recorded: what the sensor recorder on the menorah kept (firmware/recorder.h), 1 or 24 hours back, with the lowest and highest between points as a band. A made-up reading from the sensor test shows too */
const GRS=[['mv','Voltage','V',1000],['ma','Current','A',1000],['uv','UV','',1]],GR_KEEP=600000,GR_EVERY=2000;
const gr={mv:[],ma:[],uv:[]};let grAt=0;
const grTake=j=>{const now=Date.now();if(now-grAt<GR_EVERY)return;grAt=now;for(const[k]of GRS){const a=gr[k],v=j[k];a.push([now,typeof v==='number'&&v>=0?v:null]);while(a.length&&now-a[0][0]>GR_KEEP)a.shift()}grDraw()};
let grW='live',grR=null;
/* the recorded points as the live ones are kept: [time ms, value], with the band in lo and hi. rows: time, mV, lowest, highest, mA, lowest, highest, UV, lux, chip C */
const grRec=()=>{const o={mv:[],ma:[],uv:[],tc:[]},R=grR;if(!R||!R.rows.length)return o;const last=R.rows[R.rows.length-1][0],now=Date.now();
  for(const r of R.rows){const t=now-(last-r[0])*1000;if(R.mask&1)o.mv.push([t,r[1],r[2],r[3]]);if(R.mask&2)o.ma.push([t,r[4],r[5],r[6]]);if(R.mask&4)o.uv.push([t,r[7]]);if(R.mask&8)o.tc.push([t,r[9]])}return o};
const grDraw=()=>{const box=$('grs');if(!box||box.offsetParent===null)return;const rec=grW!=='live',L=rec?[...GRS,['tc','Chip temperature','C',1]]:GRS;
  if(box.children.length!==L.length)box.innerHTML=L.map(([k])=>`<div><p class="soft" id="grt_${k}"></p><canvas id="grc_${k}" style="width:100%;height:90px;display:block"></canvas></div>`).join('');
  const data=rec?grRec():gr,span=rec?+grW*1000:GR_KEEP;
  $('grn').textContent=rec?(grR?(grR.points?'':tr('Nothing recorded yet. Start a recording below.')):tr('Loading...')):tr('The last 10 minutes, while this page is open.');
  const cs=getComputedStyle(document.body),ink=cs.getPropertyValue('--ink').trim()||'#fff',line=cs.getPropertyValue('--line').trim()||'#444',sun=cs.getPropertyValue('--sun').trim()||'#fc0',now=Date.now();
  for(const[k,name,unit,div]of L){const cv=$('grc_'+k),ctx=cv.getContext('2d'),w=cv.clientWidth,h=cv.clientHeight,r=devicePixelRatio||1;cv.width=w*r;cv.height=h*r;ctx.setTransform(r,0,0,r,0,0);ctx.clearRect(0,0,w,h);
    const pts=data[k].filter(p=>p[1]!==null),fmt=v=>(v/div).toFixed(div>1?2:0)+(unit?' '+unit:'');
    ctx.strokeStyle=line;ctx.lineWidth=1;ctx.strokeRect(.5,.5,w-1,h-1);
    if(!pts.length){$('grt_'+k).textContent=`${tr(name)}: ${tr(rec?'Not recorded':'Not found')}`;continue}
    let lo=Math.min(...pts.map(p=>p.length>2?p[2]:p[1])),hi=Math.max(...pts.map(p=>p.length>2?p[3]:p[1]));if(hi-lo<1e-9){hi+=div/10||1;lo-=div/10||1}
    const X=t=>w-(now-t)/span*w,Y=v=>h-4-(v-lo)/(hi-lo)*(h-8);
    if(pts[0].length>2){ctx.fillStyle=sun;ctx.globalAlpha=.25;ctx.beginPath();pts.forEach((p,i)=>i?ctx.lineTo(X(p[0]),Y(p[3])):ctx.moveTo(X(p[0]),Y(p[3])));for(let i=pts.length-1;i>=0;i--)ctx.lineTo(X(pts[i][0]),Y(pts[i][2]));ctx.closePath();ctx.fill();ctx.globalAlpha=1}
    ctx.strokeStyle=sun;ctx.lineWidth=2;ctx.beginPath();let up=false;for(const[t,v]of data[k]){if(v===null){up=false;continue}up?ctx.lineTo(X(t),Y(v)):ctx.moveTo(X(t),Y(v));up=true}ctx.stroke();
    ctx.fillStyle=ink;ctx.font='11px sans-serif';ctx.fillText(fmt(hi),4,12);ctx.fillText(fmt(lo),4,h-4);
    $('grt_'+k).textContent=`${tr(name)}: ${fmt(pts[pts.length-1][1])}`}};
/* the sensor recorder on the menorah. rl = seconds left, -1 = off, rm and rv = what and how often, from the menorah */
let rl=-1,rlAt=0,rmPick=3;
const recUi=()=>{for(const b of $('grk').children)b.setAttribute('aria-pressed',!!(rmPick&+b.dataset.b));const on=rl>=0;$('grb').textContent=on?tr('Stop recording'):tr('Start recording');$('grb').disabled=!on&&!rmPick;
  $('grm').textContent=on?_`Recording, ${Math.max(1,Math.ceil(Math.max(0,rl-(performance.now()-rlAt)/1000)/3600))} hours left`:'';for(const b of $('grw').children)b.setAttribute('aria-pressed',b.dataset.w===grW)};
const recTake=(l,m,v)=>{if(l===undefined)return;const was=rl;rl=l;rlAt=performance.now();if(l>=0&&(was<0||m!==rmPick)){rmPick=m;$('gre').value=String(v)}if((was<0)!==(l<0)||!$('advp').hidden)recUi()};
const grFetch=async()=>{if(grW==='live')return;if(!DEV){grR={rows:[],points:0,mask:0};return grDraw()}try{const a=new AbortController(),t=setTimeout(()=>a.abort(),15000);try{const q=await fetch('/record?last='+grW+'&points=300',{cache:'no-store',signal:a.signal});if(q.ok)grR=JSON.parse(await q.text())}finally{clearTimeout(t)}}catch(e){}grDraw()};
$('grk').onclick=e=>{const b=+e.target.dataset.b;if(!b||rl>=0)return;rmPick^=b;recUi()};
$('grw').onclick=e=>{const w=e.target.dataset.w;if(!w)return;grW=w;grR=null;recUi();grDraw();grFetch()};
$('grb').onclick=async()=>{if(!DEV)return toast(tr('Preview only: the file downloads from the menorah itself'),null);const on=rl<0;
  try{await ask({method:'POST',body:new URLSearchParams(on?{rec:rmPick,re:$('gre').value}:{rec:0})});recTake(on?86400:-1,rmPick,+$('gre').value);log('system',tr(on?'Sensor recording on':'Sensor recording off'));grFetch()}catch(e){toast(tr(LOST),null)}};
$('grd').onclick=()=>{if(!DEV)return toast(tr('Preview only: the file downloads from the menorah itself'),null);const name=`menorah-sensors-${new Date().toLocaleDateString('en-CA')}.csv`;getFile('/record?csv=1&dl='+encodeURIComponent(name),name)};
setInterval(()=>{if(grW!=='live'&&!$('advp').hidden)grFetch()},30000);
