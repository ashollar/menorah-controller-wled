/* Water. All in the sea colors below */
const SEA=[[0,4,40],[0,30,130],[0,95,200],[0,190,210],[150,240,240],[255,255,255]];
const sea=k=>{k=cl(k)*5;const i=Math.min(4,Math.floor(k));return mix(SEA[i],SEA[i+1],k-i)};

/* 79 Crashing wave */
DRAW.crash=(p,t,s)=>{const c=frac(t*.13),f=c<.45?-1.4+3*(c/.45)**1.5:1.6-3*sm((c-.45)/.55),d=f-p.x-(p.y-.6)*(c<.45?.5:-.3),top=.75+s.z*.4-p.y;if(c<.45)return d<0?sea(.05):sea(.32+.12*vn(p.x*9-t*3,p.y*14)+.75*Math.exp(-d*5)*cl(top*3+.3));const k=(c-.45)/.55;return d<0?sea(.05+.1*(1-k)*vn(p.x*12,p.y*20+t)):sea(.3+.35*(1-k)*vn(p.x*11+t*1.5,p.y*17)+.15*Math.exp(-d*8))};

/* 80 Waterfall */
DRAW.falls=(p,t,s)=>{const n=.6*vn(p.q*9+t*2.3,p.a===4?0:p.x*2),m=.4*vn(p.q*26+t*4.6,p.x*6);return sea(.14+(n+m)*(.4+s.z*.45)+.55*Math.exp(-p.q*14)*(.6+.4*vn(p.q*30,t*3))+.22*Math.exp(-(1-p.u)*14))};

/* 81 Fountain */
DRAW.fountain=(p,t,s)=>{const w=frac(p.q*1.6-t*.55),up=w**(5-s.z*2.5)*sm((1-w)*14),r=hash(p.a*7+3),dr=frac(p.u*(1.5+s.z*2)+t*.4+r),fall=p.a===4?0:Math.max(0,1-dr*8);return sea(.1+.62*up+.4*fall)};

/* 82 Raindrops */
DRAW.drops=(p,t,s)=>{let v=0;const n=3+Math.round(s.z*5);for(let i=0;i<n;i++){const e=t*.32+i/n,k=Math.floor(e),g=e-k,cx=hash(k*13+i*7)*2-1,cy=.35+.55*hash(k*17+i*3),d=Math.hypot((p.x-cx)*.39,p.y-cy),r=g*.55;v+=Math.exp(-(((d-r)/.028)**2))*(1-g)**1.3+.35*Math.exp(-(((d-r*.6)/.022)**2))*(1-g)**2}return sea(.13+.05*Math.sin(p.y*12+p.x*5-t)+v*.8)};

/* 83 Underwater */
DRAW.deep=(p,t,s)=>{const X=p.x*4,Y=p.y*9,a=Math.sin(X+t*.7+Math.sin(Y*.8+t*.4)*1.4),b=Math.sin(Y-t*.55+Math.sin(X*.9-t*.5)*1.6),n=(1-Math.abs(a+b)/2)**(7-s.z*4);return sea(.14+p.y*.24+n*.5)};

/* 58 Bubbles */
DRAW.bubbles=(p,t,s)=>{const[x,y]=XY(p,0,0);let v=0;for(let i=0;i<5+s.z*7;i++){const e=t*(.1+.07*hash(i+8))+hash(i),k=Math.floor(e),R=.045+.07*hash(i*3+k),X=(hash(i*7+k*3)*2-1)*.36+.03*Math.sin(t*1.4+i),d=Math.hypot(x-X,y-(-.12+frac(e)*1.3));v=Math.max(v,gs(d-R,.013),d<R?.3:0,gs(Math.hypot(x-X+R*.4,y-(-.12+frac(e)*1.3)-R*.4),.02))}return sea(.2+.1*p.y+v*.75)};
