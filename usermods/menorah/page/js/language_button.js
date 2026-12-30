/* The language button. speak() paints the whole page again in a language, and also runs once at the start */
/* the language button. FIXED = every piece of text and every label written in the page itself, kept in English so it can change back and forth */
const FIXED=[];for(const w=document.createTreeWalker(document.body,4);w.nextNode();){const n=w.currentNode;if(!n.parentNode.closest('script,style,#lm,#lb')&&/[a-z]/i.test(n.data)){const t=n.data,k=t.trim();FIXED.push(()=>n.data=t.replace(k,()=>tr(k)))}}
for(const a of['aria-label','title','placeholder'])for(const e of document.body.querySelectorAll(`[${a}]`))if(!e.closest('#lm')){const k=e.getAttribute(a);FIXED.push(()=>e.setAttribute(a,tr(k)))}
const speak=l=>{lang=l;const h=document.documentElement;h.lang=l==='zh'?'zh-Hans':l;h.dir=l==='he'?'rtl':'ltr';for(const f of FIXED)f();
  $('lb').textContent=LANGS[l][0];$('lb').setAttribute('aria-label',`${tr('Language')}, ${LANGS[l][1]}`);$('lm').innerHTML=Object.entries(LANGS).map(([k,q])=>`<button data-l="${k}" lang="${k}" aria-pressed="${k===l}">${q[1]}</button>`).join('');
  $('rem').innerHTML=[0,3,6,9].map(i=>`<div class="keys">${REM.slice(i,i+3).map(([a,b,,n],j)=>`<button id="k${i+j}"${n?` aria-label="${tr(n)}, ${tr(b)}"`:''}><b>${tr(a)}</b><small>${tr(b)}${BADGE[i+j]?`<em id="g${i+j}" aria-hidden="true"></em>`:''}</small></button>`).join('')}</div>`).join('');
  $('dots').innerHTML=ONE.map(([n,c],i)=>`<button class="dot" data-c="${i}" style="--c:${css(c)}" aria-label="${tr(n)}" title="${tr(n)}"></button>`).join('');
  $('bds').innerHTML=Object.entries(BOARDS).map(([k,b])=>`<button data-b="${k}">${tr(b.n)}</button>`).join('');$('fts').innerHTML=Object.entries(MODELS).map(([k,m])=>`<button data-ft="${k}">${m.n}</button>`).join('');$('sk').innerHTML=STRIP.map((q,i)=>`<option value="${i}">${tr(q[0])}</option>`).join('');
  devText();note='';sig=csig='';logW=null;chips();pinUi();logUi();ui();rowAll();for(const i of['mine','all','pals','gs','gc'])$(i).scrollLeft=0;size()};
const langMenu=on=>{$('lm').hidden=!on;$('lb').setAttribute('aria-expanded',on)};
$('lb').onclick=()=>{const on=$('lm').hidden;langMenu(on);if(on)$('lm').querySelector('[aria-pressed=true]').focus()};
$('lm').onclick=e=>{const l=e.target.dataset.l;if(!l)return;try{localStorage.setItem(LKEY,l)}catch(e){}speak(l);langMenu(false);$('lb').focus()};
addEventListener('pointerdown',e=>{if(!e.target.closest('#lb,#lm'))langMenu(false)});addEventListener('keydown',e=>{if(e.key==='Escape'&&!$('lm').hidden){langMenu(false);$('lb').focus()}});
