/* The active theme: picking one, changing its colors, and what the two-color effects get */
const cols=()=>S.live;
/* A and B for the two-color effects. On a blended theme with more than two colors they slowly move through it together, half a theme apart. Otherwise they are its first two colors. STEADY effects never move them */
const RAINBOW=CS.find(c=>c.id==='Full color'),STEADY=['solid','stack','glitter','marbles','ballpit'];
const pair=(t,id)=>S.sm&&S.live.length>2&&!STEADY.includes(id)?[E.even(S.live,t*.04),E.even(S.live,t*.04+.5)]:S.live;
const bar=(c,s)=>s?`linear-gradient(${lang==='he'?-90:90}deg,${c.map(css).join()})`:`linear-gradient(${lang==='he'?-90:90}deg,${c.map((v,j)=>`${css(v)} ${j/c.length*100}% ${(j+1)/c.length*100}%`).join()})`;
/* live colors and schemes. Choosing a color during the demo ends it and stays on that effect. Favorites goes on, in the new colors */
const keepFx=()=>{if(!demo?.fav)demoStop('')};
const schemesAll=()=>[...S.own,...CS],nameC=()=>schemesAll().find(c=>c.id===S.sel)?.n||tr(S.live.length===2?'Two colors':'Custom colors');
/* the colors were changed by hand. Two of them are the theme Two colors from now on */
const byHand=()=>{if(S.live.length===2){S.two=S.live.map(c=>[...c]);S.sm=0;S.sel=TWO.id}else S.sel=''};
const useC=o=>{keepFx();S.live=o.c&&o.c.map(c=>[...c]);S.sm=o.s||0;S.sel=o.id;ui()};
const setC=(i,c)=>{keepFx();const L=S.live.map(v=>[...v]);L[i]=c;S.live=L;byHand()};
/* S5 and S7: the remote works with two colors, so the rest of the theme drops */
const nextC=i=>{keepFx();if(S.live.length>2){S.live=S.live.slice(0,2);S.sm=0}const L=S.live,n=ONE.length;let k=ONE.findIndex(d=>hex(d[1])===hex(L[i]));do k=(k+1)%n;while(hex(ONE[k][1])===hex(L[1-i]));setC(i,ONE[k][1])}; /* A and B are never the same */
let csig='';
function schemes(){
  const L=S.live,f=by[S.fx];$('cu').textContent=f.color==='fixed'?_`${f.name} always keeps the same colors, so these don't change it.`:tr('Tap a color to change it. A is the main color, B is the background.')+(L.length<3?'':' '+(S.sm?tr('Effects with two colors slowly move through them all.'):tr('Full theme effects use them all.')));
  $('lv').innerHTML=L.map((c,i)=>`<button class="lc" data-sl="${i}" style="--c:${css(c)}" aria-haspopup="dialog" aria-label="${_`Color ${'ABCDEF'[i]}, ${hex(c)}. Change it`}"><i></i>${'ABCDEF'[i]}</button>`).join('');
  const g=JSON.stringify(S.own);if(g!==csig){csig=g;const x=$('pals').scrollLeft;$('pals').innerHTML=`<button id="cNew"><b>+</b>${tr('Add custom')}</button>`+schemesAll().map(c=>`<div class="sm" data-id="${esc(c.id)}"><button class="use" data-use="${esc(c.id)}"><i style="background:${bar(c.c,c.s)}"></i><span>${esc(c.n)}</span></button>${S.own.includes(c)?`<button class="e" data-ce="${esc(c.id)}" aria-label="${_`Edit ${esc(c.n)}`}">${tr('Edit')}</button>`:''}</div>`).join('');$('pals').scrollLeft=x}
  $('pals').querySelector(`[data-id="${TWO.id}"] i`).style.background=bar(TWO.c);
  for(const c of $('pals').querySelectorAll('.sm')){const on=c.dataset.id===S.sel;c.classList.toggle('on',on);c.firstChild.setAttribute('aria-pressed',on)}
}
const pickAt=i=>wheel(_`Color ${'ABCDEF'[i]}`,S.live[i],c=>{setC(i,c);schemes();badges()},ui);
$('lv').onclick=e=>{const b=e.target.closest('button');if(b)pickAt(+b.dataset.sl)};
$('cSw').onclick=()=>{keepFx();const L=S.live.map(c=>[...c]);[L[0],L[1]]=[L[1],L[0]];S.live=L;byHand();ui()};
$('pals').onclick=e=>{const b=e.target.closest('button');if(!b)return;if(b.id==='cNew')form();else if(b.dataset.use)useC(schemesAll().find(c=>c.id===b.dataset.use));else if(b.dataset.ce)form(S.own.find(c=>c.id===b.dataset.ce))};
