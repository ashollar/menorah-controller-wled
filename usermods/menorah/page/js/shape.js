/* The menorah's shape: where every LED is. All sizes in inches. Also the routes the traveling lights take */
const frac=fr,rgb=c=>c,S={ft:10,geo:{},A:[255,255,255],B:[0,40,255],pal:null,size:128,night:5};
/* ---- geometry in inches ---- */
/* the sizes, the same numbers as PRESETS in firmware/shape.h. H = height, W = outer flame to outer flame, tip = where the arms end, stem = where the stem's lights end, foot = where they start,
   top = how much of the stem comes off as a part of its own (0 = one piece), density = LEDs in a meter, per = LEDs that light as one. SHAPE = their order when sent and saved */
const SHAPE=['H','W','angle','tip','stem','foot','top','density','per'],SPEC={10:{H:120,W:92,angle:39.5,tip:105,stem:110.7,foot:5,top:12,density:60,per:1},6:{H:72,W:55,angle:39.5,tip:61,stem:65.2,foot:5,top:0,density:60,per:1}};
/* arms 0..8 left to right seen from the front, 4 = center stem. Night 1 is the far right. */
const ORDER=[8,7,6,5,3,2,1,0];
let G,ARMS,LED;
function build(){
  const g=S.geo[S.ft]; G=g; const half=g.W/2, foot=g.foot;
  ARMS=[];
  for(let a=0;a<9;a++){
    if(a===4){const top=g.stem;ARMS.push({a,x0:0,y0:foot,x1:0,y1:top,len:top-foot,start:0});continue}
    const x=half*(a-4)/4, rise=Math.abs(x)/Math.tan(g.angle*PI/180), j=Math.max(foot+4,g.tip-rise);
    ARMS.push({a,x0:0,y0:j,x1:x,y1:g.tip,len:Math.hypot(x,g.tip-j),start:j-foot});
  }
  const mx=Math.max(...ARMS.map(r=>r.start+r.len)); LED=[]; const pitch=39.37/g.density*g.per; let i=0;
  for(const r of ARMS){const n=Math.max(2,Math.round(r.len/pitch));r.n=n;r.first=i;
    for(let k=0;k<n;k++,i++){const u=(k+.5)/n;
      LED.push({i,a:r.a,u,q:(r.start+u*r.len)/mx,x:(r.x0+(r.x1-r.x0)*u)/half,y:(r.y0+(r.y1-r.y0)*u)/g.H,u0:k/n,u1:(k+1)/n,r:hash(i+1),r2:hash(i+977),c:[0,0,0]})}}
  /* travel routes in inches. ROUTE: base, up to a joint, out an arm and back, across, up to the next, top, then home. TWIN: both sides at once */
  const st=ARMS[4],j=a=>ARMS[a].y0-st.y0;let d=0,e=0,py=0;ROUTE.in={};TWIN.in={};ROUTE.legs=[];TWIN.legs=[];
  for(const[a,b]of[[0,8],[1,7],[2,6],[3,5]]){const up=j(a)-py;ROUTE.legs.push([py,j(a),d]);TWIN.legs.push([py,j(a),e]);d+=up;e+=up;py=j(a);TWIN.in[a]=TWIN.in[b]=e;e+=2*ARMS[a].len;for(const q of[a,b]){ROUTE.in[q]=d;d+=2*ARMS[q].len}}
  ROUTE.legs.push([py,st.len,d]);TWIN.legs.push([py,st.len,e]);d+=st.len-py;e+=st.len-py;
  for(const[R,top]of[[ROUTE,d],[TWIN,e]]){R.top=top;R.L=top+st.len}
  for(const p of LED){const h=p.u*ARMS[p.a].len,at=R=>{if(p.a!==4)return[R.in[p.a]+h,R.in[p.a]+2*ARMS[p.a].len-h];const g=R.legs.find(g=>h<=g[1]+.01)||R.legs[4];return[g[2]+h-g[0],R.top+st.len-h]};p.rt=at(ROUTE);p.tw=at(TWIN)}
}
const ROUTE={},TWIN={};
const trail=(pos,L,head,len)=>{let v=0;for(const q of pos){const d=((head-q)%L+L)%L;v=Math.max(v,d<L-2?Math.exp(-d/len)*(d<len*5?1:0):1-(L-d)/2)}return v};
S.geo={...SPEC};build();
