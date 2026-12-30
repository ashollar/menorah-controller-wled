// Compares the firmware's effects with the page's own drawing code, LED by LED:  /tmp/match | node match.js [numbers]
// A few LEDs may differ where a clean edge falls exactly on an LED. "not the same" = more than 1 in 100 LEDs are off
const fs=require('fs'),path=require('path'),page=path.join(__dirname,'../../usermods/menorah/page');
const read=f=>fs.readFileSync(path.join(page,f),'utf8'),list=JSON.parse(read('effects.json'));
const SWAP=[['g=(a,b)=>hash(a*1.37+b*57.31+.5)','g=RND'],['hash(p.i*1.3+n*5.1)','RND(p.i,n)'],['hash(p.i+55)','RND(p.i,55)'],['.2*hash(i))+hash(i+.5)*9','.2*RND(i,0))+RND(i,1)*9'],['hash(i*3.1+n*7.7)','RND(i,n*2+2)'],['hash(i*1.7+n*3.3)','RND(i,n*2+3)'],
  ['e=hash(n*17+p.a*5.3+j*2.7+(dir<0?9:0)),e2=hash(n*7+p.a*11.1+j*3.9)','id=n*90+(dir<0?9:p.a)*9+j,e=RND(id,3),e2=RND(id,4)']];
