/* The menorah sizes and their 10 sections. S = everything the owner set, by = effects by id */
const{FX,ORDER}=E,S={},by=Object.fromEntries(FX.map(f=>[f.id,f]));
for(const f of FX)Object.defineProperty(f,'name',{get:()=>f[lang]||f.en});
/* one preset per menorah. Each has its size, how many inches of the stem come off as a separate top (0 = one-piece stem), and through SEC the built-in pixel count of every section. Counts never include pixel 0, the bulb. Until real strips are counted they come from the drawing, at 60 LEDs a meter */
const MODELS={10:{get n(){return tr('10 ft')},top:12},6:{get n(){return tr('6 ft')},top:0}};
let ARMS,LED,H,MINI,SEC;
const useModel=()=>{if(!MODELS[S.ft])S.ft=10;if(E.S.ft!==S.ft||!LED){E.setFt(S.ft)}({ARMS,LED}=E);H=E.G.H;MINI=LED.filter((p,i)=>i%4===1);
  SEC=ARMS.map(r=>({get n(){return r.a===4?tr('Stem'):_`Night ${ORDER.indexOf(r.a)+1}`},bulb:r.a!==4||!MODELS[S.ft].top,L:[]}));SEC.push({get n(){return tr('Top')},bulb:true,L:[]});
  for(const p of LED){const k=p.a===4&&p.y*H>ARMS[4].y1-MODELS[S.ft].top?9:p.a;p.sec=k;p.k=SEC[k].L.length;SEC[k].L.push(p)}};
const secs=()=>[9,4,8,7,6,5,3,2,1,0].filter(i=>SEC[i].L.length);
