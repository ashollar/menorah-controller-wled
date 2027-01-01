/* Advanced: the 9-digit code that opens the page */
/* only to make people think twice. The code is right here for anyone to read, and the menorah itself doesn't ask for it. To change it, change this line */
const FACTORY_CODE='250836044'; /* 25 Kislev, 8 nights, 36 lights, 44 with the shamash */
/* once the code is right, this phone stays open for 30 days, or until a hard reset from any phone. The menorah makes a new mark at each hard reset (rk, apply.h resetAll) */
const OPEN_KEY='bol-adv',OPEN_FOR=30*864e5;let resetMark=null;
const openWas=()=>{try{const o=JSON.parse(localStorage.getItem(OPEN_KEY));return o&&Date.now()<o.u?o:null}catch(e){return null}},
openKeep=o=>{try{localStorage.setItem(OPEN_KEY,JSON.stringify(o))}catch(e){}},openForget=()=>{try{localStorage.removeItem(OPEN_KEY)}catch(e){}};
const codeSay=m=>{$('fm').hidden=!m;$('fm').textContent=m};
const codeOpen=()=>{$('fi').value='';codeSay('');$('fc').hidden=true;$('fs').hidden=false;pickLook()};
$('fc').onsubmit=e=>{e.preventDefault();const v=$('fi').value.replace(/\D/g,'');if(v!==FACTORY_CODE)return codeSay(v.length===9?tr("That's not the code."):tr('The code has 9 digits.'));openKeep({u:Date.now()+OPEN_FOR,m:resetMark});codeOpen();log('system',tr('Factory settings opened with the code'));advShow(null)};
/* leaving Advanced locks them again, unless this phone is still open */
const codeLock=()=>{if(openWas())return;$('fc').hidden=false;$('fs').hidden=true;$('fi').value='';codeSay('')};
const codeEnter=()=>{if(openWas())codeOpen();else codeLock()};
/* Lock now, and a hard reset from this phone */
const codeShut=()=>{openForget();codeLock()};
/* from each poll: a new mark means someone did a hard reset */
const codeMark=m=>{if(m==null)return;resetMark=m;const o=openWas();if(!o)return;if(o.m==null)openKeep({...o,m});else if(o.m!==m){codeShut();if(pg==='adv')advShow(null,true)}};
$('fl0').onclick=()=>{codeShut();toast(tr('Advanced is locked on this phone'),null)};
