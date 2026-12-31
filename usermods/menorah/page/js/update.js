/* Settings: update firmware. From the internet, or from a file. Either way it goes to WLED's own /update, which refuses anything that isn't made for this menorah, and then it starts again */
/* test builds don't have a number: test = made on the laptop, beta-1a2b3c4d = by the build bot, from that commit */
const isTest=v=>!/^\d+\.\d+\.\d+$/.test(v);
/* the first start of a new version, see firmware/self_check.h. Only with a power meter */
const CHECKS='After that the menorah checks every LED, one by one. It is nearly dark for some minutes. Leave it plugged in.';
let ver='',upping=false,upAuto=false,upCut=false;
/* the update screen covers everything until it's done. m = the message, done = it worked */
const upSay=(m,done)=>{$('um').textContent=m;$('udt').textContent=tr(done?'Your menorah is updated':upping?'Updating your menorah':'Not updated');$('uw').hidden=!upping;$('upn').hidden=$('ug').hidden=$('upl').hidden=!upping&&!done;$('udx').hidden=upping||!!done;$('udr').hidden=upping||!!done||!upAuto;$('udd').hidden=!done;$('uc').hidden=!(upping||done)||sense.mv<0;if(!$('ud').open)$('ud').showModal()};
/* one bar for all of it. Step 0 = download, 1 = send it to the menorah, 2 = the menorah starts again, 3 = done. part = how far this step is, 0-1. It never goes back */
let upAt=0;const upStep=(n,part=0)=>{const E=upAuto?[0,15,80,100]:[0,0,75,100];upAt=Math.max(upAt,n>2?100:Math.min(99,E[n]+(E[n+1]-E[n])*cl(part)));$('ug').value=upAt;$('upn').textContent=n>2?'✓':Math.floor(upAt)+'%';
  $('upl').innerHTML=[upAuto&&tr('Getting the update'),tr('Sending it to the menorah'),tr('The menorah starts again')].map((t,i)=>t?`<li class="${i<n?'ok':i===n?'on':''}"><b>${i<n?'✓':i+(upAuto?1:0)}</b><span>${t}</span></li>`:'').join('')};
$('udx').onclick=()=>$('ud').close();$('udr').onclick=()=>upAgain();$('udd').onclick=()=>location.reload();$('ud').oncancel=e=>{if(upping)e.preventDefault()};$('ud').onclose=()=>{if(upping)$('ud').showModal()};
/* the menorah says how much it has written. The phone's own count is of no use: it is at 100% right away */
const upWatch=async()=>{while(upSending){try{const p=JSON.parse(await ask({},'/updating')).p;if(upSending&&p>=0)upStep(1,p/100)}catch(e){}await new Promise(r=>setTimeout(r,500))}};let upSending=false;
/* remembered on this phone while an update runs, so the page can say afterward how it went: the version before it */
const upMark=v=>{try{v?localStorage.setItem('bol-up',v):localStorage.removeItem('bol-up')}catch(e){}};
let upSeen=false;const upLast=()=>{if(upSeen||!ver||upping)return;upSeen=true;let was='';try{was=localStorage.getItem('bol-up')||''}catch(e){}if(!was)return;upMark('');if(was!==ver)toast(_`Updated. The menorah now has version ${ver}`,null);else if(!isTest(ver))upCut=true};
const verUi=()=>{$('uv').hidden=!ver;$('uv').textContent=isTest(ver)?tr('Installed: a test version.')+(ver==='test'?'':` ${ver}`):_`Installed: version ${ver}.`};
const upBusy=on=>{upping=busy=on;$('ub').disabled=on;autoUi();(on?addEventListener:removeEventListener)('beforeunload',upStay)},upStay=e=>e.preventDefault();
/* wait until it answers again. It takes about 15 seconds, so the bar goes by the clock until then. The new firmware can bring a new page, so Done loads it fresh */
const upBack=async old=>{const t0=Date.now(),tick=setInterval(()=>upStep(2,1-Math.exp(-(Date.now()-t0)/12000)),300);let v='';upStep(2);upSay(tr('The lights go off for a moment. That is normal.'));await new Promise(r=>setTimeout(r,5000));
  while(!v&&Date.now()-t0<15e4){try{v=JSON.parse(await ask()).ver}catch(e){await new Promise(r=>setTimeout(r,1000))}}
  clearInterval(tick);upMark('');upBusy(false);if(!v)return upSay(tr("The menorah didn't come back yet. Join its Wi-Fi again and open this page. If the lights stay off, unplug it and plug it back in."));log('system',_`Updated from ${old} to ${v}`);upStep(3);upSay(isTest(v)?tr('It works again, with a test version.'):_`It now has version ${v}.`,true)};
