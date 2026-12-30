/* What several effects use. In every effect: p = one LED, t = seconds, s.A and s.B = the two colors, s.z = intensity 0 to 1, s.n = tonight's number.
   p.x -1 to 1 left to right, p.y 0 to 1 up the menorah, p.a arm 0-8 (4 = stem), p.u 0 to 1 along the arm, p.q 0 to 1 from the foot, p.r and p.r2 = fixed random numbers.
   An effect returns [red, green, blue], 0 to 255. Its number, names, style and settings are in effects.json */
const tail=(d,l)=>d>=0&&d<l?(1-d/l)**2:0;
/* smooth 2D noise. Fire samples it at (distance from base, x), so it stays continuous where arms join the stem */
const vn=(x,y)=>{const i=Math.floor(x),j=Math.floor(y),u=sm(x-i),v=sm(y-j),g=(a,b)=>hash(a*1.37+b*57.31+.5);return(g(i,j)*(1-u)+g(i+1,j)*u)*(1-v)+(g(i,j+1)*(1-u)+g(i+1,j+1)*u)*v};
/* flames: a wide fire and a fine one on top, rising from the foot */
const flame=(p,t)=>.65*vn(p.q*9-t*2.4,p.x*4)+.35*vn(p.q*22-t*4.6,p.x*9+7);
/* background for effects that would leave most of the menorah black: B itself. These effects draw only in A, so nothing of theirs gets lost in it */
const under=s=>s.B;
/* rays: real angle from a point (x in half-widths, y 0..1), corrected for the menorah's proportions. n rays, turned by r, k = sharpness */
const ang=(p,cx,cy)=>Math.atan2(p.y-cy,(p.x-cx)*.39), far=(p,cx,cy)=>Math.hypot(p.y-cy,(p.x-cx)*.39);
const ray=(p,cx,cy,n,r,k)=>Math.max(sm(1-far(p,cx,cy)/.05),(.5+.5*Math.cos(ang(p,cx,cy)*n-r*n))**k);
const beam=(p,cx,cy,a,w)=>{let d=ang(p,cx,cy)-a;d=Math.atan2(Math.sin(d),Math.cos(d));return Math.exp(-((d/w)**2))};
/* 2D helpers: X,Y in menorah heights, centered on the heart of the arms, so circles look round */
const XY=(p,r=0,cy=.62)=>{const a=p.x*.39,b=p.y-cy,c=Math.cos(r),d=Math.sin(r);return[a*c+b*d,b*c-a*d]};
const edge=(d,w=.012)=>cl(d/w+.5), tri=x=>Math.abs(frac(x)*2-1), gs=(d,w)=>Math.exp(-((d/w)**2));
const JEWEL=[[0,25,190],[0,150,85],[255,150,10],[190,0,30],[90,0,170]],OCEAN=[[0,20,140],[0,130,190],[190,235,255],[70,70,230],[20,0,120]],FICE=[[255,175,40],[255,70,0],[90,0,60],[0,20,170],[60,170,255],[200,225,255]],NORTH=[[0,190,90],[0,170,170],[10,50,190],[100,10,190],[0,60,120]];
const pal=(P,h)=>{h=frac(h)*P.length;const i=Math.floor(h);return mix(P[i],P[(i+1)%P.length],sm(h-i))};
const band=(P,h)=>{h=frac(h)*P.length;const i=Math.floor(h);return mix(P[i],P[(i+1)%P.length],sm((h-i-.78)/.22))};
/* the whole theme one color at a time, n = how many colors have gone by. Rainbow counts as 6 */
/* even = an even blend, so six colors a sixth apart are exactly the rainbow */
const even=(P,h)=>{h=frac(h)*P.length;const i=Math.floor(h);return mix(P[i],P[(i+1)%P.length],h-i)};
const fadehue=n=>S.pal?.c?even(S.pal.c,n/S.pal.c.length):hsv(n/6),stephue=n=>S.pal?.c?S.pal.c[Math.floor(n)%S.pal.c.length]:hsv(Math.floor(n)%6/6);
const hue=h=>S.pal?.c?(S.pal.s?even:band)(S.pal.c,h):hsv(h);
/* things falling straight down through the air, lighting each arm only where they cross it. n pieces, v speed, w sway, r size */
const falling=(p,t,n,v,w,r,seed)=>{const x=p.x*.39,y=p.y;let o=0;for(let i=0;i<n;i++){const z=hash(i*3+seed),e=t*v*(.6+.8*z)+hash(i*7+seed),k=Math.floor(e),X=(hash(i*11+k*5+seed)-.5)*.84+w*Math.sin(t*(.7+z)+i*2),dx=Math.abs(x-X),R=r*(.6+.8*z);if(dx>R*2.5)continue;const dy=y-(1.08-frac(e)*1.16);if(dy<-R*2.5||dy>R*5)continue;o=Math.max(o,gs(dx,R)*(dy<0?gs(dy,R):gs(dy,R*2))*(.55+.45*z))}return o};
/* what intensity does to an effect: the least at 10%, normal at 50%, the most at 100% */
const strength=(s,least,normal,most)=>s.z<.5?least+(normal-least)*2*s.z:normal+(most-normal)*(2*s.z-1);
const DRAW={};