const swap=t=>{for(const[a,b]of SWAP){if(!t.includes(a))throw Error('the page changed: '+a);t=t.replace(a,b)}return t};
const line=(f,a)=>read(f).split('\n').find(l=>l.startsWith(a))+'\n';
const E=new Function('RND','document',read('js/helpers.js')+read('js/shape.js')+swap(['_shared','patterns','moving','own_colors'].map(f=>read(`js/effects/${f}.js`)).join('\n'))+'\n'+line('js/bulbs.js','const nn=')+line('js/engine.js','const LOOP=')+line('js/engine.js','const round=')+'\nreturn{round,S,SPEC,SHAPE,DRAW,build,even,ROUTE,TWIN,arms:()=>ARMS}')((x,y)=>rnd(x,y),{});
const ofNo=n=>list.find(e=>e.no===n),Q=new Function('by',read('js/speed.js')+'\nreturn{rate,inten}')(Object.fromEntries(list.map(e=>[e.id,e]))),sets=[];let curve=0;
const C=read('js/colors.js'),pair=new Function('E','S','const '+C.match(/STEADY=\[.*?\]/)[0]+';'+C.match(/^const pair=.*$/m)[0]+'return pair(...arguments[2])');
// The board makes its random numbers another, faster way. Here the page's code gets the same ones, so that random effects can be compared too
const rnd=(x,y)=>{let h=(Math.imul(x,374761393)+Math.imul(y,668265263))>>>0;h=Math.imul(h^(h>>>13),1274126177)>>>0;return((h^(h>>>16))&0xFFFF)/65535};
// The demo: how long each effect stays on, and which themes it is shown in
const T=new Function('E','tr','S',read('js/helpers.js').replace(/document/g,'({})')+read('js/theme_list.js')+line('js/demo.js','const SUIT=')+'return{CS,SUIT}')({LOOK:new Function(read('js/helpers.js').replace(/document/g,'({})')+line('js/effects/_shared.js','const JEWEL=')+line('js/engine.js','const LOOK=')+'return LOOK')()},x=>x,{});
const hex6=c=>c.map(v=>v.toString(16).padStart(2,'0')).join(''),demos=[];
const only=process.argv.slice(2).map(Number),un=h=>[0,2,4].map(i=>parseInt(h.slice(i,i+2),16)),px=[[],[],[]],geo=[],res={};let ft=-1;
for(const l of fs.readFileSync(0,'utf8').split('\n')){const w=l.split(' ');
  if(w[0]==='P')px[w[1]].push({i:px[w[1]].length,r:rnd(px[w[1]].length,1),r2:rnd(px[w[1]].length,2),a:+w[2],x:+w[3],y:+w[4],q:+w[5],u:+w[6],bulb:+w[7]});
  if(w[0]==='G'){geo[w[1]]=w[2].split(',').map(Number);if(w[1]<2&&E.SHAPE.map(k=>E.SPEC[w[1]>0?6:10][k]).join()!==w[2])throw Error('the presets are not the same: '+w[2])}
  if(w[0]==='V'&&ofNo(+w[1])){const x=Q.rate(+w[2],ofNo(+w[1]).id);curve=Math.max(curve,Math.abs(x-w[3])/x)}
  if(w[0]==='I')curve=Math.max(curve,Math.abs(Q.inten(+w[1])-w[2]));
  if(w[0]==='N'){const e=ofNo(+w[1]),v=[e.speed,e.intensity].map((has,i)=>has?Math.round(e.start[i]*51/20):0);if(v[0]!==+w[2]||v[1]!==+w[3])sets.push(e.no)}
  if(w[0]==='U'){const e=ofNo(+w[1]),L=e.color==='fixed'?[]:(T.SUIT[e.demo]||[e.demo]).map(n=>{const c=T.CS.find(c=>c.id===n);return[c.s||0,...c.c.map(hex6)].join(':')});if(L.join(' ')!==w.slice(2).join(' '))demos.push(e.no)}
  if(w[0]==='D'){const e=ofNo(+w[2]),size=+w[1],n=+w[3];if(ft!==size){ft=size;E.S.geo[size]={...E.SPEC[size>0?6:10]};E.S.ft=size;E.build()}Object.assign(E.S,{size:.5*255,night:n,pal:{c:Array(n?Math.min(n,6):2).fill([0,0,0])}});E.S.size=Q.inten(128)*255;const r=E.round(e.id);if(Math.abs(r-w[4])>.05)demos.push(`${e.no} (${r} and ${w[4]})`)}
  if(w[0]!=='R')continue;const[size,no,t,z,night,s,n]=w.slice(1,8).map(Number),e=list.find(e=>e.no===no);if(!e||only.length&&!only.includes(no))continue;
  if(ft!==size){ft=size;E.S.geo[size]=Object.fromEntries(E.SHAPE.map((k,i)=>[k,geo[size][i]]));E.S.ft=size;E.build()}
  if(!px[size][0].rt)for(const p of px[size]){const h=p.u*E.arms()[p.a].len,st=E.arms()[4],at=R=>{if(p.a!==4)return[R.in[p.a]+h,R.in[p.a]+2*E.arms()[p.a].len-h];const g=R.legs.find(g=>h<=g[1]+.01)||R.legs[4];return[g[2]+h-g[0],R.top+st.len-h]};p.rt=at(E.ROUTE);p.tw=at(E.TWIN)}
  const c=w.slice(8,8+n).map(un),got=w.slice(8+n),r=res[no]??={name:e.en,n:0,off:0,worst:0,where:''};const[A,B]=pair(E,{live:c,sm:s},[t,e.id]);Object.assign(E.S,{A,B,pal:{c,s},size:z*255,night});
  let off=0,lit=0;px[size].forEach((p,i)=>{const v=un(got[i]);if(p.bulb){if(v.some(Boolean))throw Error(`${no} draws on a bulb`);return}
    const want=E.DRAW[e.id](p,t,{A,B,z,n:night}).map(v=>Math.max(0,Math.min(255,v))),d=Math.max(...want.map((x,k)=>Math.abs(x-v[k])));lit++;if(d>6)off++});
  r.n+=lit;r.off+=off;if(off/lit>r.worst){r.worst=off/lit;r.where=`${['10 ft','6 ft','made-up shape'][size]}, t ${t}, intensity ${z}, ${n} colors`}}
const same=curve<1e-3;console.log(same?'ok  ':'FAIL','speed and intensity curves of every effect');
console.log(sets.length?'FAIL':'ok  ','how every effect starts, and which have speed and intensity',...sets);
console.log(demos.length?'FAIL':'ok  ','the demo: themes and seconds of every effect',...demos);
let bad=(demos.length?1:0)+(same?0:1)+(sets.length?1:0);for(const[no,r]of Object.entries(res)){const ok=r.worst<=.01;bad+=!ok;console.log(ok?'ok  ':'FAIL',no,r.name,`${(100*r.off/r.n).toFixed(2)}% of LEDs off, worst picture ${(100*r.worst).toFixed(1)}%`+(ok?'':' at '+r.where))}
console.log(Object.keys(res).length,'effects compared,',bad,'not the same');process.exit(bad?1:0);
