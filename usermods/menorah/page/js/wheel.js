/* The color wheel pop-up */
/* the color wheel pop-up. One picker for the live colors and for the scheme editor: wheel(title, start color, called on every change, called at the end) */
let wh=0,ws=0,wv=1,wf=null,we=null;
const toHSV=c=>{const[r,g,b]=c.map(v=>v/255),m=Math.max(r,g,b),d=m-Math.min(r,g,b);return[d?fr((m===r?(g-b)/d:m===g?2+(b-r)/d:4+(r-g)/d)/6):null,m?d/m:null,m]};
const wc=v=>mul(mix(W3,hsv(wh),ws),v).map(Math.round);
/* whites on one line: candlelight at 0, pure white in the middle, cool daylight at 100. The slider stands at the nearest one to the color */
const CANDLE=[255,140,40],DAY=[185,212,255],white=k=>k<.5?mix(CANDLE,W3,k*2):mix(W3,DAY,k*2-1),whiteOf=c=>{let b=0,m=1e9;for(let i=0;i<=100;i++){const w=white(i/100),d=Math.hypot(...w.map((v,j)=>v-c[j]));if(d<m-1e-6){m=d;b=i}}return b};
const wdraw=(keep)=>{const c=wc(wv),a=wh*2*PI,k=$('wk').style;k.left=50+Math.cos(a)*ws*50+'%';k.top=50+Math.sin(a)*ws*50+'%';k.background=css(wc(1));$('wn').style.background=css(c);$('wv').value=Math.round(wv*100);$('wv').style.background=`linear-gradient(90deg,#000,${css(wc(1))})`;if(document.activeElement!==$('whi'))$('whi').value=whiteOf(wc(1));$('wh').setAttribute('aria-valuenow',Math.round(wh*360));$('wh').setAttribute('aria-valuetext',hex(c));if(!keep)$('wx').value=hex(c);[...$('dots').children].forEach((b,i)=>b.setAttribute('aria-pressed',hex(ONE[i][1])===hex(c)));return c};
const wset=c=>{const[h,s,v]=toHSV(c);if(h!=null)wh=h;if(s!=null)ws=s;wv=v},wgo=keep=>wf(wdraw(keep));
const wheel=(t,c,f,e)=>{wf=f;we=e;$('pt').textContent=t;wset(c);wdraw();$('wd').showModal();$('wd').scrollTop=0};
const wat=e=>{const q=$('wh').getBoundingClientRect(),x=(e.clientX-q.left)/q.width*2-1,y=(e.clientY-q.top)/q.height*2-1;wh=fr(Math.atan2(y,x)/(2*PI));ws=Math.min(1,Math.hypot(x,y));if(ws<.06)ws=0;if(!wv)wv=1;wgo()};
$('wh').onpointerdown=e=>{e.preventDefault();$('wh').setPointerCapture(e.pointerId);$('wh').focus();wat(e)};$('wh').onpointermove=e=>{if($('wh').hasPointerCapture(e.pointerId))wat(e)};
$('wh').onkeydown=e=>{const k={ArrowRight:[1,0],ArrowLeft:[-1,0],ArrowUp:[0,1],ArrowDown:[0,-1]}[e.key];if(!k)return;e.preventDefault();wh=fr(wh+k[0]/72);ws=cl(ws+k[1]*.05);wgo()};
$('wv').oninput=e=>{wv=e.target.value/100;wgo()};$('whi').oninput=e=>{const v=wv||1;wset(white(e.target.value/100));wv=v;wgo()};$('whi').style.background=`linear-gradient(90deg,${[CANDLE,W3,DAY].map(css).join()})`;$('wx').oninput=e=>{const m=e.target.value.trim().match(/^#?([0-9a-f]{6})$/i);if(m){wset(un('#'+m[1]));wgo(true)}};
$('dots').onclick=e=>{const i=e.target.dataset.c;if(i!=null){wset(ONE[i][1]);wgo()}};
$('px').onclick=()=>$('wd').close();$('wd').onclose=()=>{we?.();we=null};$('wd').onclick=e=>{if(e.target===$('wd'))$('wd').close()};
