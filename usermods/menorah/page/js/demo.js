/* Demo: one round of every effect */
/* demo mode: one round of every effect, each in a color theme that suits it, over and over until stopped. What was on before comes back afterwards and is never overwritten.
   On the menorah it runs by itself, see firmware/demo.h, and the page only shows which one is on. What is here plays it in the preview, the same way. DEMO sits with the effects, as number 136, so it can go in My effects too */
let demo=null,test=null;
/* "demo" in effects.json is one of these lists, or the name of a theme */
const SUIT={classy:['Two colors','Northern lights','Ocean to sky'],fun:['Campus','CTeen','CKids','Red, white, blue','Friendship Circle','Fire and ice'],themed:['Full color','Jewel tones','CTeen','Ocean to sky','Campus','Fire and ice','Red, white, blue','Chabad','CYP / YJP','Northern lights']};
/* Two colors in the demo is always the first two, yellow on purple, whatever the owner's two are */
const theme=c=>{S.live=(c===TWO?TWO_START:c.c).map(v=>[...v]);S.sm=c.s||0;S.sel=c===TWO?'':c.id};
const demoAt=i=>{const n=demo.list.length;if(i>=n){demo.list=shuffle(demo.list[n-1]);i=0}demo.i=i;demo.t=0;const f=by[demo.list[i]];S.fx=f.id;S.tune={};T=0;warm=false;
  if(f.color!=='fixed'){const L=SUIT[f.demo]||[f.demo],k=demo.k[f.demo]=(demo.k[f.demo]??-1)+1;theme(CS.find(c=>c.id===L[k%L.length]))}ui()};
/* back = what comes back: 'all', 'colors' when another effect is coming, '' to stay on what shows now. On the menorah, dev is what it was told last: forgetting a part of it makes send() say it again, also if it looks the same */
const demoStop=(back='all')=>{if(!demo)return;const w=demo.was;demo=null;T=0;warm=false;if(DEV){if(dev&&back==='colors')dev.fx=0;if(dev&&!back)dev.c='';return}
  if(back==='all'){S.fx=w.fx;S.tune=w.tune}if(back){S.live=w.live;S.sel=w.sel;S.sm=w.sm}};
/* every effect once, in a new random order each time through, never the same effect twice in a row */
const shuffle=last=>{const L=FX.map(f=>f.id).filter(i=>!cut.has(i));for(let i=L.length-1;i>0;i--){const j=Math.floor(Math.random()*(i+1));[L[i],L[j]]=[L[j],L[i]]}if(L[0]===last)L.push(L.shift());return L};
const demoStart=()=>{if(demo)return;S.on=1;if(DEV){demo={i:0,list:shuffle()};return ui()}demo={list:shuffle(S.fx),k:{},was:{fx:S.fx,tune:S.tune,live:S.live,sel:S.sel,sm:S.sm}};demoAt(0)};
