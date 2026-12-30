/* Fire, embers and lava */
const HOT=[[0,0,0],[110,6,0],[235,38,0],[255,120,0],[255,190,40],[255,235,170]];
const heat=h=>{h=cl(h)*5;const i=Math.min(4,Math.floor(h));return mix(HOT[i],HOT[i+1],h-i)};
const flame=(p,t)=>.65*vn(p.q*9-t*2.4,p.x*4)+.35*vn(p.q*22-t*4.6,p.x*9+7);

/* 71 Bonfire */
DRAW.bonfire=(p,t,s)=>heat((1.15-p.q*(1.25-s.z*.7))*(.35+.95*flame(p,t)));

/* 72 Every arm burning */
DRAW.armfire=(p,t,s)=>{const q=p.a===4?p.q:p.u,n=.65*vn(q*6-t*2.6,p.a*5.3)+.35*vn(q*15-t*5,p.a*3.1);return heat((1.1-q*(1.05-s.z*.6))*(.35+.95*n))};

/* 77 Fire in your colors */
DRAW.cfire=(p,t,s)=>{const h=cl((1.15-p.q*(1.2-s.z*.7))*(.3+1*flame(p,t)));return mul(mix(s.A,s.B,sm(h*1.5-.55)),sm(h*2))};

/* 73 Lava flow */
DRAW.lava=(p,t,s)=>{const n=vn(p.y*7+t*.45,p.x*5),m=vn(p.y*19+t*.6,p.x*11+3);return heat(.16+sm((n*.75+m*.35-.5+s.z*.3)*2.6)*.72)};

/* 74 Embers */
DRAW.embers=(p,t,s)=>{let h=sm((.3-p.q)*5)*(.4+.35*vn(p.q*16,t*1.1+p.x))+.05;for(let i=0;i<5+s.z*10;i++){const e=t*(.16+.1*hash(i+2))+hash(i),k=Math.floor(e),arm=Math.floor(hash(i*31+k)*9),f=frac(e)*1.1,on=p.a===arm||(p.a===4&&p.q<ARMS[arm].start/(ARMS[0].start+ARMS[0].len));if(on){const d=f-p.q;if(d>-.008&&d<.06)h=Math.max(h,(1-Math.max(0,d)/.06)*(1-f*.45))}}return heat(h)};

/* 70 Volcano */
DRAW.volcano=(p,t,s)=>{const c=frac(t*.1),n=vn(p.q*8-t*.8,p.x*4),b=c<.42?sm(c/.42):c<.62?1:1-sm((c-.62)/.2);
  let h=sm((.14+.32*b-p.q)*9)*(.42+.3*b+.25*n*(.5+b));
  h=Math.max(h,.1+.16*sm(vn(p.q*14,p.x*7)*2.4-1.3));
  if(c>=.42&&c<.64){const f=.4+(c-.42)/.22*1.5,d=f-p.q;if(d>0)h=Math.max(h,1-d*.35-.3*vn(p.q*12-t*5,p.x*6));if(d>0&&d<.08)h=1}
  if(c>=.64){const k=(c-.64)/.36;h=Math.max(h,(1-k)**1.2*(.35+.6*vn(p.q*10+t*1.6,p.x*6)))}
  return heat(h)};
