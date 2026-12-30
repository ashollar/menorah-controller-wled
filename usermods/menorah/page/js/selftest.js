/* Advanced: self-test */
/* self-test: every bulb by itself, then every branch by itself in red, green, blue and white. Left to right, seen from the front, always at full brightness. Settings are not touched */
const WHO=a=>a===4?tr('shamash'):_`night ${ORDER.indexOf(a)+1}`,RGBW=[['red',[255,0,0]],['green',[0,255,0]],['blue',[0,0,255]],['white',W3]];
const STEPS=[...ARMS.map(r=>({b:r.a,s:1.2,get n(){return _`Bulb ${r.a+1} of 9, ${WHO(r.a)}`}})),...ARMS.flatMap(r=>RGBW.map(([n,c])=>({l:r.a,c,s:.7,get n(){return _`Branch ${r.a+1} of 9, ${WHO(r.a)}, ${tr(n)}`}})))];
const testAt=i=>{if(i>=STEPS.length){test=null;note=tr('Self-test finished');clearTimeout(nt);nt=setTimeout(()=>{note='';ui()},4000)}else test={i:Math.max(0,i),t:0};ui()},testToggle=()=>{log('system',test?tr('Self-test stopped'):tr('Self-test started'));if(test){test=null;return ui()}demoStop();testAt(0)};
$('da').onclick=demoToggle;$('dst').onclick=()=>{test=null;demoStop();ui()};$('st').onclick=testToggle;
