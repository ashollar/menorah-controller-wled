/* Things that move, bounce, fall or fly */
/* bumper lights: 5 tracks (4 matching pairs of arms, tip to tip, plus the stem). Equal balls in one dimension swap speeds when they hit,
   so free paths sorted by position are exact collisions; rank*2R keeps the balls from overlapping. Worked out once per frame */
const BR=2.4, bump={t:-1};
function bumpers(t,z){
  if(bump.t===t&&bump.z===z&&bump.g===LED)return bump.tr;
  bump.t=t;bump.z=z;bump.g=LED;
  return bump.tr=[0,1,2,3,4].map(k=>{const L=k===4?ARMS[4].len:2*ARMS[k].len,n=Math.max(2,Math.min(Math.floor(L/16),2+Math.round(z*4))),F=L-2*BR*n;
    const q=[...Array(n)].map((_,i)=>F*tri((t*(24+40*hash(k*9+i+2)))/(2*F)+hash(k*5+i*3+1))).sort((a,b)=>a-b);
    return{pos:q.map((x,i)=>x+BR*(2*i+1)),hit:q.slice(1).map((x,i)=>[(x+q[i])/2+BR*(2*i+2),Math.exp(-(x-q[i])/1.6)])}});
}
/* height 0..1 of a ball launched from the joint, bouncing lower each time, then kicked up again; second value: impact strength */
const hop=(time,len)=>{const Tr=2*Math.sqrt(2*len/95),e=.78;let sum=0;for(let k=0;k<7;k++)sum+=Tr*e**k;let q=((time%sum)+sum)%sum;for(let k=0;k<7;k++){const d=Tr*e**k;if(q<d){const f=q/d;return[4*f*(1-f)*e**(2*k),Math.exp(-q*9)*e**k]}q-=d}return[0,0]};
/* block stack: one block per step down the stem. Once the stack passes a joint, that pair of arms gets a block from each tip on the same step. Timeline is worked out once per size and geometry */
const TET=[.5,.13,.78,.35,0,.62,.07], blockC=m=>{if(!S.pal?.c)return hsv(TET[m%7]);const b=rgb(S.B)+'',c=S.pal.c.filter(x=>x+''!==b);return c.length?c[m%c.length]:rgb(S.A)} /* never the background color */, tet={};
function tetris(z){
  if(tet.z===z&&tet.g===LED)return tet;
  const B=9.5-z*6,st=ARMS[4],mk=(L,from)=>{const n=Math.max(2,Math.round(L/B));return{n,b:L/n,L,from}};
  const stem=mk(st.len,0),tr=ARMS.map(r=>r.a===4?stem:mk(r.len,Math.ceil((r.y0-st.y0)/stem.b))),N=Math.max(...tr.map(q=>q.from+q.n)),at=[0];
  for(let m=0;m<N;m++)at.push(at[m]+Math.max(.34,.9-.6*m/N)); /* speeds up like the game */
  return Object.assign(tet,{z,g:LED,tr,N,at,end:at[N]+.5,P:at[N]+3.2});
}

/* 1 Bumper lights */
DRAW.bumper=(p,t,s)=>{const k=p.a===4?4:Math.min(p.a,8-p.a),q=bumpers(t,s.z)[k],h=p.u*ARMS[p.a].len,x=p.a===4?h:p.a<4?ARMS[p.a].len-h:ARMS[p.a].len+h;let o=under(s);
  q.pos.forEach((b,i)=>{o=mix(o,s.A,cl((BR-Math.abs(x-b))/.9+.3))});q.hit.forEach(([c,v])=>{if(v>.05)o=add(o,mul([255,240,200],v*gs(x-c,3.5)))});return o};

/* 2 Bouncing lights */
DRAW.bounce=(p,t,s)=>{const pr=p.a===4?4:Math.min(p.a,8-p.a),L=ARMS[p.a].len,[y,v]=hop(t*(.75+s.z*.5)+pr*1.7,L-3),d=Math.abs(p.u*L-1.5-y*(L-3));return add(mix(s.B,s.A,cl((3-d)/1+.3)),mul([255,240,200],v*gs(p.u*L,5)))};

/* 5 Bouncing ball */
DRAW.ball=(p,t,s)=>{const[x,y]=XY(p,0,0),bx=.34*(tri(t*.13)*2-1),by=.17+.62*Math.abs(Math.sin(t*1.35));return mix(s.B,s.A,edge(.1+s.z*.12-Math.hypot(x-bx,y-by),.02))};

