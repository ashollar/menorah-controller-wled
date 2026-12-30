/* Talking to the menorah. Only used when the page runs on it: DEV is 0 in the preview */
/* on the controller: ask how the menorah is set a few times a second, so remote presses show here, and send only what changed here */
const LOST="Lost the menorah. Check that you're on its Wi-Fi";let link=null,dev=null,raw='',busy=false,quiet=0,miss=0,met=false;
/* the menorah's numbers for when the night moves on, and for saving power */
const MODES=['off','sun','24'],SAVES=['off','eco','dim'];
const want=()=>{const[sx,ix]=tune(S.fx),d=dev||{};return{on:S.on?1:0,bri:S.bri,night:S.night,fx:by[S.fx].no,sx,ix,sm:S.sm?1:0,dm:demo?dev?.dm||1:0,md:MODES.indexOf(S.mode),dl:S.delay,ec:SAVES.indexOf(S.eco),lr:S.lockR?1:0,lb:S.lockB?1:0,c:S.live.map(c=>hex(c).slice(1)).join(),mine:S.mine.map(i=>by[i].no).join(),ft:S.ft,cal:calText(S.cal,S.cnt),pins:pinWas().map(v=>v??-1).join(),co:S.co,st:S.st,sh:shapeNow().join(),wh:S.white,sp:S.skip,mx:S.limit,pair:S.pair.join()}};
/* calibration as text, only sections with something set: section:shift:LEDs more or fewer:flipped:counted, and :1 for the other bulb */
const calText=(v,c)=>SEC.map((q,i)=>{const[o=0,d=0,f=0,b=0]=v?.[i]||[];return[i,+o,+d,+f,c?.[i]?1:0,...(b?[1]:[])]}).filter(a=>a.slice(1).some(Boolean)).map(a=>a.join(':')).join();
let board='',badL=0,badW=0,sizeSw=0;const takeSetup=s=>{S.board=board;S.co=s.co;S.st=s.st;S.white=s.wh;S.skip=s.sp;S.limit=s.mx;if(S.ft!==s.ft){S.ft=s.ft;T=0;warm=false}{const L=s.sh.split(',').map(Number);S.shape=L.join()===shapeList(SPEC[S.ft]).join()?null:L}useModel();delete S.cal;delete S.cnt;if(s.cal){S.cal=fresh();S.cnt={};for(const v of s.cal.split(',')){const[i,o,d,f,c,b=0]=v.split(':').map(Number);S.cal[i]=[o,d,f,b];if(c)S.cnt[i]=1}}
  const was=pinWas().join(),now=s.pins.split(',').map(v=>+v<0?null:+v);S.pins={[board]:now};if(now.join()!==was||!pd.length||!met)pinNew();met=true};
const ask=async(o,to='/menorah')=>{const a=new AbortController(),t=setTimeout(()=>a.abort(),2500);try{const q=await fetch(to,{cache:'no-store',signal:a.signal,...o});if(!q.ok)throw 0;return await q.text()}finally{clearTimeout(t)}};
const send=async()=>{if(!DEV||!dev||busy)return;const w=want(),d={};for(const k in w)if(w[k]!==dev[k])d[k]=w[k];if('fx'in d){delete d.sx;delete d.ix;if(S.tune[S.fx]){d.sx=w.sx;d.ix=w.ix}}if(!Object.keys(d).length)return;
  dev=w;busy=true;try{await ask({method:'POST',body:new URLSearchParams(d)})}catch(e){dev=null}raw='';quiet=performance.now()+250;busy=false;send()};
