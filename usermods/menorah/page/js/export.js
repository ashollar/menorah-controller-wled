/* Advanced: export the setup as a file, to build it into the firmware as the preset for this size */
/* "settings" has the same names and values as POST /menorah, see firmware/web.h. The rest is for people. Only what belongs to the menorah itself, nothing the customer picked */
const setupFile=()=>{const w=want(),leds={};for(const i of secs())leds[SEC_EN[i]]=lenOf(i)+(S.cnt?.[i]?' counted':' estimate');
  return{what:'Beams of Light menorah setup',made:new Date().toLocaleDateString('en-CA'),size:`${S.ft} ft`,board:S.board,strip:STRIP[S.st]?.[0]||'other',leds,settings:Object.fromEntries(['ft','sh','cal','st','co','wh','sp','mx','pins'].map(k=>[k,w[k]]))}};
const SEC_EN=['Night 8','Night 7','Night 6','Night 5','Stem','Night 4','Night 3','Night 2','Night 1','Top'];
$('ex').onclick=()=>{if(!DEV)return toast(tr('Preview only: the file downloads from the menorah itself'),null);const f=setupFile();saveFile(`menorah-setup-${S.ft}ft-${f.made}.json`,JSON.stringify(f,null,2)+'\n').then(()=>toast(tr('Setup file downloaded'),null),()=>toast(tr("The file didn't come through. Try again."),null))};
