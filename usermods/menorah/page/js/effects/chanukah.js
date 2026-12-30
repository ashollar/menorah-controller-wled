/* Made for a menorah: they follow its arms, flames and nights */
const CHG=[[10,0,120],[0,60,255],[130,0,255],[255,0,130],[255,90,0],[255,190,30],[255,245,215]];
const chg=k=>{k=cl(k)*6;const i=Math.min(5,Math.floor(k));return mix(CHG[i],CHG[i+1],k-i)};

/* 18 Rise to the flames */
DRAW.rise=(p,t,s)=>{const v=tail(frac(t*.32)*1.5-p.q,.04+s.z*.7);return mix(under(s),s.A,v)};

/* 19 Count the nights */
DRAW.count=(p,t,s)=>{const N=s.n||8,c=(t*.7)%(N+5),k=ORDER.indexOf(p.a),out=1-sm((c-N-4.3)/.7),u=k<0?sm(c)*1.2:k<N?cl(c-1-k)*1.2:0;return mix(under(s),s.A,p.u<u?out:0)};

/* 24 Traveling light */
DRAW.travel=(p,t,s)=>{const n=1+Math.round(s.z*3.4),L=ROUTE.L;let v=0;for(let i=0;i<n;i++)v=Math.max(v,trail(p.rt,L,t*105+i*L/n,13));return add(mix(s.B,s.A,cl(v*1.5)),mul([255,255,255],cl(v*3-2.5)))};

/* 25 Painter */
DRAW.paint=(p,t,s)=>{const L=ROUTE.L,e=t*125/L,k=Math.floor(e),h=frac(e)*L,X=nth(k),Y=nth(k-1);return add(p.rt[0]<h?X:Y,mul([255,240,200],cl(trail(p.rt,L,h,5)*1.1)))};

/* 26 Twin travelers */
DRAW.twins=(p,t,s)=>{const n=1+Math.round(s.z*2),L=TWIN.L;let v=0;for(let i=0;i<n;i++)v=Math.max(v,trail(p.tw,L,t*70+i*L/n,12));return add(mix(s.B,s.A,cl(v*1.5)),mul([255,255,255],cl(v*3-2.5)))};

/* 28 Dreidel spin */
DRAW.spin=(p,t,s)=>{const v=Math.max(0,Math.cos(p.x*1.7-((t*1.7)%(2*PI)-PI)))**(5-s.z*4);return mix(mul(s.B,.15),s.A,v)};

/* 21 Charge up */
DRAW.charge=(p,t,s)=>{const night=o=>o.map((v,i)=>Math.max(v,[0,6,48][i])),c=frac(t*.08),tip=(1-p.u)*ARMS[p.a].len/G.H;
  if(c<.76){const k=c/.76,lvl=k**1.4*1.12,fast=1-sm((k-.5)/.35); /* pulses melt into a steady stream before they get fast enough to flicker */
    const w=frac(p.q*(2+s.z*2)-2.5*k-13*k**4),pulse=sm((1-w)*12)*w**(5-3*k);
    const under=sm((lvl-p.q)*7),body=under*(.16+.62*k*k),v=body+pulse*(.65+.35*k)*(.25+.75*fast);
    const crack=k>.55&&vn(p.q*40,t*7+p.a*9)>.86-.1*k?(k-.55)*1.4:0;
    return night(add(mul(chg(k*.8+(p.q-.5)*.22+pulse*.12),cl(v+.05)),mul([255,255,255],cl(crack+Math.exp(-tip*(26-14*k))*k**3))))}
  if(c<.79)return night(mul([255,190,60],Math.exp(-tip*60)*(1-(c-.76)/.03*.6))); /* a held breath: only the tips glow */
  const b=(c-.79)/.21,d=b*3.2-tip;if(d<0)return night([0,0,0]);return night(add(mul(mix([255,255,255],mix([255,170,30],CHG[0],sm((b-.45)*1.9)),sm(d*2.2)),(1-b)**.7),mul(CHG[0],.07*sm(b))))};

/* 48 Spinning dreidel */
DRAW.dreidel=(p,t,s)=>{let[x,y]=XY(p,.16*Math.sin(t*1.1),.6);x-=.05*Math.sin(t*.6);const k=1.05+s.z*.5;x/=k;y/=k;const w=y>.15?(y<.33?.035:0):y>-.1?.2:y>-.33?.2*(y+.33)/.23:0,i=edge(w-Math.abs(x),.015);if(!w)return s.B;const f=Math.floor(Math.asin(cl(x/w,-1,1))/PI*2+t*1.6);return mix(s.B,((f%2)+2)%2?s.A:mul(s.A,.45),i)};

/* 66 Shamash lighthouse */
DRAW.lighthouse=(p,t,s)=>mix(under(s),s.A,beam(p,0,1,-PI/2+Math.sin(t*.9)*1.35,.16+s.z*.35));