$('ub').onclick=()=>$('uf').click();
const install=async f=>{
  const first=new Uint8Array(await f.slice(0,1).arrayBuffer())[0];
  if(!/\.bin$/i.test(f.name)||first!==0xE9||f.size<3e5)return upSay(_`${f.name} isn't an update file. Nothing was changed.`);
  if(!DEV)return upSay(tr('Preview only: updates install from the menorah itself.'));
  test=null;demoStop();ui();upBusy(true);upCut=false;upMark(ver);if(!upAuto)upAt=0;upStep(1);upSay(tr("Don't unplug the menorah."));
  const q=new XMLHttpRequest,d=new FormData,old=ver;d.append('update',f,'menorah-update.bin');q.open('POST','/update');
  const fail=()=>{upSending=false;upBusy(false);upMark('');upSay(/release|compatib|metadata|hardware/i.test(q.responseText)?tr("This file isn't for this menorah. Nothing was changed."):tr("The update didn't install. The menorah keeps its old version. Stay close to it and try again."))};
  q.onload=()=>{upSending=false;q.status===200?upBack(old):fail()};q.onerror=fail;upSending=true;q.send(d);upWatch()};
$('uf').onchange=()=>{const f=$('uf').files[0];$('uf').value='';if(f&&!upping){upAuto=false;install(f)}};
/* From the internet: this phone or computer gets the file and hands it to the menorah, so it has to be on a Wi-Fi with internet, together with the menorah.
   The build bot puts the newest release here, because GitHub's own release files can't be read by a web page. Menorahs that are sold look at this address: never move it */
const SOURCE='https://ashollar.github.io/menorah-controller-wled/update/';
let rel,upLook=false,lookAt=0; /* rel: what is there now. null = no internet, {} = nothing there yet */
const newer=(a,b)=>{const x=a.split('.').map(Number),y=b.split('.').map(Number);for(let i=0;i<3;i++)if(x[i]!==y[i])return x[i]>y[i];return false};
/* the notice on the homepage. Later = not again for a week, on this phone, unless there is an even newer one. Never for our own test builds */
const WEEK=6048e5,isLater=v=>{try{const[a,t]=(localStorage.getItem('bol-later')||'').split('|');return a===v&&Date.now()-t<WEEK}catch(e){return false}};
/* what changed since the version on this menorah, newest first. From whats_new.json, the build bot sends it along. Always in English at least */
const changes=()=>{const L=[];for(const v of Object.keys(rel?.news||{}).filter(v=>/^\d+\.\d+\.\d+$/.test(v)&&newer(v,ver)&&!newer(v,rel.version)).sort((a,b)=>newer(a,b)?-1:1)){const n=rel.news[v],a=n?.[lang]||n?.en;if(Array.isArray(a))L.push(...a)}return L.slice(0,6)};
const newsUi=v=>{const on=!!v&&!upping&&(upCut||!isLater(v));popSet('update',on?{rank:upCut?80:30,key:v+(upCut?'!':''),title:upCut?tr("The update didn't finish."):_`Version ${v} is ready for your menorah.`,
  text:upCut?_`The page was closed or the connection broke. The menorah still has version ${ver}. Press Update now, and stay on the page until it's done.`:tr("It takes about a minute. Stay on this page until it's done. The lights go off for a moment, and your settings stay.")+(sense.mv<0?'':' '+tr(CHECKS)),list:[tr("What's new"),changes()],
  buttons:[[tr('Update now'),()=>$('ua').onclick(),1],[tr('Later'),newsLater]],shut:newsLater}:null)};
const newsLater=()=>{try{localStorage.setItem('bol-later',rel.version+'|'+Date.now())}catch(e){}upCut=false};
const autoUi=()=>{if(!DEV)return;const v=rel?.version,test=isTest(ver),go=!!v&&(test||newer(v,ver)),far=rel===null&&home.s===2;$('ua').disabled=!go||upping;newsUi(go&&!test?v:'');
  $('ua').textContent=upLook&&!rel?tr('Looking for an update'):!rel?tr('Connect to Wi-Fi to update automatically'):go?(test?_`Install version ${v}`:_`Update to version ${v}`):v?tr('You have the newest version'):tr('No updates yet');
  $('uh').hidden=!far;$('uh').textContent=far?_`The menorah is on ${home.n}. To update automatically, put this phone on ${home.n} too and open ${home.a}`:''};
