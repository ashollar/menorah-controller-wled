/* Settings: when the night moves on, delay, saving power */
/* same rules as the buttons on the box: the delay is for this run only, and changing the mode clears it */
function setup(){
  pairUi();lockUi();verUi();homeUi();
  const m=S.mode,d=S.delay;document.querySelectorAll('[data-m]').forEach(b=>b.setAttribute('aria-pressed',b.dataset.m===m));document.querySelectorAll('[data-e]').forEach(b=>b.setAttribute('aria-pressed',b.dataset.e===S.eco));
  $('dl').hidden=m==='off';$('dl').style.display=m==='off'?'none':'';$('dm').disabled=!d;$('dp').disabled=d>7;$('dv').textContent=m==='sun'?d===1?tr('1 sunset'):_`${d} sunsets`:d===1?tr('1 hour'):_`${d} hours`;
  $('dt').textContent=m==='off'?tr('The night changes only when someone presses the moon button.'):m==='sun'?(d>1?_`Skips the next ${d} sunsets, then adds a night at each one. Good for setting up early.`:d?tr('Skips the next sunset, then adds a night at each one. Good for setting up early.'):tr('Adds a night at every sunset.')):d?_`Waits ${24+d} hours the first time, then 24 hours each time.`:tr('Adds a night every 24 hours, counting from when you turn this on.');
  $('et').textContent=tr({off:'The lights stay on day and night.',eco:'Turns on at sunset, then off after 5 hours.',dim:'20% dimmer at night than your brightness setting.'}[S.eco]);
}
document.querySelectorAll('[data-m]').forEach(b=>b.onclick=()=>{if(S.mode!==b.dataset.m)S.delay=0;S.mode=b.dataset.m;ui()});document.querySelectorAll('[data-e]').forEach(b=>b.onclick=()=>{S.eco=b.dataset.e;ui()});
$('dm').onclick=()=>{S.delay=Math.max(0,S.delay-1);ui()};$('dp').onclick=()=>{S.delay=Math.min(8,S.delay+1);ui()};
