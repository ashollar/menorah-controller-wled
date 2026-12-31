/* Settings: put the menorah on the customer's Wi-Fi. Its own Wi-Fi always stays on next to it */
/* how it stands, from the menorah: the state (HomeWifi in shared.h), the Wi-Fi's name, and the menorah's address there */
let home={s:0,n:'',a:''},nets=[],net=null,looking=false,lookN=0;
const homeUi=()=>{const{s,n,a}=home,has=s===2||s===3,on=s===1;
  $('hwt').textContent=s===1?_`Connecting to ${n}. Your phone may lose the menorah's Wi-Fi for a moment. If it does, join it again.`:s===2?_`Connected to ${n}. Phones and computers on that Wi-Fi can open this page at ${a}`:s===3?_`${n} is out of reach right now. The menorah keeps trying.`:s===4?_`The password for ${n} didn't work.`:s===5?_`Couldn't find ${n}. Is it on?`:s===6?_`Couldn't connect to ${n}. Try again, or bring the menorah closer to the router.`:tr("The menorah works fine without it. On your Wi-Fi, you can open this page without switching to the menorah's Wi-Fi.");
  $('hws').hidden=has||on||looking||!!net;$('hws').textContent=tr(nets.length?'Look again':'Choose your Wi-Fi');$('hwd').hidden=!has;$('hwl').hidden=has||on||!!net||!nets.length;$('hwn').hidden=!looking;$('hwf').hidden=has||on||!net;autoUi()};
/* the menorah looks around, which takes a few seconds. Company networks that ask for a user name don't work, and other menorahs are left out */
const homeLook=async()=>{const me=++lookN;nets=[];net=null;looking=true;$('hwe').textContent='';homeUi();let L=[];
  if(!DEV){await new Promise(r=>setTimeout(r,700));L=[{ssid:'Home',rssi:-50,enc:3},{ssid:'Office',rssi:-82,enc:3},{ssid:'Guests',rssi:-60,enc:0}]}
  else for(let n=0;n<12&&!L.length&&me===lookN;n++){try{L=JSON.parse(await ask({},'/json/net')).networks||[]}catch(e){}if(!L.length)await new Promise(r=>setTimeout(r,1000))}
  if(me!==lookN)return;const seen={};for(const q of L)if(q.ssid&&q.enc!==5&&!/^Menorah-[0-9a-f]{6}$/i.test(q.ssid)&&!(seen[q.ssid]?.rssi>=q.rssi))seen[q.ssid]=q;
  nets=Object.values(seen).sort((a,b)=>b.rssi-a.rssi);looking=false;
  $('hwl').innerHTML=nets.map((q,i)=>`<button class="nav" data-net="${i}"><span><bdi>${esc(q.ssid)}</bdi>${q.rssi<-78||!q.enc?`<small>${[q.rssi<-78&&tr('Weak signal'),!q.enc&&tr('No password')].filter(Boolean).join(' · ')}</small>`:''}</span></button>`).join('');
  $('hwe').textContent=nets.length?'':tr('No Wi-Fi found. Try again closer to the router.');homeUi()};
const homeJoin=async(q,pass)=>{home={s:1,n:q.ssid,a:''};nets=[];net=null;$('hwi').value='';$('hwe').textContent='';homeUi();
  if(!DEV)return setTimeout(()=>{home={s:2,n:q.ssid,a:'192.168.1.50'};homeUi()},1500);
  try{await ask({method:'POST',body:new URLSearchParams({wn:q.ssid,wp:pass})})}catch(e){home={s:6,n:q.ssid,a:''};homeUi()}};
/* from poll() in connection.js */
const homeTake=(s,n,a)=>{if(s===home.s&&n===home.n&&a===home.a)return;const was=home.s;home={s,n,a};if(s===2&&was===1)log('system',_`Connected to ${n}`);homeUi()};
$('hws').onclick=homeLook;
$('hwl').onclick=e=>{const b=e.target.closest('[data-net]');if(!b)return;net=nets[b.dataset.net];if(!net.enc)return homeJoin(net,'');$('hwp').textContent=_`Password for ${net.ssid}`;$('hwi').value='';$('hwe').textContent='';homeUi();$('hwi').focus()};
$('hwx').onclick=()=>{net=null;$('hwi').value='';$('hwe').textContent='';homeUi()};
$('hwv').onclick=()=>{const on=$('hwi').type==='password';$('hwi').type=on?'text':'password';press('hwv',on)};
$('hwi').oninput=()=>$('hwe').textContent='';
$('hwf').onsubmit=e=>{e.preventDefault();const v=$('hwi').value;if(v.length<8||v.length>64){$('hwe').textContent=tr('A Wi-Fi password has at least 8 characters.');return $('hwi').focus()}homeJoin(net,v)};
$('hwd').onclick=()=>{home={s:0,n:'',a:''};nets=[];homeUi();if(DEV)ask({method:'POST',body:new URLSearchParams({wn:''})}).catch(()=>{})};
