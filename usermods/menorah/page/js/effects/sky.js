/* Sky and nature */
/* one firework shell, T seconds after launch. Distances in inches along the real arm. Types: peony with a contrasting core, gold willow, silver crackle, color-change */
const STARC=[[255,20,30],[30,90,255],[20,255,70],[170,40,255],[255,60,150],[0,220,255],[255,130,10]],GOLDS=[255,150,40],EMB=[255,80,10];
function shell(p,T,n,z){
  if(T<0||T>5.2)return[0,0,0];
  const h=hash(n*3+1),type=((n%4)+4)%4,top=.66+.2*hash(n+40),RISE=1.15,st=ARMS[4];
  if(T<RISE){if(p.a!==4)return[0,0,0];
    const L=T/RISE,pos=top*(1-(1-L)**2),d=(pos-p.u)*st.len;if(d<-1)return[0,0,0];
    const age=L-(1-Math.sqrt(Math.max(0,1-p.u/top))); /* time since the shell passed here */
    return add(mul([255,205,140],Math.exp(-((d/1.1)**2))*.95),mul(GOLDS,Math.exp(-age*RISE*5)*(p.r<.45?.75*p.r2+.15:.08)))}
  let D,len,dir=1; /* D: distance out from where this arm's stars start */
  if(p.a===4){D=(p.u-top)*st.len;if(D<0){D=-D;dir=-1}len=60}else{const r=ARMS[p.a];D=p.u*r.len;len=r.len}
  const jh=p.a===4?0:Math.abs((ARMS[p.a].y0-st.y0)/st.len-top)*.16, q=T-RISE-jh;if(q<0)return[0,0,0];
  const A=STARC[Math.floor(h*7)%7],B=STARC[Math.floor(h*7+2+hash(n+9)*3)%7];
  const drag=type===1?2.1:3.1,g=(type===1?6.5:3.2)*q*q,N=4+Math.round(z*5);let o=[0,0,0];
  for(let j=0;j<N;j++){const e=hash(n*17+p.a*5.3+j*2.7+(dir<0?9:0)),e2=hash(n*7+p.a*11.1+j*3.9),core=j<N*.35;
    const R=(core?12+14*e:34+34*e)*(dir<0?.6:1),x=Math.exp(-drag*q),pos=R*(1-x)-g*dir,v=R*drag*x,life=(type===1?2.3:1.35)+e2*1.1,a=q/life;if(a>1||pos<-3)continue;
    const d=pos-D;if(d<-3)continue;
    const tail=1.5+v*(type===1?.4:.15)+(type===1?9*Math.min(1,q):0),lum=(1-a**3)*(a>.55?.62+.38*Math.sin(q*13+e*40):1); /* gentle shimmer while dying */
    const f=d<0?Math.exp(-((d/1)**2)):Math.exp(-((d/1.2)**2))+.55*Math.exp(-d/tail)*(.55+.45*p.r);
    let c=type===1?GOLDS:type===2?[210,225,255]:core?B:type===3&&q>.65?mix(A,B,sm((q-.65)*4)):A;
    c=mix([255,250,235],c,sm(q*6));c=mix(c,EMB,sm((a-.72)*3)*.75);if(d>0)c=mix(c,type===2?[255,190,110]:c,cl(d/tail)*.8);
    o=add(o,mul(c,cl(f*lum)))}
  const pop=type===2||type===1?.12+z*.4:z*.14; /* crackle: each LED can pop once, then die */
  if(p.r2<pop&&D<56){const tp=.7+1.7*p.r,w=q-tp;if(w>0)o=add(o,mul(type===1?[255,200,110]:[255,245,225],Math.exp(-w*8)*.95))}
  return add(o,mul(mix([255,245,225],A,.35),Math.exp(-q*13)*Math.exp(-D/16))) /* burst flash */
}

/* 60 Fireworks */
DRAW.fireworks=(p,t,s)=>{let o=[0,0,0];const k=Math.floor(t/2.9);for(let n=k-2;n<=k;n++)o=add(o,shell(p,t-n*2.9-hash(n+5)*1.1,n,s.z));return o};

/* 59 Meteor shower */
DRAW.meteors=(p,t,s)=>{const[x,y]=XY(p,.62);let o=mul([200,215,255],p.r2<.06?(.5+.5*Math.sin(t*(1+p.r)+p.r*30))**3*.5:0);o=add(o,[3,5,34]);for(let i=0;i<4+s.z*5;i++){const e=t*(.3+.2*hash(i+2))+hash(i*3),k=Math.floor(e),off=(hash(k*7+i*5)-.5)*.95,d=y-(.75-frac(e)*2.1),w=gs(x-off,.022);if(d>-.02)o=add(o,mul(mix([255,255,255],[70,130,255],cl(d*3)),w*Math.exp(-Math.max(0,d)*5)))}return o};

/* 56 Galaxy */
DRAW.galaxy=(p,t,s)=>{const[x,y]=XY(p),d=Math.hypot(x,y),v=(.5+.5*Math.cos(2*Math.atan2(y,x)-7*Math.log(d+.06)+t*.8))**(3-s.z*2);let o=mul(mix([190,60,255],[20,70,255],cl(d*2.4)),.08+v*.85*Math.exp(-d*.9));o=add(o,mul([255,190,90],Math.exp(-d*13)));return p.r2<.07?add(o,mul([255,255,255],(.5+.5*Math.sin(t*(1+p.r*2)+p.r*50))**3*.9)):o};

/* 52 Growing tree */
DRAW.tree=(p,t,s)=>{const c=frac(t*.045),bark=[105,42,8];if(p.q>sm(c/.22)*1.05)return[2,3,8];let o=mul(bark,.5+.35*vn(p.q*20,p.x*9));const crown=p.a===4?sm((p.u-.62)*8):sm((p.u-.12)*6),leaf=crown*edge(cl((c-.2)/.18)*1.05-p.r,.08);
  if(leaf<=0)return o;const wind=.8+.2*Math.sin(t*2+p.x*4+p.y*6),aut=edge(cl((c-.58)/.16)*1.1-p.r2,.1);let g=mix([10,150,15],[90,200,20],p.r);const bl=p.r2<.3+s.z*.3?sm((c-.36)/.06)*(1-sm((c-.5)/.08)):0;g=mix(g,[255,90,150],bl);g=mix(g,p.r<.5?[255,75,0]:[235,25,5],aut);const gone=edge(cl((c-.76)/.15)*1.1-hash(p.i+55),.08);o=mix(o,mul(g,wind),leaf*(1-gone));
  if(c>.76&&c<.97)o=add(o,mul([255,80,0],falling(p,t,26,.2,.045,.022,9)));return mul(o,1-sm((c-.94)/.06))};
