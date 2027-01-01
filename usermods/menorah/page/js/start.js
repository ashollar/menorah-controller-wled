/* Starts everything. Keep it last */
const still=matchMedia('(prefers-reduced-motion:reduce)').matches;let last=0;if(still)T=2.4;
const frame=n=>{const dt=Math.min(.05,(n-last)/1000||0);last=n;if(!still)T+=dt*rate(tune(S.fx)[0],S.fx);else T=2.4;if(test&&!DEV){test.t+=dt;if(test.t>=(test.p?.1:.5))calPlay(test.i+1)}else if(demo&&S.on&&!DEV){demo.t+=dt*rate(tune(S.fx)[0],S.fx);demo.r+=dt;if(demo.t>=E.round(S.fx)){demo.t=0;if(!demo.fav||demo.r>=29.5)demoAt(demo.i+1)}}draw();requestAnimationFrame(frame)};
const devText=()=>{if(DEV){$('hl').textContent=tr("tonight's number, speed, intensity, colors and brightness")}};
if(DEV){for(const e of document.querySelectorAll('.pre'))e.hidden=true;$('rv').hidden=true;$('later').hidden=false;$('hw').hidden=$('prt').hidden=true;poll()}
if(DEV)$('lic').href=window.SIM?'../LICENSE':'/license';
/* ?demo at the end of the address: for people to play with, on the store. Without our own review tool and what only makes sense on a real menorah */
if((!DEV||window.SIM)&&/[?&]demo\b/.test(location.search)){$('rv').hidden=$('ao').hidden=$('ub').closest('.card').hidden=$('hwt').closest('.card').hidden=true;for(const e of document.querySelectorAll('[data-lk]'))e.hidden=true}
/* online: the same page on a simulated menorah, the real firmware in the browser (Aharon, Jan 1), see usermods/menorah/sim/README.md */
if(!DEV&&/github\.io$/.test(location.hostname)){const a=document.createElement('a');a.id='simgo';a.href='sim/'+location.search;a.textContent=tr('Try it on a simulated menorah');document.body.appendChild(a)}
speak(lang);const ro=new ResizeObserver(size);ro.observe(cv);requestAnimationFrame(frame);
