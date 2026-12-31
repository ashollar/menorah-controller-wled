/* Things that move, in the colors of the theme: they bounce, fall, swing, turn or travel */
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
DRAW.ball=(p,t,s)=>{const[x,y]=XY(p,0,0),bx=.34*(tri(t*.13)*2-1),by=.17+.62*Math.abs(Math.sin(t*1.35));return mix(s.B,s.A,edge(strength(s,.06,.16,.34)-Math.hypot(x-bx,y-by),.02))};

/* 7 Swinging pendulum */
DRAW.pendulum=(p,t,s)=>{const x=p.x*.39,y=p.y-.985,w=strength(s,.014,.039,.11);let v=0;
  for(let i=0;i<8;i++){const a=.72*Math.cos((t-i*.035)*1.7),u=x*Math.sin(a)-y*Math.cos(a),d=Math.abs(x*Math.cos(a)+y*Math.sin(a));if(u>-.03&&u<.97)v=Math.max(v,edge(w-d,.014)*(i?.45*(1-i/8):1))}return mix(s.B,s.A,v)};

/* 8 Falling blocks */
DRAW.stack=(p,t,s)=>{ /* colors: hue() palette via blockC */
  const q=tetris(s.z),c=t%q.P,k=q.tr[p.a],h=p.u*k.L,run=Math.floor(t/q.P)*3;let m=0;while(m<q.N&&c>=q.at[m+1])m++;
  let o=s.B;const piece=(pos,j)=>{const d=Math.min(h-pos,pos+k.b-h)-.35;o=mix(o,blockC(j+run),cl(d/.5+.5))};
  const j=Math.floor(h/k.b),step=j+k.from,G=p.a===4?430:330,land=x=>Math.sqrt(2*Math.max(0,k.L-x*k.b)/G);
  if(step<m||(step===m&&c-q.at[m]>=land(j))){const age=c-q.at[step]-land(j);piece(j*k.b,step);o=add(o,mul([255,255,255],.45*Math.exp(-age*9)))}
  const f=m-k.from;if(m<q.N&&f>=0&&f<k.n){const e=c-q.at[m];if(e<land(f))piece(k.L-.5*G*e*e,m)}
  if(c>q.end){const w=(c-q.end)/1.1-p.q;o=mix(o,s.B,sm(w*5));o=add(o,mul([255,255,255],w>0?Math.exp(-w*7)*.8:0))}return o};

/* 47 Lava lamp */
DRAW.blobs=(p,t,s)=>{const[x,y]=XY(p,0,.5);let v=0;for(let i=0;i<5;i++){const R=.07+.05*hash(i+3)+strength(s,0,.025,.055);v+=R*R/(((x-.27*Math.sin(t*(.23+i*.05)+i*2.1))**2)+((y-.5*Math.sin(t*(.31+i*.04)+i*1.7))**2)+.0004)}return mix(s.B,s.A,edge(v-1,.25))};

/* 50 Orbiting lights */
DRAW.orbit=(p,t,s)=>{const[x,y]=XY(p);let a=0,b=0;for(let i=0;i<11;i++){const q=t*1.2-i*.085,f=1-i/11,w=strength(s,.035,.075,.16),X=.33*Math.sin(q),Y=.26*Math.sin(2*q);a=Math.max(a,f*gs(Math.hypot(x-X,y-Y),w));b=Math.max(b,f*gs(Math.hypot(x+X,y+Y),w))}return add(mul(s.B,.16),add(mul(s.A,a),mul(mix(s.B,[255,255,255],.5),b)))};

/* 35 Comets */
DRAW.comets=(p,t,s)=>{const r=hash(p.a+3),l=strength(s,.1,.45,1.2),v=tail(frac(t*(.35+r*.25)+r*5)*Math.max(1.5,1+l)-p.u,l);return mix(under(s),s.A,v)};

