/* Settings: update firmware. The file goes to WLED's own /update, which refuses anything that isn't made for this menorah, and then it starts again */
let ver='',upping=false;const upSay=m=>{$('um').hidden=!m;$('um').textContent=m};
const verUi=()=>{$('uv').hidden=!ver;$('uv').textContent=ver==='test'?tr('Installed: a test version.'):_`Installed: version ${ver}.`};
const upBusy=on=>{upping=busy=on;$('ub').disabled=on;$('ug').hidden=!on;$('ug').value=0;(on?addEventListener:removeEventListener)('beforeunload',upStay)},upStay=e=>e.preventDefault();
/* wait until it answers again, then load the page fresh: the new firmware can bring a new page */
const upBack=async(old,n=0)=>{await new Promise(r=>setTimeout(r,n?2000:6000));try{const v=JSON.parse(await ask()).ver;upBusy(false);log('system',_`Updated from ${old} to ${v}`);upSay(tr('Done. The menorah is updated.'));setTimeout(()=>location.reload(),2500)}catch(e){if(n<60)return upBack(old,n+1);upBusy(false);upSay(tr("The menorah didn't come back yet. Join its Wi-Fi again and open this page. If the lights stay off, unplug it and plug it back in."))}};
$('ub').onclick=()=>$('uf').click();
$('uf').onchange=async()=>{const f=$('uf').files[0];$('uf').value='';if(!f||upping)return;
  const first=new Uint8Array(await f.slice(0,1).arrayBuffer())[0];
  if(!/\.bin$/i.test(f.name)||first!==0xE9||f.size<3e5)return upSay(_`${f.name} isn't an update file. Nothing was changed.`);
  if(!DEV)return upSay(tr('Preview only: updates install from the menorah itself.'));
  test=null;demoStop();ui();upBusy(true);upSay(tr("Installing. Don't unplug the menorah."));
  const q=new XMLHttpRequest,d=new FormData,old=ver;d.append('update',f,'menorah-update.bin');q.open('POST','/update');
  q.upload.onprogress=e=>{if(e.lengthComputable)$('ug').value=e.loaded/e.total;if(e.loaded===e.total)upSay(tr('Installed. The menorah is starting again, about 20 seconds.'))};
  const fail=()=>{upBusy(false);upSay(/release|compatib|metadata|hardware/i.test(q.responseText)?tr("This file isn't for this menorah. Nothing was changed."):tr("The update didn't install. The menorah keeps its old version. Stay close to it and try again."))};
  q.onload=()=>q.status===200?upBack(old):fail();q.onerror=fail;q.send(d)};
