/* Starts everything. Keep it last */
const still=matchMedia('(prefers-reduced-motion:reduce)').matches;let last=0;if(still)T=2.4;
const frame=n=>{const dt=Math.min(.05,(n-last)/1000||0);last=n;if(!still)T+=dt*rate(tune(S.fx)[0],S.fx);else T=2.4;if(test){test.t+=dt;if(test.t>=STEPS[test.i].s)testAt(test.i+1)}else if(demo&&S.on){demo.t+=dt*rate(tune(S.fx)[0],S.fx);if(demo.t>=E.round(S.fx))demoAt(demo.i+1)}draw();requestAnimationFrame(frame)};
const devText=()=>{if(DEV){$('as').textContent=tr('Log, calibration, size, pins and reset');$('hl').textContent=tr("tonight's number, speed, intensity, colors and brightness")}};
if(DEV){for(const e of document.querySelectorAll('.pre'))e.hidden=true;$('rv').hidden=true;$('later').hidden=false;$('pn1').hidden=false;$('hw').hidden=$('prt').hidden=true;poll()}
speak(lang);const ro=new ResizeObserver(size);ro.observe(cv);requestAnimationFrame(frame);
