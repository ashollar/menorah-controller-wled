/* Advanced, Sensors & clock: graphs of voltage, current and UV (Aharon, Jan 1). The page keeps a point every 2 seconds from poll(), for 10 minutes, only while it is open.
   Nothing is kept on the menorah, so its memory isn't touched. A made-up reading from the sensor test shows too */
const GRS=[['mv','Voltage','V',1000],['ma','Current','A',1000],['uv','UV','',1]],GR_KEEP=600000,GR_EVERY=2000;
const gr={mv:[],ma:[],uv:[]};let grAt=0;
const grTake=j=>{const now=Date.now();if(now-grAt<GR_EVERY)return;grAt=now;for(const[k]of GRS){const a=gr[k],v=j[k];a.push([now,typeof v==='number'&&v>=0?v:null]);while(a.length&&now-a[0][0]>GR_KEEP)a.shift()}grDraw()};
const grDraw=()=>{const box=$('grs');if(!box||box.offsetParent===null)return;if(!box.children.length)box.innerHTML=GRS.map(([k])=>`<div><p class="soft" id="grt_${k}"></p><canvas id="grc_${k}" style="width:100%;height:90px;display:block"></canvas></div>`).join('');
  const cs=getComputedStyle(document.body),ink=cs.getPropertyValue('--ink').trim()||'#fff',line=cs.getPropertyValue('--line').trim()||'#444',sun=cs.getPropertyValue('--sun').trim()||'#fc0',now=Date.now();
  for(const[k,name,unit,div]of GRS){const cv=$('grc_'+k),ctx=cv.getContext('2d'),w=cv.clientWidth,h=cv.clientHeight,r=devicePixelRatio||1;cv.width=w*r;cv.height=h*r;ctx.setTransform(r,0,0,r,0,0);ctx.clearRect(0,0,w,h);
    const pts=gr[k].filter(p=>p[1]!==null),fmt=v=>(v/div).toFixed(div>1?2:0)+(unit?' '+unit:'');
    ctx.strokeStyle=line;ctx.lineWidth=1;ctx.strokeRect(.5,.5,w-1,h-1);
    if(!pts.length){$('grt_'+k).textContent=`${tr(name)}: ${tr('Not found')}`;continue}
    let lo=Math.min(...pts.map(p=>p[1])),hi=Math.max(...pts.map(p=>p[1]));if(hi-lo<1e-9){hi+=div/10||1;lo-=div/10||1}
    const X=t=>w-(now-t)/GR_KEEP*w,Y=v=>h-4-(v-lo)/(hi-lo)*(h-8);
    ctx.strokeStyle=sun;ctx.lineWidth=2;ctx.beginPath();let up=false;for(const[t,v]of gr[k]){if(v===null){up=false;continue}up?ctx.lineTo(X(t),Y(v)):ctx.moveTo(X(t),Y(v));up=true}ctx.stroke();
    ctx.fillStyle=ink;ctx.font='11px sans-serif';ctx.fillText(fmt(hi),4,12);ctx.fillText(fmt(lo),4,h-4);
    $('grt_'+k).textContent=`${tr(name)}: ${fmt(pts[pts.length-1][1])}`}};