/* 131 Confetti */
DRAW.confetti=(p,t,s)=>{const q=p.u*ARMS[p.a].len/2.2,c=Math.floor(q),i=p.a*97+c,e=t*(.22+.2*hash(i))+hash(i+.5)*9,n=Math.floor(e),v=hash(i*3.1+n*7.7)<strength(s,.1,.6,1)?Math.sin(PI*(e-n))**2*sm(2.4-Math.abs(q-c-.5)*4):0;return mix(mul(nth(0),.07),nth(Math.floor(hash(i*1.7+n*3.3)*60)),v)};

/* 18 Rise to the flames */
DRAW.rise=(p,t,s)=>{const l=strength(s,.05,.39,1.2),v=tail(frac(t*.32)*Math.max(1.5,1+l)-p.q,l);return mix(under(s),s.A,v)};

/* 19 Count the nights */
DRAW.count=(p,t,s)=>{const N=s.n||8,c=(t*.7)%(N+5),k=ORDER.indexOf(p.a),out=1-sm((c-N-4.3)/.7),u=k<0?sm(c)*1.2:k<N?cl(c-1-k)*1.2:0;return mix(under(s),s.A,p.u<u?out:0)};

/* 24 Traveling light */
DRAW.travel=(p,t,s)=>{const n=Math.round(strength(s,1,3,7)),L=ROUTE.L;let v=0;for(let i=0;i<n;i++)v=Math.max(v,trail(p.rt,L,t*105+i*L/n,13));return add(mix(s.B,s.A,cl(v*1.5)),mul([255,255,255],cl(v*3-2.5)))};

/* 26 Twin travelers */
DRAW.twins=(p,t,s)=>{const n=Math.round(strength(s,1,2,5)),L=TWIN.L;let v=0;for(let i=0;i<n;i++)v=Math.max(v,trail(p.tw,L,t*70+i*L/n,12));return add(mix(s.B,s.A,cl(v*1.5)),mul([255,255,255],cl(v*3-2.5)))};

/* 25 Painter */
DRAW.paint=(p,t,s)=>{const L=ROUTE.L,e=t*125/L,k=Math.floor(e),h=frac(e)*L,X=nth(k),Y=nth(k-1);return add(p.rt[0]<h?X:Y,mul([255,240,200],cl(trail(p.rt,L,h,5)*1.1)))};

/* 28 Dreidel spin */
DRAW.spin=(p,t,s)=>{const v=Math.max(0,Math.cos(p.x*1.7-((t*1.7)%(2*PI)-PI)))**strength(s,12,3,.6);return mix(mul(s.B,.15),s.A,v)};

/* 48 Spinning dreidel */
DRAW.dreidel=(p,t,s)=>{let[x,y]=XY(p,.16*Math.sin(t*1.1),.6);x-=.05*Math.sin(t*.6);const k=strength(s,.7,1.3,1.6);x/=k;y/=k;const w=y>.15?(y<.33?.035:0):y>-.1?.2:y>-.33?.2*(y+.33)/.23:0,i=edge(w-Math.abs(x),.015);if(!w)return s.B;const f=Math.floor(Math.asin(cl(x/w,-1,1))/PI*2+t*1.6);return mix(s.B,((f%2)+2)%2?s.A:mul(s.A,.45),i)};

/* 66 Shamash lighthouse */
DRAW.lighthouse=(p,t,s)=>mix(under(s),s.A,beam(p,0,1,-PI/2+Math.sin(t*.9)*1.35,strength(s,.1,.335,.9)));


/* 68 Searchlights */
DRAW.search=(p,t,s)=>{const w=strength(s,.05,.13,.32);return mix(under(s),s.A,Math.max(beam(p,-1.3,-.1,1.05+.42*Math.sin(t*.8),w),beam(p,1.3,-.1,PI-1.05+.42*Math.sin(t*.63+1),w)))};

/* the caterpillar's way through one round, in inches: legs [arm, from, to, distance crawled before it]. At every joint it picks one of the 3 ways that aren't back, if it can one its own body isn't on.
   At a tip it comes out of the tip across, at the top of the stem out of the bottom, and the other way around. Then where the apples are: [arm, height on it, eaten at, there since] */
