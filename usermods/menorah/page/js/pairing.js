/* Settings: optional remote pairing */
/* pairing, off until someone uses it. No paired remotes = every remote works. Otherwise only the ones in S.pair, up to 4, by the last 6 characters of their address. Only ON pairs, and it does nothing else while waiting. The remote on this page always works */
let wait=0,wtm=0;const pairTell=v=>ask({method:'POST',body:new URLSearchParams({pairing:v})}).catch(()=>{});
/* on the menorah: it listens for ON by itself, for the same 30 seconds. take() in connection.js sees the new remote */
const pairEnd=()=>{clearInterval(wtm);if(DEV&&wait>0)pairTell(0);wtm=wait=0};
const pairUi=()=>{const n=S.pair.length;$('pr0').textContent=n?tr('Only paired remotes work with this menorah.'):tr('Any Beams of Light remote works with this menorah. There is nothing to pair.');
  $('prl').innerHTML=S.pair.map(a=>`<div class="sh"><span>${_`Remote ${a}`}</span><button data-un="${a}" aria-label="${_`Remove remote ${a}`}">${tr('Remove')}</button></div>`).join('');$('prl').hidden=!n;
  $('prb').textContent=n?tr('Pair another remote'):tr('Pair a remote');$('prb').hidden=wait>0||n>3;$('pra').hidden=wait>0||!n;$('prw').hidden=!wait;$('prs').textContent=_`${wait} seconds left.`};
const pairSet=(L,m,was=S.pair)=>{S.pair=L;pairEnd();ui();toast(m,()=>{S.pair=was;ui()})};
$('prb').onclick=()=>{pairEnd();wait=30;if(DEV)pairTell(1);wtm=setInterval(()=>{if(--wait<1){pairEnd();toast(tr('No remote found. Try again, closer to the menorah'),null)}pairUi()},1000);pairUi();$('prx').focus()};$('prx').onclick=()=>{pairEnd();pairUi();$('prb').focus()};
$('prt').onclick=()=>{const a=['4A2F1C','91B07E','C35D28','0E6FA4'].find(v=>!S.pair.includes(v));pairSet([...S.pair,a],_`Paired with remote ${a}`)};
$('prl').onclick=e=>{const a=e.target.dataset.un;if(a)pairSet(S.pair.filter(v=>v!==a),S.pair.length>1?_`Removed remote ${a}`:tr('Any remote works again'))};$('pra').onclick=()=>pairSet([],tr('Any remote works again'));
