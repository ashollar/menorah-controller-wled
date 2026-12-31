/* The menorah sizes and their 10 sections. S = everything the owner set, by = effects by id */
const{FX,ORDER}=E,S={},by=Object.fromEntries(FX.map(f=>[f.id,f]));
for(const f of FX)Object.defineProperty(f,'name',{get:()=>f[lang]||f.en});
/* the demo, see js/demo.js. It isn't in FX, because it plays all of those. favs is the same for My effects only */
by.demo={id:'demo',no:136,get name(){return tr('Demo')},get about(){return'Plays every effect, one after another'},color:'',speed:false,intensity:false,start:[50,50],top:4};
by.favs={...by.demo,id:'favs',no:139};Object.defineProperties(by.favs,{name:{get:()=>tr('Favorites')},about:{get:()=>'Plays your favorites, one after another'}});
/* one preset per menorah: its measures are in js/shape.js. The built-in LED count of every section comes from them, never counting pixel 0, the bulb. S.shape = other measures, set on the Advanced page, null = the preset */
const MODELS={10:{get n(){return tr('10 ft')}},6:{get n(){return tr('6 ft')}}},{SPEC,SHAPE}=E;
const shapeList=g=>SHAPE.map(k=>g[k]),shapeNow=()=>S.shape||shapeList(SPEC[S.ft]),shapeOf=L=>Object.fromEntries(SHAPE.map((k,i)=>[k,L[i]]));
let ARMS,LED,H,MINI,SEC,shapeWas='';
const useModel=()=>{if(!MODELS[S.ft])S.ft=10;const now=S.ft+':'+shapeNow();if(shapeWas!==now){shapeWas=now;E.setFt(S.ft,shapeOf(shapeNow()))}({ARMS,LED}=E);H=E.G.H;MINI=LED.filter((p,i)=>i%4===1);
  SEC=ARMS.map(r=>({get n(){return r.a===4?tr('Stem'):_`Night ${ORDER.indexOf(r.a)+1}`},get bulb(){return(r.a!==4||!E.G.top)!==!!S.cal?.[r.a]?.[3]},L:[]}));SEC.push({get n(){return tr('Top')},get bulb(){return!S.cal?.[9]?.[3]},L:[]});
  for(const p of LED){const k=p.a===4&&E.G.top&&p.y*H>ARMS[4].y1-E.G.top?9:p.a;p.sec=k;p.k=SEC[k].L.length;SEC[k].L.push(p)}};
const secs=()=>[9,4,8,7,6,5,3,2,1,0].filter(i=>SEC[i].L.length);