const CRAWL={};
function crawl(k){
  if(CRAWL.k===k&&CRAWL.g===LED)return CRAWL;
  const U=G.H/120,R=1100*U,BODY=90*U,st=ARMS[4],J=[0,1,2,3].map(a=>ARMS[a].y0-st.y0),legs=[],used=Array(9).fill(-1e9),apples=[];let d=0,n=0,back=1;
  const go=(a,x,y)=>{legs.push([a,x,y,d]);d+=Math.abs(y-x)},road=c=>c>1?5+n:c?n||4:n+1; /* c: 0 up, 1 down, 2 left, 3 right. Every road between two joints has a number */
  go(4,0,J[0]);
  for(let i=0;d<R&&legs.length<198;i++){
    const r=Math.floor(hash(k*31+i*7+2)*4);let c=-1,any=-1;
    for(let q=0;q<4&&c<0;q++){const w=(r+q)&3;if(w===back)continue;if(any<0)any=w;if(d-used[road(w)]>BODY)c=w}
    if(c<0)c=any;const id=road(c);
    if(c>1){const a=c===2?n:8-n;go(a,0,ARMS[a].len);go(8-a,ARMS[a].len,0)}
    else if(!c){if(n<3){go(4,J[n],J[n+1]);n++}else{go(4,J[3],st.len);go(4,0,J[0]);n=0}}
    else if(n){go(4,J[n],J[n-1]);n--}else{go(4,J[0],0);go(4,st.len,J[3]);n=3}
    used[id]=d;back=c^1}
  const place=x=>{const g=legs.find(g=>x<g[3]+Math.abs(g[2]-g[1]))||legs[0];return[g[0],g[1]+(x-g[3])*Math.sign(g[2]-g[1])]};
  const passed=(a,h,lo,hi)=>legs.some(g=>{const v=g[3]+Math.abs(h-g[1]);return g[0]===a&&h>=Math.min(g[1],g[2])&&h<=Math.max(g[1],g[2])&&v>lo&&v<hi});
  for(let i=0,since=0;i<20;i++){let x,a,h;for(let q=0;q<20;q++){x=since+(50+55*hash(k*13+i*5+3)+q*13)*U;[a,h]=place(x);if(h>3*U&&h<ARMS[a].len-3*U&&!passed(a,h,since-BODY,x-.1*U))break}if(x>R-70*U)break;apples.push([a,h,x,since]);since=x}
  return Object.assign(CRAWL,{k,g:LED,U,R,legs,apples})}

/* 135 Caterpillar */
DRAW.worm=(p,t,s)=>{const k=Math.floor(t*30/1100),{U,R,legs,apples}=crawl(k),head=t*30*U-k*R,h=p.u*ARMS[p.a].len;
  let o=mul([100,190,80],.75+.25*p.r),len=10*U;const grow=strength(s,3,8,15)*U;
  for(const[a,y,x,since]of apples){if(head>=x)len+=grow*sm((head-x)/(8*U));else if(head>=since&&p.a===a)o=mix(o,[255,0,0],cl((2.4*U*sm((head-since)/(6*U))-Math.abs(h-y))/(.8*U)+.5))}
  let b=1e9;for(const[a,x,y,d]of legs){if(a!==p.a||d>head+U||h<Math.min(x,y)||h>Math.max(x,y))continue;const q=head-d-Math.abs(h-x);if(q>-U&&q<len+U)b=Math.min(b,q)}
  if(b>1e8)return o;
  const f=b/(3.2*U),i=Math.max(0,Math.floor(f)),e=f-i;let c=mul(i?nth(i):mix(nth(0),[255,255,255],.6),.15+.85*sm(Math.min(e,1-e)*5)); /* round pieces, a light head */
  for(const g of apples)if(head>=g[2])c=mix(c,[255,40,10],.8*gs(head-b-g[2],1.6*U)*cl((head-g[2])/(3*U))); /* the apple it swallowed */
  return mix(o,c,cl(b/(.8*U)+.5)*cl((len-b)/(.8*U)+.5)*cl((R-head)/(25*U)))};

