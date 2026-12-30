/* Settings: Wi-Fi password */
/* Wi-Fi password, off unless the owner sets one. This preview only remembers that there is one, never the password. Wi-Fi allows 8-63 plain characters */
$('wo').onclick=()=>{$('pwi').value='';$('pwe').textContent='';$('pw').showModal();$('pw').scrollTop=0;$('pwi').focus()};$('pwx').onclick=()=>$('pw').close();
$('pwf').onsubmit=e=>{e.preventDefault();const v=$('pwi').value,m=v.length<8?tr('Too short. Use at least 8 characters.'):!/^[ -~]+$/.test(v)?tr('Use only English letters, numbers and common symbols.'):v!==v.trim()?tr('Take out the space at the start or end.'):'';if(m){$('pwe').textContent=m;return $('pwi').focus()}S.lock=1;$('pwi').value='';$('pw').close();ui();toast(tr('Password set. Phones need to join again'),null)};
$('wr').onclick=()=>{S.lock=0;ui();toast(tr('Password removed. Phones need to join again'),null)};