const autoLook=async()=>{if(!DEV||upLook||upping)return;upLook=true;lookAt=Date.now();autoUi();const a=new AbortController(),t=setTimeout(()=>a.abort(),6000);
  try{const q=await fetch(SOURCE+'menorah-update.json',{cache:'no-cache',signal:a.signal});if(q.status===404)rel={};else{if(!q.ok)throw 0;const j=await q.json();rel=/^\d+\.\d+\.\d+$/.test(j.version)&&j.bytes>0?j:{}}}catch(e){rel=null}clearTimeout(t);upLook=false;autoUi()};
/* when the page opens, and every 15 minutes while someone looks at it, so also when they come back to it later. From poll() in connection.js */
const autoSoon=()=>{upLast();if(ver&&Date.now()-lookAt>9e5)autoLook()};
/* file = what to get from SOURCE. upAgain = the same once more, for Try again */
let upAgain=()=>{};const getUpdate=async(file,bytes)=>{if(upping)return;upAgain=()=>getUpdate(file,bytes);upAuto=true;upCut=false;upBusy(true);upMark(ver);upAt=0;upStep(0);upSay(tr("Don't unplug the menorah."));let b=null;
  const a=new AbortController();let t;const alive=()=>{clearTimeout(t);t=setTimeout(()=>a.abort(),20000)};alive();
  try{const q=await fetch(SOURCE+file,{signal:a.signal});if(!q.ok)throw 0;const r=q.body.getReader(),L=[];let n=0;for(;;){const{done,value}=await r.read();if(done)break;alive();L.push(value);n+=value.length;upStep(0,Math.min(1,n/bytes))}if(n===bytes)b=new File(L,'menorah-update.bin')}catch(e){}
  clearTimeout(t);upBusy(false);if(!b){upMark('');upSay(tr("The download didn't work. Nothing was changed. Try again."));return autoUi()}await install(b);autoUi()};
$('ua').onclick=()=>{if(DEV&&rel?.version)getUpdate('menorah-update.bin?v='+rel.version,rel.bytes)};
/* Advanced: any version, also older ones and the newest test build of the branch next. The homepage bot makes the list. News of a version = what was new in that one */
let all=[],allLook=false;
const pickUi=()=>{const i=+$('vs').value||0,v=all[i],mine=v?.version===ver;$('vb').disabled=!v||upping;$('vd').hidden=!v;$('vm').textContent=allLook&&!all.length?tr('Looking for versions'):!all.length?tr('This phone needs internet for the list. Put it and the menorah on the same Wi-Fi.'):'';$('vm').hidden=!$('vm').textContent;$('vs').hidden=!all.length;if(!v)return;
  $('vd').href=SOURCE+v.file;const n=v.news?.[lang]||v.news?.en||[];$('vl').innerHTML=(Array.isArray(n)?n:[]).map(t=>`<li>${esc(t)}</li>`).join('');$('vb').textContent=mine?tr('Install again'):isTest(v.version)?tr('Install this test build'):_`Install version ${v.version}`;
  $('vw').textContent=isTest(v.version)?tr('A test build. Nobody tried it yet, and things in it can be broken.'):newer('0.5.2',v.version)?tr("This old version may not find updates by itself. To come back you need an update file."):!isTest(ver)&&newer(ver,v.version)?tr('Older than what is on the menorah now. Newer effects and settings are gone in it.'):'';$('vw').hidden=!$('vw').textContent};
const pickLook=async()=>{if(allLook)return;allLook=true;pickUi();const a=new AbortController(),t=setTimeout(()=>a.abort(),6000);
  try{const q=await fetch(SOURCE+'all.json',{cache:'no-cache',signal:a.signal});if(!q.ok)throw 0;const j=await q.json();all=j.filter(v=>v.bytes>0&&/^[\w.-]+$/.test(v.version)&&/^all\/[\w.-]+\.bin$/.test(v.file))}catch(e){all=[]}clearTimeout(t);allLook=false;
  $('vs').innerHTML=all.map((v,i)=>`<option value="${i}">${isTest(v.version)?tr('Test build'):v.version} · ${esc(v.made)}${v.version===ver?' · '+tr('installed'):''}</option>`).join('');const k=all.findIndex(v=>v.version===ver);if(k>=0)$('vs').value=k;pickUi()};
$('vs').onchange=pickUi;$('vb').onclick=()=>{const v=all[+$('vs').value];if(!v)return;if(!DEV)return upSay(tr('Preview only: updates install from the menorah itself.'));getUpdate(v.file+'?v='+v.version,v.bytes)};
