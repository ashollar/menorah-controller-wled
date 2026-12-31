/* Advanced: the 9-digit code that opens the page */
/* only to make people think twice. The code is right here for anyone to read, and the menorah itself doesn't ask for it. To change it, change this line */
const FACTORY_CODE='250836044'; /* 25 Kislev, 8 nights, 36 lights, 44 with the shamash */
const codeSay=m=>{$('fm').hidden=!m;$('fm').textContent=m};
$('fc').onsubmit=e=>{e.preventDefault();const v=$('fi').value.replace(/\D/g,'');if(v!==FACTORY_CODE)return codeSay(v.length===9?tr("That's not the code."):tr('The code has 9 digits.'));$('fi').value='';codeSay('');$('fc').hidden=true;$('fs').hidden=false;pickLook();log('system',tr('Factory settings opened with the code'));$('fs').querySelector('h3').focus({preventScroll:true})};
/* leaving Advanced locks them again */
const codeLock=()=>{$('fc').hidden=false;$('fs').hidden=true;$('fi').value='';codeSay('')};
