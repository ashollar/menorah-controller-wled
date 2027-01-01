/* Draws the big menorah and the little pictures */
/* drawing */
const cv=$('cv'),x=cv.getContext('2d'),lo=document.createElement('canvas'),l=lo.getContext('2d');let W=1,HH=1,D=1;
const size=()=>{D=Math.min(devicePixelRatio||1,2);W=cv.clientWidth||1;HH=cv.clientHeight||1;cv.width=W*D;cv.height=HH*D;lo.width=Math.ceil(W/8);lo.height=Math.ceil(HH/8);const st=document.documentElement.style,w=innerWidth>=1000;st.setProperty('--ph',w?'0px':$('pin').offsetHeight+'px');st.setProperty('--dw',w?'520px':'100%');st.scrollPaddingTop=w?'':$('pin').offsetHeight+8+'px'};
/* keep pop-ups clear of the on-screen keyboard */
const vv=window.visualViewport;vv?.addEventListener('resize',()=>document.documentElement.style.setProperty('--kb',Math.max(0,innerHeight-vv.height)+'px'));
function draw(){
  const top=innerWidth<1000?14:90,in1=H/120,sc=Math.min((HH-top-10)/125,W*.94/Math.max(100,2*ARMS[8].x1/in1+8))/in1,X=v=>W/2+v*sc,Y=v=>HH-14-v*sc,f=by[S.fx],s=env(S.fx),b=S.on?S.bri/5:0,q=test;
  x.setTransform(D,0,0,D,0,0);x.clearRect(0,0,W,HH);l.globalCompositeOperation='source-over';l.fillStyle='#000';l.fillRect(0,0,lo.width,lo.height);l.globalCompositeOperation='lighter';
  x.fillStyle='#fff';for(let i=0;i<50;i++){x.globalAlpha=.15+.5*hash(i+5);x.fillRect(hash(i)*W,hash(i+300)*HH*.7,1.3,1.3)}x.globalAlpha=1;
  const seg=(c,x0,y0,x1,y1,w,k)=>{c.strokeStyle=k;c.lineWidth=w;c.beginPath();c.moveTo(x0,y0);c.lineTo(x1,y1);c.stroke()};
  seg(x,X(-18*in1),Y(0),X(0),Y(5),3*sc*in1,'#5b6880');seg(x,X(18*in1),Y(0),X(0),Y(5),3*sc*in1,'#5b6880');
  for(const r of ARMS)seg(x,X(0),Y(r.y0),X(r.x1),Y(r.y1),Math.max(2.5,2.6*sc*in1),'#334059');
  for(const p of LED){const r=ARMS[p.a],c=cal?calC(p):aln?alnC(p):ends?endC(p):cnt?cntC(p):q?q.p>1&&q.s===p.sec?PASS[q.p][1]:[0,0,0]:mul(f.f(p,T,s),b),m=Math.max(...c);if(m<4)continue;const dx=r.x1/r.len,dy=(r.y1-r.y0)/r.len,k=css(mix(c,[m,m,m],.2)),x0=r.x1*p.u0,x1=r.x1*p.u1,y0=r.y0+(r.y1-r.y0)*p.u0,y1=r.y0+(r.y1-r.y0)*p.u1;
    for(const o of[-.75*in1,.75*in1])seg(x,X(x0-dy*o),Y(y0+dx*o),X(x1-dy*o),Y(y1+dx*o),Math.max(1,.8*sc*in1),k);
    seg(l,X(x0)/8,Y(y0)/8,X(x1)/8,Y(y1)/8,Math.max(.6,2.4*sc*in1/8),css(c))}
  for(const r of ARMS){if(!SEC[r.a===4&&E.G.top?9:r.a].bulb)continue;const on=cal||cnt||aln||ends?false:q?q.p===1&&q.s===(r.a===4&&E.G.top?9:r.a):S.on&&E.bulb(S.fx,r.a,T,warm),h=8.5*sc*in1,a=X(r.x1),c=Y(r.y1+in1);
    const fl=(g,a,c,h)=>{g.beginPath();g.moveTo(a,c-h);g.bezierCurveTo(a+h*.5,c-h*.45,a+h*.3,c,a,c);g.bezierCurveTo(a-h*.3,c,a-h*.5,c-h*.45,a,c-h);g.fill()};
    x.fillStyle=on?'#ffc53a':'#56607a';fl(x,a,c,h);if(on){x.fillStyle='#fff3c4';fl(x,a,c-h*.05,h*.55);l.fillStyle='#d07818';fl(l,a/8,c/8,h/8*1.3)}}
  x.globalCompositeOperation='lighter';x.imageSmoothingQuality='high';x.globalAlpha=.8;x.drawImage(lo,0,0,lo.width*8,lo.height*8);x.globalAlpha=1;x.globalCompositeOperation='source-over';
}
const mini=c=>{const g=c.getContext('2d'),f=by[c.dataset.m],t=f.picture,s=env(f.id,0);g.clearRect(0,0,124,116);g.lineWidth=5;for(const p of MINI){const r=ARMS[p.a],w=(p.u1-p.u0)*1.5,X=u=>62+r.x1*u*134.4/H,Y=u=>112-(r.y0+(r.y1-r.y0)*u)*110.4/H;g.strokeStyle=css(add(f.f(p,t,s),[26,34,58]));g.beginPath();g.moveTo(X(p.u0-w),Y(p.u0-w));g.lineTo(X(p.u1+w),Y(p.u1+w));g.stroke()}};
const mo=new IntersectionObserver(L=>{for(const e of L)if(e.isIntersecting){mo.unobserve(e.target);mini(e.target)}},{rootMargin:'150px'}),minis=root=>root.querySelectorAll('canvas[data-m]').forEach(c=>mo.observe(c));
