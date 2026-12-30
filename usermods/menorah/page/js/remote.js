/* The 12-button remote: layout, what each key does, and the codes the real one sends */
/* the remote: key, what it does, action, spoken name. Same order as the real one */
const svg=d=>`<svg viewBox="0 0 24 24" width="22" height="22" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">${d}</svg>`;
const sun=q=>svg(`<circle cx="12" cy="12" r="${q}"/>`+[0,45,90,135,180,225,270,315].map(a=>`<path d="M12 ${q>4?2.2:5}V${q>4?4.4:6}" transform="rotate(${a} 12 12)"/>`).join('')),moon=svg('<path d="M9 3.5a9 9 0 1 0 11.5 11.5A8 8 0 0 1 9 3.5z"/>');
/* speed goes up or down in steps of 10% and stops at 10 and 100. Intensity has one key, so after 100 it starts again at 10 */
let note='',nt=0;const lvl=(i,d)=>{const f=by[S.fx],w=tr(['Speed','Intensity'][i]);if(!(i?f.intensity:f.speed))note=i?_`${f.name} has no intensity setting`:_`${f.name} has no speed setting`;else{const t=[...tune(S.fx)],q=d<0?Math.max(1,Math.ceil(t[i]/25.5-.03)-1):Math.floor(t[i]/25.5+.03)+1;t[i]=Math.round((q>10?d?10:1:q)*25.5);S.tune={[S.fx]:t};note=`${w} ${pct(t[i])}`}clearTimeout(nt);nt=setTimeout(()=>{note='';ui()},1800)};
const REM=[['ON','on',()=>S.on=1],['S1','intensity',()=>lvl(1)],['OFF','off',()=>{test=null;demoStop();S.on=0}],['S3','effect back',()=>step(-1)],[moon,'night',()=>S.night=(S.night+1)%9,'Moon'],['S4','next effect',()=>step(1)],
[sun(4.6),'brighter',()=>S.bri=Math.min(5,S.bri+1),'Large sun'],['S2','faster',()=>lvl(0,1)],[sun(3.2),'dimmer',()=>S.bri=Math.max(0,S.bri-1),'Small sun'],['S5','color A',()=>nextC(0)],['S6','slower',()=>lvl(0,-1)],['S7','color B',()=>nextC(1)]];
/* little badges: what each key is set to now */
const pct=v=>Math.round(v/2.55)+'%',BADGE={1:()=>by[S.fx].intensity?pct(tune(S.fx)[1]):'–',4:()=>S.night,6:()=>S.bri*20+'%',7:()=>by[S.fx].speed?pct(tune(S.fx)[0]):'–',9:()=>S.live[0],11:()=>S.live[1]};
const badges=()=>{for(const i in BADGE){const v=BADGE[i](),e=$('g'+i),col=i==='9'||i==='11';if(col){e.className='c';e.style.setProperty('--c',css(v))}else e.textContent=v;const q=REM[i];$('k'+i).setAttribute('aria-label',_`${tr(q[3]||q[0])}, ${tr(q[1])}. Now ${col?hex(v):v}`)}send()};
$('gear').innerHTML=svg('<path d="M4 7h9M17 7h3M4 17h3M11 17h9"/><circle cx="15" cy="7" r="2.2"/><circle cx="9" cy="17" r="2.2"/>');
/* the codes the real remote sends, by key */
const CODE=[1,16,2,18,3,19,9,17,8,20,21,22];
$('rem').onclick=e=>{const b=e.target.closest('button');if(!b)return;const i=+b.id.slice(1),q=REM[i];log('remote',`${tr(q[3]||q[0])}, ${tr(q[1])} · ${_`code ${CODE[i]}`} · ${tr('on-screen remote')}`);q[2]();ui()};
