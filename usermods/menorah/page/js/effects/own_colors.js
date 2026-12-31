/* Effects with colors of their own: the theme does not change them. Fire, water, sky and more */
const CHG=[[10,0,120],[0,60,255],[130,0,255],[255,0,130],[255,90,0],[255,190,30],[255,245,215]];
const chg=k=>{k=cl(k)*6;const i=Math.min(5,Math.floor(k));return mix(CHG[i],CHG[i+1],k-i)};
const HOT=[[0,0,0],[110,6,0],[235,38,0],[255,120,0],[255,190,40],[255,235,170]];
const heat=h=>{h=cl(h)*5;const i=Math.min(4,Math.floor(h));return mix(HOT[i],HOT[i+1],h-i)};
const SEA=[[0,4,40],[0,30,130],[0,95,200],[0,190,210],[150,240,240],[255,255,255]];
const sea=k=>{k=cl(k)*5;const i=Math.min(4,Math.floor(k));return mix(SEA[i],SEA[i+1],k-i)};
/* one firework shell, T seconds after launch. Distances in inches along the real arm. Types: peony with a contrasting core, gold willow, silver crackle, color-change */
const STARC=[[255,20,30],[30,90,255],[20,255,70],[170,40,255],[255,60,150],[0,220,255],[255,130,10]],GOLDS=[255,150,40],EMB=[255,80,10];
function shell(p,T,n,s){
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
  const drag=type===1?2.1:3.1,g=(type===1?6.5:3.2)*q*q,N=Math.round(strength(s,2,7,9)),size=strength(s,.5,1,1.4);let o=[0,0,0];
  for(let j=0;j<N;j++){const e=hash(n*17+p.a*5.3+j*2.7+(dir<0?9:0)),e2=hash(n*7+p.a*11.1+j*3.9),core=j<N*.35;
    const R=(core?12+14*e:34+34*e)*size*(dir<0?.6:1),x=Math.exp(-drag*q),pos=R*(1-x)-g*dir,v=R*drag*x,life=(type===1?2.3:1.35)+e2*1.1,a=q/life;if(a>1||pos<-3)continue;
    const d=pos-D;if(d<-3)continue;
    const tail=1.5+v*(type===1?.4:.15)+(type===1?9*Math.min(1,q):0),lum=(1-a**3)*(a>.55?.62+.38*Math.sin(q*13+e*40):1); /* gentle shimmer while dying */
    const f=d<0?Math.exp(-((d/1)**2)):Math.exp(-((d/1.2)**2))+.55*Math.exp(-d/tail)*(.55+.45*p.r);
    let c=type===1?GOLDS:type===2?[210,225,255]:core?B:type===3&&q>.65?mix(A,B,sm((q-.65)*4)):A;
    c=mix([255,250,235],c,sm(q*6));c=mix(c,EMB,sm((a-.72)*3)*.75);if(d>0)c=mix(c,type===2?[255,190,110]:c,cl(d/tail)*.8);
    o=add(o,mul(c,cl(f*lum)))}
  const pop=type===2||type===1?strength(s,.03,.32,.6):strength(s,0,.07,.25); /* crackle: each LED can pop once, then die */
  if(p.r2<pop&&D<56){const tp=.7+1.7*p.r,w=q-tp;if(w>0)o=add(o,mul(type===1?[255,200,110]:[255,245,225],Math.exp(-w*8)*.95))}
  return add(o,mul(mix([255,245,225],A,.35),Math.exp(-q*13)*Math.exp(-D/16))) /* burst flash */
}

/* 11 Golden glow */
DRAW.golden=(p,t,s)=>{const w=.5-.5*Math.cos(t-p.q*1.1);return mul(mix([255,160,20],[255,235,200],sm(w)),1-strength(s,.1,.45,.9)*(1-w))};

/* 95 Northern lights */
DRAW.north=(p,t,s)=>{const w=p.x*1.6+.5*Math.sin(p.y*4-t*.35)+.3*Math.sin(p.x*3+t*.5),b=.35+.65*(.5+.5*Math.sin(w*strength(s,1.5,5.5,13)+t*.7))**1.5;return mul(pal(NORTH,w*.22+t*.04+p.y*.25),b)};