const take=s=>{const no=n=>FX.find(f=>f.no===n&&!cut.has(f.id)),f=no(s.fx);demo=s.dm?{i:s.dm-1,list:FX.filter(f=>!cut.has(f.id))}:null;
  if(f){if(S.fx!==f.id){S.fx=f.id;T=0;warm=false}S.tune={[f.id]:[s.sx,s.ix]}}S.on=s.on;S.bri=s.bri;S.night=s.night;S.mode=MODES[s.md];S.delay=s.dl;S.eco=SAVES[s.ec];S.lockR=s.lr;S.lockB=s.lb;
  S.live=s.c.split(',').map(h=>un('#'+h));S.sm=s.sm;const L=s.mine.split(',').map(n=>+n===136?'demo':no(+n)?.id).filter(Boolean);if(L.length)S.mine=L;if(!met)logW=null;takeSetup(s);
  const m=t=>t&&t.c.map(hex).join()===S.live.map(hex).join()&&(t.s||0)===S.sm,A=schemesAll();S.sel=(A.find(t=>t.id===S.sel&&m(t))||A.find(m))?.id||'';
  const P=s.pair?s.pair.split(','):[],was=S.pair,came=wait>0&&P.find(a=>!was.includes(a));S.pair=P;
  dev=s;dev=want();if(came)pairSet(P,_`Paired with remote ${came}`,was);else ui()};
/* the menorah numbers every press it hears, from any remote. Fetch the ones this page hasn't seen, with how long ago each was */
let seen=0,newest=0;const heard=async()=>{const q=JSON.parse(await ask({},'/log?after='+seen));seen=q.n;for(const[ago,code,from,raw]of q.p){const i=CODE.indexOf(code),k=REM[i],who=' · '+_`remote ${from.toUpperCase()}`;
  log('remote',k?`${tr(k[3]||k[0])}, ${tr(k[1])} · ${_`code ${code}`}${who}`:code<0?`${tr('Unknown message')} · ${raw}${who}`:`${tr('Unknown button')} · ${_`code ${code}`}${who}`,newest=Math.max(newest,Date.now()-ago));if(test&&ago<3000){if(code===18||code===19)testAt(test.i+(code===19?1:-1));else if(code===2){test=null;ui()}}}};
const poll=async()=>{if(!document.hidden&&!busy&&!document.querySelector('dialog[open]')&&performance.now()>quiet){try{const j=JSON.parse(await ask()),lg=j.lg;delete j.lg;board=j.board;if(j.bad!==badL||j.sw!==sizeSw){badL=j.bad;sizeSw=j.sw;setTimeout(ui)}ver=j.ver;for(const k of['ver','board','bad','one','sw'])delete j[k];const t=JSON.stringify(j);miss=0;if(link!==true){link=true;raw='';ask({method:'POST',body:new URLSearchParams({tm:Math.floor(Date.now()/1000)})}).catch(()=>{})} /* the phone sets the menorah's clock */
  if(!busy&&performance.now()>quiet&&t!==raw){const same=dev&&raw===''&&Object.entries(JSON.parse(t)).every(([k,v])=>dev[k]===v);raw=t;if(!same)take(j)}if(lg!==seen)await heard()}catch(e){if(++miss>2&&link!==false){link=false;dev=null;ui()}}
  for(const e of document.querySelectorAll('[data-lk]'))e.textContent=tr(link?'Connected to the menorah. Changes from the remote show here too.':"Not connected. Join the menorah's Wi-Fi, then come back to this page.")}setTimeout(poll,400)};
/* on the controller: tell the menorah what to light, and repeat it every 2 seconds. If this page goes away, the menorah stops by itself after 10 */
let one=null,lost=false,told='',telling=false;
const push=async(again)=>{if(!DEV||telling)return;const w=cnt?`s=${cnt.s}&n=${cnt.n}`:cal?`s=${cal.s}&v=${calText(cal.v,0)}`:test?`t=${test.i}`:'';if(w===told&&!again)return;telling=true;const had=!!one;let ok=true;try{const q=JSON.parse(await ask({method:'POST',body:new URLSearchParams(w)},'/tool'));one=q.one?q:null}catch(e){ok=false}telling=false;told=ok?w:null;const was=lost;lost=!ok;if(cnt&&(was!==lost||had!==!!one||again))cntUi();else if(was!==lost)ui();else if(ok)push()};
if(DEV)setInterval(()=>{if(cnt||cal||test||told!=='')push(true)},2000);
