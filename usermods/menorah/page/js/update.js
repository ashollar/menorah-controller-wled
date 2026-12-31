/* Settings: update firmware. From the internet, or from a file. Either way it goes to WLED's own /update, which refuses anything that isn't made for this menorah, and then it starts again */
let ver='',upping=false;const upSay=m=>{$('um').hidden=!m;$('um').textContent=m};
const verUi=()=>{$('uv').hidden=!ver;$('uv').textContent=ver==='test'?tr('Installed: a test version.'):_`Installed: version ${ver}.`};
const upBusy=on=>{upping=busy=on;$('ub').disabled=on;autoUi();$('ug').hidden=!on;$('ug').value=0;(on?addEventListener:removeEventListener)('beforeunload',upStay)},upStay=e=>e.preventDefault();
/* wait until it answers again, then load the page fresh: the new firmware can bring a new page */
const upBack=async(old,n=0)=>{await new Promise(r=>setTimeout(r,n?2000:6000));try{const v=JSON.parse(await ask()).ver;upBusy(false);log('system',_`Updated from ${old} to ${v}`);upSay(tr('Done. The menorah is updated.'));setTimeout(()=>location.reload(),2500)}catch(e){if(n<60)return upBack(old,n+1);upBusy(false);upSay(tr("The menorah didn't come back yet. Join its Wi-Fi again and open this page. If the lights stay off, unplug it and plug it back in."))}};
$('ub').onclick=()=>$('uf').click();
const install=async f=>{
  const first=new Uint8Array(await f.slice(0,1).arrayBuffer())[0];
  if(!/\.bin$/i.test(f.name)||first!==0xE9||f.size<3e5)return upSay(_`${f.name} isn't an update file. Nothing was changed.`);
  if(!DEV)return upSay(tr('Preview only: updates install from the menorah itself.'));
  test=null;demoStop();ui();upBusy(true);upSay(tr("Installing. Don't unplug the menorah."));
  const q=new XMLHttpRequest,d=new FormData,old=ver;d.append('update',f,'menorah-update.bin');q.open('POST','/update');
  q.upload.onprogress=e=>{if(e.lengthComputable)$('ug').value=e.loaded/e.total;if(e.loaded===e.total)upSay(tr('Installed. The menorah is starting again, about 20 seconds.'))};
  const fail=()=>{upBusy(false);upSay(/release|compatib|metadata|hardware/i.test(q.responseText)?tr("This file isn't for this menorah. Nothing was changed."):tr("The update didn't install. The menorah keeps its old version. Stay close to it and try again."))};
  q.onload=()=>q.status===200?upBack(old):fail();q.onerror=fail;q.send(d)};
$('uf').onchange=()=>{const f=$('uf').files[0];$('uf').value='';if(f&&!upping)install(f)};
/* From the internet: this phone or computer gets the file and hands it to the menorah, so it has to be on a Wi-Fi with internet, together with the menorah.
   The build bot puts the newest release here, because GitHub's own release files can't be read by a web page. Menorahs that are sold look at this address: never move it */
const SOURCE='https://ashollar.github.io/menorah-controller-wled/update/';
let rel,upLook=false,lookAt=0; /* rel: what is there now. null = no internet, {} = nothing there yet */
const newer=(a,b)=>{const x=a.split('.').map(Number),y=b.split('.').map(Number);for(let i=0;i<3;i++)if(x[i]!==y[i])return x[i]>y[i];return false};
/* the notice on the homepage. Later = not again for a week, on this phone, unless there is an even newer one. Never for our own test builds */
const WEEK=6048e5,isLater=v=>{try{const[a,t]=(localStorage.getItem('bol-later')||'').split('|');return a===v&&Date.now()-t<WEEK}catch(e){return false}};
/* what changed since the version on this menorah, newest first. From whats_new.json, the build bot sends it along. Always in English at least */
const changes=()=>{const L=[];for(const v of Object.keys(rel?.news||{}).filter(v=>/^\d+\.\d+\.\d+$/.test(v)&&newer(v,ver)&&!newer(v,rel.version)).sort((a,b)=>newer(a,b)?-1:1)){const n=rel.news[v],a=n?.[lang]||n?.en;if(Array.isArray(a))L.push(...a)}return L.slice(0,6)};
const newsUi=v=>{const on=!!v&&!upping&&!isLater(v);$('nu').hidden=!on;if(on)$('nut').textContent=_`Version ${v} is ready for your menorah.`;if(on){const L=changes();$('nud').hidden=!L.length;$('nul').innerHTML=L.map(t=>`<li>${esc(t)}</li>`).join('')}};
$('nun').onclick=()=>{try{localStorage.setItem('bol-later',rel.version+'|'+Date.now())}catch(e){}$('nu').hidden=true;$('gear').focus({preventScroll:true})};
$('nuy').onclick=()=>{open('set');$('ua').onclick();$('um').scrollIntoView({block:'center'})};
const autoUi=()=>{if(!DEV)return;const v=rel?.version,test=ver==='test',go=!!v&&(test||newer(v,ver)),far=rel===null&&home.s===2;$('ua').disabled=!go||upping;newsUi(go&&!test?v:'');
  $('ua').textContent=upLook&&!rel?tr('Looking for an update'):!rel?tr('Connect to Wi-Fi to update automatically'):go?(test?_`Install version ${v}`:_`Update to version ${v}`):v?tr('You have the newest version'):tr('No updates yet');
  $('uh').hidden=!far;$('uh').textContent=far?_`The menorah is on ${home.n}. To update automatically, put this phone on ${home.n} too and open ${home.a}`:''};
const autoLook=async()=>{if(!DEV||upLook||upping)return;upLook=true;lookAt=Date.now();autoUi();const a=new AbortController(),t=setTimeout(()=>a.abort(),6000);
  try{const q=await fetch(SOURCE+'menorah-update.json',{cache:'no-cache',signal:a.signal});if(q.status===404)rel={};else{if(!q.ok)throw 0;const j=await q.json();rel=/^\d+\.\d+\.\d+$/.test(j.version)&&j.bytes>0?j:{}}}catch(e){rel=null}clearTimeout(t);upLook=false;autoUi()};
/* when the page opens, and every 6 hours if it stays open. From poll() in connection.js */
const autoSoon=()=>{if(ver&&Date.now()-lookAt>216e5)autoLook()};
$('ua').onclick=async()=>{if(!DEV||upping||!rel?.version)return;const{version,bytes}=rel;upBusy(true);autoUi();upSay(tr('Downloading the update.'));let b=null;
  const a=new AbortController();let t;const alive=()=>{clearTimeout(t);t=setTimeout(()=>a.abort(),20000)};alive();
  try{const q=await fetch(SOURCE+'menorah-update.bin?v='+version,{signal:a.signal});if(!q.ok)throw 0;const r=q.body.getReader(),L=[];let n=0;for(;;){const{done,value}=await r.read();if(done)break;alive();L.push(value);n+=value.length;$('ug').value=Math.min(1,n/bytes)}if(n===bytes)b=new File(L,'menorah-update.bin')}catch(e){}
  clearTimeout(t);upBusy(false);if(!b){upSay(tr("The download didn't work. Nothing was changed. Try again."));return autoUi()}await install(b);autoUi()};