/* the marbles of round k, one at a time: the next one starts when the last one lies on the pile. When each starts, how it swings in its V, when it drops and when it lands. Everything is known from the start, so nothing has to be simulated.
   V = two branches from the same joint, seen as one track: 0 is the joint, minus is left, plus is right. Half the size of a marble is R, they lie D apart.
   Every round takes equally long, so the time left over goes into the pauses. gate = when it opens, P = the whole round */
const RUN={list:{}};
function marbles(k,z){
  if(RUN.z!==z||RUN.g!==LED)Object.assign(RUN,{z,g:LED,t:-1,list:{}});if(RUN.list[k])return RUN.list[k];
  const U=G.H/120,R=Math.max(2.4*U*strength({z},.8,1,1.7),2.5*39.37/G.density*G.per),D=2*R+.5*U,roll=100*U,fall=130*U,J=[0,1,2,3].map(a=>ARMS[a].y0-ARMS[4].y0),n=Math.min(20,Math.max(2,Math.floor(J[0]/D+.4))); /* the pile ends at the first joint, and every marble lands below it */
  const swing=(v,keep)=>{const L=[];let d=ARMS[v].len-R,at=0;for(let i=0;i<8&&(!i||d>1.5*R);i++,d*=keep){const T=Math.sqrt(2*d/roll);L.push([at,T,d]);at+=i?2*T:T}return{L,T:at}};
  const down=(v,i)=>Math.sqrt(2*(J[v]-(i+.5)*D)/fall),r=(i,j)=>hash(k*37+i*11+j*3.7+1),L=[];
  let W=0,sum=0,last=-1,o;for(let i=0;i<n;i++)W+=swing(i%4,.54).T+.45+down(3,i);
  for(let i=0;i<n;i++){if(i%4===0){o=[0,1,2,3];for(let q=3;q>0;q--){const j=Math.floor(r(i+q,1)*(q+1));[o[q],o[j]]=[o[j],o[q]]}if(o[0]===last)[o[0],o[1]]=[o[1],o[0]]} /* all four V's take a turn, in a new order each time */
    const v=last=o[i%4],m={i,v,side:r(i,3)<.5?-1:1,c:r(i,7),hj:J[v],y:(i+.5)*D,...swing(v,.42+.12*r(i,4))};m.fly=down(v,i);sum+=m.T+.2+m.fly;L.push(m)}
  let at=0;for(const m of L){m.start=at;m.drop=at+m.T+.2;m.land=m.drop+m.fly;at=m.land+(W-sum)/n}
  const gate=W+.3;if(Object.keys(RUN.list).length>8)RUN.list={};return RUN.list[k]={R,P:gate+n*.045+Math.sqrt(2*J[0]/fall)+.3,gate,roll,fall,L}}
/* where one marble is after c seconds: {s: place in its V} or {h: height in the stem}, null = not there. hit = how long ago it hit something */
function marbleAt(m,c,Q){
  if(c<m.start)return null;const{R,gate,roll,fall}=Q;let e=c-m.start,hit=9;
  if(e<m.T){let j=m.L.length-1;while(e<m.L[j][0])j--;const[at,T,d]=m.L[j];e-=at;const x=j?roll*T*e-roll*e*e/2:d-roll*e*e/2;return{s:m.side*(j&1?-x:x),hit,grow:cl((c-m.start)/.25)}}
  if(c<m.drop)return{s:0,hit};
  if(c<m.land){e=c-m.drop;return{h:m.hj-fall*e*e/2,hit}}
  e=c-m.land;const v=.22*Math.sqrt(2*fall*(m.hj-m.y));let h=m.y+Math.max(0,v*e-fall*e*e/2);hit=e;
  const out=c-gate-m.i*.045;if(out>0)h-=fall*out*out/2;return h<-R?null:{h,hit}}