/* 21 Charge up */
DRAW.charge=(p,t,s)=>{const night=o=>o.map((v,i)=>Math.max(v,[0,6,48][i])),c=frac(t*.08),tip=(1-p.u)*ARMS[p.a].len/G.H;
  if(c<.76){const k=c/.76,lvl=k**1.4*1.12,fast=1-sm((k-.5)/.35); /* pulses melt into a steady stream before they get fast enough to flicker */
    const w=frac(p.q*strength(s,1.5,3,6)-2.5*k-13*k**4),pulse=sm((1-w)*12)*w**(5-3*k);
    const under=sm((lvl-p.q)*7),body=under*(.16+.62*k*k),v=body+pulse*(.65+.35*k)*(.25+.75*fast);
    const crack=k>.55&&vn(p.q*40,t*7+p.a*9)>.86-.1*k?(k-.55)*1.4:0;
    return night(add(mul(chg(k*.8+(p.q-.5)*.22+pulse*.12),cl(v+.05)),mul([255,255,255],cl(crack+Math.exp(-tip*(26-14*k))*k**3))))}
  if(c<.79)return night(mul([255,190,60],Math.exp(-tip*60)*(1-(c-.76)/.03*.6))); /* a held breath: only the tips glow */
  const b=(c-.79)/.21,d=b*3.2-tip;if(d<0)return night([0,0,0]);return night(add(mul(mix([255,255,255],mix([255,170,30],CHG[0],sm((b-.45)*1.9)),sm(d*2.2)),(1-b)**.7),mul(CHG[0],.07*sm(b))))};

/* 71 Bonfire */
DRAW.bonfire=(p,t,s)=>heat((1.15-p.q*(1.25-s.z*.7))*(.35+.95*flame(p,t)));

/* 72 Every arm burning */
DRAW.armfire=(p,t,s)=>{const q=p.a===4?p.q:p.u,n=.65*vn(q*6-t*2.6,p.a*5.3)+.35*vn(q*15-t*5,p.a*3.1);return heat((1.1-q*(1.05-s.z*.6))*(.35+.95*n))};

/* 73 Lava flow */
DRAW.lava=(p,t,s)=>{const n=vn(p.y*7+t*.45,p.x*5),m=vn(p.y*19+t*.6,p.x*11+3);return heat(.16+sm((n*.75+m*.35-.5+s.z*.3)*2.6)*.72)};

/* 74 Embers */
DRAW.embers=(p,t,s)=>{const n=Math.round(strength(s,2,11,24)),l=strength(s,.03,.06,.16);let h=sm((strength(s,.12,.3,.55)-p.q)*5)*(.4+.35*vn(p.q*16,t*1.1+p.x))+.05;for(let i=0;i<n;i++){const e=t*(.16+.1*hash(i+2))+hash(i),k=Math.floor(e),arm=Math.floor(hash(i*31+k)*9),f=frac(e)*1.1,on=p.a===arm||(p.a===4&&p.q<ARMS[arm].start/(ARMS[0].start+ARMS[0].len));if(on){const d=f-p.q;if(d>-.008&&d<l)h=Math.max(h,(1-Math.max(0,d)/l)*(1-f*.45))}}return heat(h)};

/* 70 Volcano */
DRAW.volcano=(p,t,s)=>{const c=frac(t*.1),n=vn(p.q*8-t*.8,p.x*4),b=c<.42?sm(c/.42):c<.62?1:1-sm((c-.62)/.2);
  let h=sm((.14+.32*b-p.q)*9)*(.42+.3*b+.25*n*(.5+b));
  h=Math.max(h,.1+.16*sm(vn(p.q*14,p.x*7)*2.4-1.3));
  if(c>=.42&&c<.64){const f=.4+(c-.42)/.22*1.5,d=f-p.q;if(d>0)h=Math.max(h,1-d*.35-.3*vn(p.q*12-t*5,p.x*6));if(d>0&&d<.08)h=1}
  if(c>=.64){const k=(c-.64)/.36;h=Math.max(h,(1-k)**1.2*(.35+.6*vn(p.q*10+t*1.6,p.x*6)))}
  return heat(h)};


