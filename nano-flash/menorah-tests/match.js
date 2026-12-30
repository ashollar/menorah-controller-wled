// Compares the firmware's effects with the page's own drawing code, LED by LED:  /tmp/match | node match.js [numbers]
// A few LEDs may differ where a clean edge falls exactly on an LED. "not the same" = more than 1 in 100 LEDs are off
const fs=require('fs'),path=require('path'),page=path.join(__dirname,'../../usermods/menorah/page');
const read=f=>fs.readFileSync(path.join(page,f),'utf8'),list=JSON.parse(read('effects.json'));
const E=new Function('document',read('js/helpers.js')+read('js/shape.js')+['_shared','patterns','whole','chanukah','moving','fire','water','sky'].map(f=>read(`js/effects/${f}.js`)).join('\n')+'\nreturn{S,DRAW,build,even}')({});
const Q=new Function(read('js/speed.js')+'\nreturn{FLASHY,rate,inten}')(),flashy=[];let curve=0;
const C=read('js/colors.js'),pair=new Function('E','S','const '+C.match(/STEADY=\[.*?\]/)[0]+';'+C.match(/^const pair=.*$/m)[0]+'return pair(...arguments[2])');
const RANDOM=[71]; // their flicker is random, made differently on the board on purpose. Compare these by eye
const only=process.argv.slice(2).map(Number),un=h=>[0,2,4].map(i=>parseInt(h.slice(i,i+2),16)),px=[[],[]],res={};let ft=-1;
for(const l of fs.readFileSync(0,'utf8').split('\n')){const w=l.split(' ');
  if(w[0]==='P')px[w[1]].push({a:+w[2],x:+w[3],y:+w[4],q:+w[5],u:+w[6],bulb:+w[7]});
  if(w[0]==='V')[Q.rate(+w[1],'rise'),Q.rate(+w[1],'bonfire'),Q.inten(+w[1])].forEach((x,k)=>curve=Math.max(curve,Math.abs(x-w[2+k])));
  if(w[0]==='F')flashy.push(+w[1]);
  if(w[0]!=='R')continue;const[size,no,t,z,night,s,n]=w.slice(1,8).map(Number),e=list.find(e=>e.no===no);if(!e||only.length&&!only.includes(no))continue;
  if(ft!==size){ft=size;E.S.ft=size?6:10;E.build()}
  const c=w.slice(8,8+n).map(un),got=w.slice(8+n),r=res[no]??={name:e.en,n:0,off:0,worst:0,where:''};const[A,B]=pair(E,{live:c,sm:s},[t,e.id]);Object.assign(E.S,{A,B,pal:{c,s},size:z*255,night});
  let off=0,lit=0;px[size].forEach((p,i)=>{const v=un(got[i]);if(p.bulb){if(v.some(Boolean))throw Error(`${no} draws on a bulb`);return}
    const want=E.DRAW[e.id](p,t,{A,B,z,n:night}).map(v=>Math.max(0,Math.min(255,v))),d=Math.max(...want.map((x,k)=>Math.abs(x-v[k])));lit++;if(d>6)off++});
  r.n+=lit;r.off+=off;if(off/lit>r.worst){r.worst=off/lit;r.where=`${size?6:10} ft, t ${t}, intensity ${z}, ${n} colors`}}
const same=curve<1e-3&&flashy.join()===list.filter(e=>Q.FLASHY.includes(e.id)).map(e=>e.no).sort((a,b)=>a-b).join();console.log(same?'ok  ':'FAIL','speed and intensity curves, and which effects flash:',flashy.join());
let bad=same?0:1;for(const[no,r]of Object.entries(res)){const rnd=RANDOM.includes(+no),ok=r.worst<=.01;bad+=!ok&&!rnd;console.log(ok?'ok  ':rnd?'eye ':'FAIL',no,r.name,`${(100*r.off/r.n).toFixed(2)}% of LEDs off, worst picture ${(100*r.worst).toFixed(1)}%`+(ok||rnd?'':' at '+r.where))}
console.log(Object.keys(res).length,'effects compared,',bad,'not the same');process.exit(bad?1:0);