/* 137 Marbles */
DRAW.marbles=(p,t,s)=>{
  if(RUN.t!==t||RUN.z!==s.z||RUN.g!==LED){const Q=marbles(0,s.z),k=Math.floor(t/Q.P),see=[];for(const m of marbles(k,s.z).L){const w=marbleAt(m,t-k*Q.P,Q);if(w)see.push({...w,m})}Object.assign(RUN,{t,see,R:Q.R})}
  const B=rgb(s.B)+'',C=(S.pal?.c||[s.A]).filter(c=>c+''!==B),cols=C.length?C:[s.A],h=p.u*ARMS[p.a].len,j=p.a===4?0:ARMS[p.a].y0-ARMS[4].y0,R=RUN.R;let o=s.B;
  for(const{s:x,h:y,hit,grow=1,m}of RUN.see){const d=y!==undefined?(p.a===4?Math.abs(h-y):Math.abs(j-y)+h):p.a===4?Math.abs(x)+Math.abs(h-m.hj):Math.min(p.a,8-p.a)===m.v?Math.abs((p.a<4?-h:h)-x):1e9;if(d>R*1.5)continue;
    /* a dark rim, so it stands out from the background and from its neighbors */
    const q=d/(R*grow||.01),c=cols[Math.floor(m.c*cols.length)];if(q>=1)o=mul(o,.15+.85*cl((q-1)/.5));o=mix(o,mix(mul(c,1-.45*Math.min(1,q*q*q)),[255,255,255],Math.max(.6*gs(q,.3),.8*Math.exp(-hit/.06))),cl((1-q)*R/.7+.5))}
  return o};

/* thick paint. Every tip pours strips of paint now and then, of a random length and color, and they all run down at the same speed. So what is at any spot is what left its tip some time ago.
   pour() = what a tip did at moment e: the color, how long before it that strip began (f), and how thick it is, thin where it ends (k). Without paint only how long until the next strip (g). Left and right never pour the same color together */
const pour=(a,e,every,cols)=>{const at=n=>(n+.5*hash(a*7.3+n*3.1+2))*every;let n=Math.floor(e/every);if(e<at(n))n--;if(n<0)return{k:0,g:at(0)-e};const g=at(n+1)-e;
  const long=Math.min(at(n+1)-at(n)-.35,every*(.3+.6*hash(a*4.9+n*6.7+5))),f=e-at(n);if(f>long)return{k:0,g};
  const N=cols.length,q=a>4?8-a:a,l=Math.floor(hash(q*5.7+n*9.1+4)*N);return{c:cols[a>4&&N>1?(l+1+Math.floor(hash(q*3.3+n*4.7+8)*(N-1)))%N:l],f,g:99,k:cl((long-f)/.3)}};
/* colors mix like paint, not like light: yellow and blue make green, white makes them lighter. L = [color, how much]. Kept as bright as what went in, and the gray that paint gets is taken out */
const paintMix=L=>{let w=0;const m=[0,0,0];for(const[c,k]of L){w+=k;for(let i=0;i<3;i++)m[i]+=k*c[i]**.6}let top=0,one=0,white=0;for(const[c,k]of L){top+=k/w*Math.max(...c);white+=k/w*Math.min(...c);one=Math.max(one,k/w)}
  const v=m.map(x=>(x/w)**(1/.6)),lo=Math.max(0,Math.min(...v)-white)*.9*Math.min(1,(1-one)*2.5),hi=Math.max(...v)-lo||1;return v.map(x=>(x-lo)/hi*top)};