/* 58 Bubbles */
DRAW.bubbles=(p,t,s)=>{const[x,y]=XY(p,0,0),n=Math.round(strength(s,2,9,18)),big=strength(s,.7,1,1.4);let v=0;for(let i=0;i<n;i++){const e=t*(.1+.07*hash(i+8))+hash(i),k=Math.floor(e),R=(.045+.07*hash(i*3+k))*big,X=(hash(i*7+k*3)*2-1)*.36+.03*Math.sin(t*1.4+i),d=Math.hypot(x-X,y-(-.12+frac(e)*1.3));v=Math.max(v,gs(d-R,.013),d<R?.3:0,gs(Math.hypot(x-X+R*.4,y-(-.12+frac(e)*1.3)-R*.4),.02))}return sea(.2+.1*p.y+v*.75)};


/* 79 Crashing wave */
DRAW.crash=(p,t,s)=>{const c=frac(t*.13),f=c<.45?-1.4+3*(c/.45)**1.5:1.6-3*sm((c-.45)/.55),d=f-p.x-(p.y-.6)*(c<.45?.5:-.3),top=strength(s,.3,.95,1.7)-p.y;if(c<.45)return d<0?sea(.05):sea(.32+.12*vn(p.x*9-t*3,p.y*14)+.75*Math.exp(-d*strength(s,10,5,1.6))*cl(top*3+.3));const k=(c-.45)/.55;return d<0?sea(.05+.1*(1-k)*vn(p.x*12,p.y*20+t)):sea(.3+strength(s,.1,.35,.8)*(1-k)*vn(p.x*11+t*1.5,p.y*17)+.15*Math.exp(-d*8))};

/* 80 Waterfall */
DRAW.falls=(p,t,s)=>{const n=.6*vn(p.q*9+t*2.3,p.a===4?0:p.x*2),m=.4*vn(p.q*26+t*4.6,p.x*6);return sea(.14+(n+m)*(.4+s.z*.45)+.55*Math.exp(-p.q*14)*(.6+.4*vn(p.q*30,t*3))+.22*Math.exp(-(1-p.u)*14))};

/* 81 Fountain */
DRAW.fountain=(p,t,s)=>{const w=frac(p.q*1.6-t*.55),up=w**strength(s,8,3.75,1.2)*sm((1-w)*14),r=hash(p.a*7+3),dr=frac(p.u*strength(s,1,2.5,5)+t*.4+r),fall=p.a===4?0:Math.max(0,1-dr*8);return sea(.1+.62*up+.4*fall)};

/* 82 Raindrops */
DRAW.drops=(p,t,s)=>{let v=0;const n=3+Math.round(s.z*5);for(let i=0;i<n;i++){const e=t*.32+i/n,k=Math.floor(e),g=e-k,cx=hash(k*13+i*7)*2-1,cy=.35+.55*hash(k*17+i*3),d=Math.hypot((p.x-cx)*.39,p.y-cy),r=g*.55;v+=Math.exp(-(((d-r)/.028)**2))*(1-g)**1.3+.35*Math.exp(-(((d-r*.6)/.022)**2))*(1-g)**2}return sea(.13+.05*Math.sin(p.y*12+p.x*5-t)+v*.8)};

/* 83 Underwater */
DRAW.deep=(p,t,s)=>{const X=p.x*4,Y=p.y*9,a=Math.sin(X+t*.7+Math.sin(Y*.8+t*.4)*1.4),b=Math.sin(Y-t*.55+Math.sin(X*.9-t*.5)*1.6),n=(1-Math.abs(a+b)/2)**strength(s,14,5,1.5);return sea(.14+p.y*.24+n*.5)};

/* 52 Growing tree */
DRAW.tree=(p,t,s)=>{const c=frac(t*.045),bark=[105,42,8],sky=[50,140,235],end=sm((c-.94)/.06);if(p.q>sm(c/.22)*1.05)return sky;let o=mul(bark,.5+.35*vn(p.q*20,p.x*9));const crown=p.a===4?sm((p.u-.62)*8):sm((p.u-.12)*6),leaf=crown*edge(cl((c-.2)/.18)*strength(s,.35,1.05,1.05)-p.r,.08);
  if(leaf<=0)return mix(o,sky,end);const wind=.8+.2*Math.sin(t*2+p.x*4+p.y*6),aut=edge(cl((c-.58)/.16)*1.1-p.r2,.1);let g=mix([10,150,15],[90,200,20],p.r);const bl=p.r2<strength(s,0,.45,1)?sm((c-.36)/.06)*(1-sm((c-.5)/.08)):0;g=mix(g,[255,90,150],bl);g=mix(g,p.r<.5?[255,75,0]:[235,25,5],aut);const gone=edge(cl((c-.76)/.15)*1.1-hash(p.i+55),.08);o=mix(o,mul(g,wind),leaf*(1-gone));
  if(c>.76&&c<.97)o=add(o,mul([255,80,0],falling(p,t,26,.2,.045,.022,9)));return mix(o,sky,end)};


