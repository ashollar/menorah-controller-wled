/* ui() brings the whole page up to date after any change */
function ui(){
  if(badL!==badW){badW=badL;pinSay('')}
  const k=S.mine.indexOf(S.fx),t=tune(S.fx);press('k0',S.on);press('k2',!S.on);
  $('now').textContent=cal?tr('Line up the lights'):aln?tr('Alignment check'):ends?tr('Ends check'):cnt?tr('Count LEDs'):chk.at>=0?tr('Self-check'):test?tr('Measuring the current'):by[S.fx].name;$('st').innerHTML=test?`<span>${tr('Measuring the current')}<small>${calName(test)}</small></span>`:`<span>${tr('1. Measure the current')}<small>${tr('Lights every bulb and branch by itself, right to left, and measures what each one takes. Takes 5 seconds.')}</small></span>`;$('st').disabled=!!test;$('dst').hidden=!demo;$('dst').setAttribute('aria-label',demo?.fav?tr('Stop favorites'):tr('Stop demo'));
  $('pos').textContent=DEV&&!link?(link===null?tr('Connecting…'):tr(LOST)):DEV&&lost&&cal?tr(LOST):cal?tr('Watch the line'):cnt?_`${SEC[cnt.s].n}, ${cnt.n} lit`:chk.at>=0?_`${chk.at}% done`:test?calName(test):note||(demo&&S.on?(demo.fav?_`Favorites ${demo.i+1} of ${demo.list.length}`:_`Demo ${demo.i+1} of ${demo.list.length}`)+' · ':'')+(S.on?(by[S.fx].color==='fixed'?tr('Fixed colors'):nameC()):tr('Lights are off'));
  badges();
  setup();techUi();curUi();checkUi();
  $('mh').textContent=_`${S.mine.length} of ${MAX}. S3 and S4 on the remote step through these in order.`;$('edit').textContent=editing?tr('Done'):tr('Edit list');press('edit',editing);$('reset').hidden=!editing;$('ml').hidden=kind!=='mine'||rev;$('edit').hidden=col!=='all';
  const g=S.mine+'|'+editing;if(g!==sig){sig=g;chips();if(kind==='mine')rowAll(true)}marks();rvUi();schemes();watch();$('wt').textContent=S.lock?tr('A password is set.'):tr('No password. Anyone nearby can join and change the lights.');$('wo').textContent=S.lock?tr('Change password'):tr('Set a password');$('wr').hidden=!S.lock;for(const b of $('fts').children){b.setAttribute('aria-pressed',b.dataset.ft==S.ft);b.disabled=!!sizeSw&&b.dataset.ft!=S.ft}$('fsw').hidden=!sizeSw;$('fp').innerHTML=secs().map(i=>`<span>${SEC[i].n}</span><b>${lenOf(i)}${S.cnt?.[i]?' ✓':''}</b>`).join('');
  const l=JSON.stringify([S.live,S.night,S.ft,S.shape]);if(l!==look){if(look){minis($('all'))}look=l}save();$('co').value=S.co;$('sk').value=S.st;$('sh1').textContent=tr(STRIP[S.st]?.[1]||'Set on the technical page.');push();
}