/* 138 Mixing paint */
DRAW.paints=(p,t,s)=>{const U=G.H/120,v=11*U,every=strength(s,10,6,3.2),now=t+.3*Math.sin(t*.9),J=a=>ARMS[a].y0-ARMS[4].y0; /* it heaves a little, like something heavy */
  /* white paint can't be seen on white, so it stays out when the theme has two other colors */
  const all=S.pal?.c||[s.A,s.B],dark=all.filter(c=>Math.min(...c)<200),cols=dark.length>1?dark:all;
  /* what passes the joint of branches v and 8-v at moment e, d = how far below that joint it is by now. Alone a strip keeps its color. Where strips meet they mix: right under a joint still in streaks, further down one color */
  const under=(q,e,d)=>{const above=q===3?pour(4,e-(ARMS[4].len-J(3))/v,every,cols):under(q+1,e-(J(q+1)-J(q))/v,d+J(q+1)-J(q)),far=e-ARMS[q].len/v,k=1.5*Math.exp(-d/(11*U)),y=e*v/(2.6*U);
    const from=[[above,.4,0],[pour(q,far,every,cols),.3,31],[pour(8-q,far,every,cols),.3,67]],parts=from.filter(x=>x[0].k>0).map(([o,w,j])=>[o,o.k*Math.max(.02,w+k*(vn(y,q*13+j+.5)-.5))]);
    if(!parts.length)return{k:0,g:Math.min(...from.map(x=>x[0].g))};
    return{c:paintMix(parts.map(([o,w])=>[o.c,w])),f:Math.max(...parts.map(([o])=>o.f)),g:99,k:Math.max(...parts.map(([o])=>o.k))}};
  const h=p.u*ARMS[p.a].len;let o;
  if(p.a!==4)o=pour(p.a,now-(ARMS[p.a].len-h)/v,every,cols);
  else{let q=3;while(q>=0&&h<J(q))q--;q++;o=q>3?pour(4,now-(ARMS[4].len-h)/v,every,cols):under(q,now-(J(q)-h)/v,J(q)-h)}
  /* white as the canvas, with a little shadow in front of the paint. It isn't full white, or the colors would drown in it */
  const canvas=[190,190,190];if(!o.k)return mul(canvas,1-.55*Math.exp(-o.g*v/(.9*U)));
  /* the front of a strip is a thick drop: dark at the rim, shiny right behind it. Slow lumps in the rest */
  const x=o.f*v/U,lump=.75+.25*vn((h+(p.a===4?0:50*p.a)+now*v)/(5*U),p.a+.5);return mix(canvas,add(mul(o.c,lump*(1-.55*Math.exp(-x/.7))),mul([255,255,255],.45*gs(x-2.4,1.1))),o.k)};

/* 140 Ball pit. Big balls fly in from every side, across the picture and out again. They go past somewhere near the middle, and fall a little on the way. Every spot takes its turn: k = how many times it threw already */
DRAW.ballpit=(p,t,s)=>{const[x,y]=XY(p,0,.5),big=strength(s,.07,.135,.22),B=rgb(s.B)+'',C=(S.pal?.c||[s.A]).filter(c=>c+''!==B),cols=C.length?C:[s.A];let o=s.B;
  for(let i=0;i<8;i++){const e=t/3.2-(i+.6*hash(i*3.3+1))/8,k=Math.floor(e),q=i*7.7+k*3.1;if(k<0)continue;
    const R=big*(.8+.4*hash(q)),a=hash(q+1)*2*PI,f=frac(e)*2-1,X=x-(hash(q+2)-.5)*.3-1.15*f*Math.cos(a),Y=y-(hash(q+3)-.5)*.3-1.15*f*Math.sin(a)+.12*f*f,d=Math.hypot(X,Y)/R;if(d>1.3)continue;
    if(d>=1)o=mul(o,.1+.9*cl((d-1)/.3)); /* a dark rim, so that balls in front of each other stay apart */
    o=mix(o,mix(mul(cols[Math.floor(hash(q+4)*cols.length)],1-.6*Math.min(1,d**4)),[255,255,255],.65*gs(Math.hypot(X+R*.35,Y-R*.4)/R,.3)),cl((1-d)*R/.012+.5))}
  return o};