/* 56 Galaxy */
DRAW.galaxy=(p,t,s)=>{const[x,y]=XY(p),d=Math.hypot(x,y),v=(.5+.5*Math.cos(2*Math.atan2(y,x)-7*Math.log(d+.06)+t*.8))**strength(s,6,2,.5);let o=mul(mix([190,60,255],[20,70,255],cl(d*2.4)),.08+v*.85*Math.exp(-d*.9));o=add(o,mul([255,190,90],Math.exp(-d*13)));return p.r2<.07?add(o,mul([255,255,255],(.5+.5*Math.sin(t*(1+p.r*2)+p.r*50))**3*.9)):o};

/* 59 Meteor shower */
DRAW.meteors=(p,t,s)=>{const[x,y]=XY(p,.62);let o=mul([200,215,255],p.r2<.06?(.5+.5*Math.sin(t*(1+p.r)+p.r*30))**3*.5:0);o=add(o,[3,5,34]);const n=Math.round(strength(s,1,7,14)),wide=strength(s,.016,.022,.032),l=strength(s,8,5,2.5);for(let i=0;i<n;i++){const e=t*(.3+.2*hash(i+2))+hash(i*3),k=Math.floor(e),off=(hash(k*7+i*5)-.5)*.95,d=y-(.75-frac(e)*2.1),w=gs(x-off,wide);if(d>-.02)o=add(o,mul(mix([255,255,255],[70,130,255],cl(d*3)),w*Math.exp(-Math.max(0,d)*l)))}return o};

/* 60 Fireworks */
DRAW.fireworks=(p,t,s)=>{let o=[0,0,0];const k=Math.floor(t/2.9);for(let n=k-2;n<=k;n++)o=add(o,shell(p,t-n*2.9-hash(n+5)*1.1,n,s));return o};

/* 39 God Bless America */
DRAW.america=(p,t,s)=>{const k=strength(s,.03,.28,.45),w=1-k+k*Math.sin(p.x*5-t*2.4+p.y*2);if(p.x<-.02&&p.y>.62){const tw=p.r2<strength(s,.04,.2,1)?Math.max(0,Math.sin(frac(t*(.25+p.r*.3)+p.r*9)*PI*2))**2:0;return mix(mul([0,20,255],w),[255,255,255],tw)}return Math.floor((p.y+.012*Math.sin(p.x*5-t*2.4))*13)%2?mul([255,255,255],w):mul([255,0,0],w)};

/* 140 Ball pit. Big balls shoot up from the foot, each its own way, and fall back down across the branches. Every spot takes its turn: k = how many times it threw already */
const PIT=[[255,20,20],[20,70,255],[255,190,0],[0,200,40],[255,80,0],[150,30,255],[255,40,130],[0,190,220]],PITN=8;
DRAW.ballpit=(p,t,s)=>{const[x,y]=XY(p,0,0),big=strength(s,.07,.135,.22),C=3.8;let o=[0,0,0];
  for(let i=0;i<PITN;i++){const e=t/C-(i+.6*hash(i*3.3+1))/PITN,k=Math.floor(e),q=i*7.7+k*3.1,R=big*(.8+.4*hash(q)),peak=.6+.5*hash(q+1),v=Math.sqrt(2*(peak+R)),c=frac(e)*C;if(k<0||c>2*v)continue; /* gravity is 1 menorah height per second, every second. It starts and ends just below the foot */
    const X=x-(hash(q+2)*2-1)*.72*c/(2*v),Y=y-(v*c-c*c/2-R),d=Math.hypot(X,Y)/R;if(d>1.3)continue;
    if(d>=1)o=mul(o,.1+.9*cl((d-1)/.3)); /* a dark rim, so that balls in front of each other stay apart */
    o=mix(o,mix(mul(PIT[((i*3+k*5)%8+8)%8],1-.6*Math.min(1,d**4)),[255,255,255],.65*gs(Math.hypot(X+R*.35,Y-R*.4)/R,.3)),cl((1-d)*R/.012+.5))}
  return o};