/* 7 Swinging pendulum */
DRAW.pendulum=(p,t,s)=>{const x=p.x*.39,y=p.y-.985,w=.024+s.z*.03;let v=0;
  for(let i=0;i<8;i++){const a=.72*Math.cos((t-i*.035)*1.7),u=x*Math.sin(a)-y*Math.cos(a),d=Math.abs(x*Math.cos(a)+y*Math.sin(a));if(u>-.03&&u<.97)v=Math.max(v,edge(w-d,.014)*(i?.45*(1-i/8):1))}return mix(s.B,s.A,v)};

/* 8 Falling blocks */
DRAW.stack=(p,t,s)=>{ /* colors: hue() palette via blockC */
  const q=tetris(s.z),c=t%q.P,k=q.tr[p.a],h=p.u*k.L,run=Math.floor(t/q.P)*3;let m=0;while(m<q.N&&c>=q.at[m+1])m++;
  let o=s.B;const piece=(pos,j)=>{const d=Math.min(h-pos,pos+k.b-h)-.35;o=mix(o,blockC(j+run),cl(d/.5+.5))};
  const j=Math.floor(h/k.b),step=j+k.from,G=p.a===4?430:330,land=x=>Math.sqrt(2*Math.max(0,k.L-x*k.b)/G);
  if(step<m||(step===m&&c-q.at[m]>=land(j))){const age=c-q.at[step]-land(j);piece(j*k.b,step);o=add(o,mul([255,255,255],.45*Math.exp(-age*9)))}
  const f=m-k.from;if(m<q.N&&f>=0&&f<k.n){const e=c-q.at[m];if(e<land(f))piece(k.L-.5*G*e*e,m)}
  if(c>q.end){const w=(c-q.end)/1.1-p.q;o=mix(o,s.B,sm(w*5));o=add(o,mul([255,255,255],w>0?Math.exp(-w*7)*.8:0))}return o};

/* 35 Comets */
DRAW.comets=(p,t,s)=>{const r=hash(p.a+3),v=tail(frac(t*(.35+r*.25)+r*5)*1.5-p.u,.2+s.z*.5);return mix(under(s),s.A,v)};

/* 50 Orbiting lights */
DRAW.orbit=(p,t,s)=>{const[x,y]=XY(p);let a=0,b=0;for(let i=0;i<11;i++){const q=t*1.2-i*.085,f=1-i/11,w=.05+s.z*.05,X=.33*Math.sin(q),Y=.26*Math.sin(2*q);a=Math.max(a,f*gs(Math.hypot(x-X,y-Y),w));b=Math.max(b,f*gs(Math.hypot(x+X,y+Y),w))}return add(mul(s.B,.16),add(mul(s.A,a),mul(mix(s.B,[255,255,255],.5),b)))};

/* 47 Lava lamp */
DRAW.blobs=(p,t,s)=>{const[x,y]=XY(p,0,.5);let v=0;for(let i=0;i<5;i++){const R=.07+.05*hash(i+3)+s.z*.05;v+=R*R/(((x-.27*Math.sin(t*(.23+i*.05)+i*2.1))**2)+((y-.5*Math.sin(t*(.31+i*.04)+i*1.7))**2)+.0004)}return mix(s.B,s.A,edge(v-1,.25))};

/* 131 Confetti */
DRAW.confetti=(p,t,s)=>{const q=p.u*ARMS[p.a].len/2.2,c=Math.floor(q),i=p.a*97+c,e=t*(.22+.2*hash(i))+hash(i+.5)*9,n=Math.floor(e),v=hash(i*3.1+n*7.7)<.25+.7*s.z?Math.sin(PI*(e-n))**2*sm(2.4-Math.abs(q-c-.5)*4):0;return mix(mul(nth(0),.07),nth(Math.floor(hash(i*1.7+n*3.3)*60)),v)};

/* 68 Searchlights */
DRAW.search=(p,t,s)=>{const w=.07+s.z*.12;return mix(under(s),s.A,Math.max(beam(p,-1.3,-.1,1.05+.42*Math.sin(t*.8),w),beam(p,1.3,-.1,PI-1.05+.42*Math.sin(t*.63+1),w)))};

/* 39 God Bless America */
DRAW.america=(p,t,s)=>{const w=.72+.28*Math.sin(p.x*5-t*2.4+p.y*2);if(p.x<-.02&&p.y>.62){const tw=p.r2<.1+s.z*.2?Math.max(0,Math.sin(frac(t*(.25+p.r*.3)+p.r*9)*PI*2))**2:0;return mix(mul([0,20,255],w),[255,255,255],tw)}return Math.floor((p.y+.012*Math.sin(p.x*5-t*2.4))*13)%2?mul([255,255,255],w):mul([255,0,0],w)};
