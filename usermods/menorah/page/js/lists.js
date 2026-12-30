/* All effects with its two filters, and My effects */
/* the two sideways rows. Cards are only rebuilt when a list changes, so scrolling and pictures stay steady */
const card=(f,sub,end)=>`<div class="fx" data-id="${f.id}"><button class="run" data-run="${f.id}" title="${lang==='en'?esc(f.about):''}"${f.id==='demo'?` aria-label="${f.name}, ${sub}"`:''}>${f.id==='demo'?`<b class="dm" aria-hidden="true">${f.name}</b>`:`<canvas width="124" height="116" data-m="${f.id}" aria-hidden="true"></canvas>`}<span>${f.id==='demo'?'':f.name}<small>${sub}</small></span></button>${end}</div>`;
/* two filters. Style = what it looks like, from effects.json, whose order is also the order here. Color = where its colors come from. */
const STYLE={chanukah:'Chanukah',nature:'Nature and fire',calm:'Calm',playful:'Playful',patterns:'Patterns'},
COL={two:'Two colors',full:'Full theme',fixed:'Fixed colors'},HELP={all:'',two:'These use colors A and B.',full:'These use every color in the active theme.',fixed:'These always keep the same colors. Themes don\'t change them.'};
let kind='all',col='all',sig='',look='';
const found=()=>FX.filter(fits);
function rowAll(){
  const L=found();
  $('all').innerHTML=(kind==='all'&&col==='all'&&!rev?card(by.demo,tr('Every effect, one after another'),'<button class="tg" data-tg="demo"></button>'):'')+(L.map(f=>card(f,`#${f.no} · ${tr(COL[f.color]).toLowerCase()}`,`<button class="tg" data-tg="${f.id}"></button>`)).join('')||`<p class="soft">${tr('No effects left here. Set Style to All and Color to Any.')}</p>`);$('all').scrollLeft=0;minis($('all'));marks();
}
function rowMine(){
  $('mine').innerHTML=S.mine.map((i,k)=>card(by[i],_`${k+1} on the remote`,editing?`<div class="ed"><button data-mv="${k},-1" aria-label="${_`Move ${by[i].name} left`}" ${k?'':'disabled'}>←</button><button data-mv="${k},1" aria-label="${_`Move ${by[i].name} right`}" ${k<S.mine.length-1?'':'disabled'}>→</button><button data-rm="${i}" ${S.mine.length>1?'':'disabled'}>${tr('Remove')}</button></div>`:'')).join('');minis($('mine'));
}
function marks(){
  for(const c of document.querySelectorAll('.fx'))c.classList.toggle('on',c.dataset.id===(demo?'demo':S.fx));
  const full=S.mine.length>=MAX;for(const b of $('all').querySelectorAll('.tg')){const f=by[b.dataset.tg],has=S.mine.includes(f.id);if(rev||cut.has(f.id)){const c=cut.has(f.id);b.textContent=c?tr('Bring back'):tr('Delete');b.disabled=false;b.removeAttribute('data-in');b.setAttribute('aria-label',`${b.textContent} ${f.name}`);continue}b.textContent=has?tr('Added'):full?tr('List is full'):tr('Add');b.toggleAttribute('data-in',has);b.disabled=!has&&full;b.setAttribute('aria-label',has?_`${f.name} is in My effects. Remove it`:_`Add ${f.name}`)}
}
const reveal=()=>{const c=$('mine').querySelector('.on');if(c)$('mine').scrollTo({left:c.offsetLeft-$('mine').clientWidth/2+c.clientWidth/2,behavior:still?'auto':'smooth'})};
const change=(m,fn)=>{const was=[...S.mine];fn();ui();if(m)toast(m,()=>{S.mine=was;ui()})},drop=i=>S.mine.length>1?change(_`Removed ${by[i].name}`,()=>S.mine=S.mine.filter(v=>v!==i)):toast(tr('Keep at least one effect in the list'),null);
const run=i=>{test=null;if(i==='demo')return demoStart();demoStop('colors');S.fx=i;S.tune={};S.on=1;T=0;warm=false;ui()},step=d=>{if(test)return testAt(test.i+d);const k=S.mine.indexOf(demo?'demo':S.fx),n=S.mine.length;run(S.mine[k<0?(d>0?0:n-1):(k+d+n)%n]);reveal()};
const mv=(L,v)=>{const[k,d]=v.split(',').map(Number);[L[k],L[k+d]]=[L[k+d],L[k]]};
const chips=()=>{if(kind==='cut'&&!cut.size)kind='all';const row=(id,L,on,n)=>{const x=$(id).scrollLeft;$(id).innerHTML=L.map(([k,t])=>{const c=n(k);return`<button data-k="${k}" aria-pressed="${k===on}"${c||k===on?'':' disabled'}>${tr(t)} ${c}</button>`}).join('');$(id).scrollLeft=x},cnt=t=>FX.filter(t).length;
row('gs',[['all','All'],...Object.entries(STYLE),...(cut.size&&!DEV?[['cut','Deleted']]:[])],kind,k=>cnt(f=>inK(f,k)&&inC(f,col)));row('gc',[['all','Any'],...Object.entries(COL)],col,c=>cnt(f=>inK(f,kind)&&inC(f,c)));$('gh').hidden=col==='all';$('gh').textContent=tr(HELP[col])};
for(const id of['gs','gc'])$(id).onclick=e=>{const k=e.target.dataset.k;if(!k)return;if(id==='gs')kind=k;else col=k;chips();rowAll();const b=$(id).querySelector(`[data-k="${k}"]`);b.focus({preventScroll:true})};
document.querySelectorAll('.a').forEach(b=>b.onclick=()=>{const r=$(b.dataset.of);r.scrollBy({left:b.dataset.by*r.clientWidth*(lang==='he'?-.8:.8),behavior:still?'auto':'smooth'})});
$('edit').onclick=()=>{editing=!editing;ui()};$('reset').onclick=()=>change(tr('Original list restored'),()=>S.mine=begin());
$('mine').onclick=e=>{const d=e.target.closest('button')?.dataset;if(!d)return;if(d.run)run(d.run);else if(d.mv)change('',()=>mv(S.mine,d.mv));else if(d.rm)drop(d.rm)};
$('all').onclick=e=>{const d=e.target.closest('button')?.dataset;if(!d)return;if(d.run)return run(d.run);const i=d.tg;if(!i)return;if(rev||cut.has(i))return del(i,!cut.has(i));if(S.mine.includes(i))drop(i);else change(_`Added ${by[i].name}`,()=>S.mine.push(i))};
