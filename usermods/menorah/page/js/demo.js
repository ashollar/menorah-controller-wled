/* Demo: one round of every effect */
/* demo mode: one round of every effect, each in a color theme that suits it, over and over until stopped. What was on before comes back afterwards and is never overwritten */
let demo=null,test=null;
const SUIT={classy:['Blue and white','Gold and white','Northern lights','Ocean to sky'],fun:['Campus','CTeen','CKids','Red, white, blue','Friendship Circle','Fire and ice'],themed:['Full color','Jewel tones','CTeen','Ocean to sky','Campus','Fire and ice','Red, white, blue','Chabad','CYP / YJP','Northern lights']},FIT={star:'Blue and white',dreidel:'Blue and white',count:'Blue and white',tonight:'Blue and white',snow:'Blue and white',candle:'Gold and white',ceremony:'Gold and white',cfire:'Fire and ice'};
const theme=c=>{S.live=c.c&&c.c.map(v=>[...v]);S.sm=c.s||0;S.sel=c.id};
const demoAt=i=>{const n=demo.list.length;if(i>=n){demo.list=shuffle(demo.list[n-1]);i=0}demo.i=Math.max(0,i);demo.t=0;const f=by[demo.list[demo.i]];S.fx=f.id;S.tune={};S.on=1;T=0;warm=false;
  if(f.color!=='fixed'){const own=S.own.map(c=>c.id),L=FIT[f.id]?[FIT[f.id]]:[...SUIT[f.demo],...own],k=demo.k[f.demo]=(demo.k[f.demo]??-1)+1;theme(schemesAll().find(c=>c.id===L[k%L.length])||CS[0])}ui()};
const demoStop=(colors=true)=>{if(!demo)return;const w=demo.was;demo=null;S.fx=w.fx;S.tune=w.tune;if(colors){S.live=w.live;S.sel=w.sel;S.sm=w.sm}T=0;warm=false};
/* every effect once, in a new random order each time through, never the same effect twice in a row */
const shuffle=last=>{const L=FX.map(f=>f.id).filter(i=>!cut.has(i));for(let i=L.length-1;i>0;i--){const j=Math.floor(Math.random()*(i+1));[L[i],L[j]]=[L[j],L[i]]}if(L[0]===last)L.push(L.shift());return L};
const demoToggle=()=>{test=null;if(demo){demoStop();return ui()}demo={list:shuffle(S.fx),k:{},was:{fx:S.fx,tune:S.tune,live:S.live,sel:S.sel,sm:S.sm}};demoAt(0)};
