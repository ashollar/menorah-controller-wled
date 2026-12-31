/* The effects: one sideways row with two filters. My effects, the ones the remote steps through, is one of them, and the star on a card puts it in or takes it out */
/* cards are only rebuilt when a list changes, so scrolling and pictures stay steady */
const starIcon='<svg viewBox="0 0 24 24" width="22" height="22" aria-hidden="true"><path d="M12 3.2l2.7 5.6 6.1.8-4.5 4.2 1.1 6.1L12 17l-5.4 2.9 1.1-6.1L3.2 9.6l6.1-.8z" stroke-width="1.8" stroke-linejoin="round"/></svg>';
/* DEMO and FAVORITES have big letters where the others have a picture */
const SHOW={demo:()=>`<b class="dm" aria-hidden="true">${by.demo.name}</b>`,favs:()=>`<b class="dm fv" aria-hidden="true">${starIcon}${by.favs.name}</b>`};
const card=(f,sub,end)=>`<div class="fx" data-id="${f.id}"><button class="run" data-run="${f.id}" title="${lang==='en'?esc(f.about):''}"${SHOW[f.id]?` aria-label="${f.name}, ${sub}"`:''}>${SHOW[f.id]?SHOW[f.id]():`<canvas width="124" height="116" data-m="${f.id}" aria-hidden="true"></canvas>`}<span>${SHOW[f.id]?'':f.name}<small>${sub}</small></span></button>${f.id==='favs'?'':`<button class="star" data-star="${f.id}">${starIcon}</button>`}${end}</div>`;
/* two filters. Style = what it looks like, from effects.json, whose order is also the order here. Color = where its colors come from. */
const STYLE={chanukah:'Chanukah',nature:'Nature and fire',calm:'Calm',playful:'Playful',patterns:'Patterns'},
COL={two:'Two colors',full:'Full theme',fixed:'Fixed colors'},HELP={all:'',two:'These use colors A and B.',full:'These use every color in the active theme.',fixed:'These always keep the same colors. Themes don\'t change them.'};
let kind='all',col='all',sig='',look='';
/* My effects shows in the order of the remote, not in the usual one */
const found=()=>kind==='mine'?S.mine.filter(i=>col==='all'||by[i].color===col).map(i=>by[i]):FX.filter(fits);
function rowAll(stay){
  const mine=kind==='mine',L=found(),x=stay?$('all').scrollLeft:0,move=(f,k=S.mine.indexOf(f.id))=>`<div class="ed"><button data-mv="${k},-1" aria-label="${_`Move ${f.name} left`}" ${k?'':'disabled'}>←</button><button data-mv="${k},1" aria-label="${_`Move ${f.name} right`}" ${k<S.mine.length-1?'':'disabled'}>→</button></div>`;
  const list=kind==='all'&&col==='all'&&!rev?[by.demo,by.favs,...L]:L;
  $('all').innerHTML=list.map(f=>card(f,mine?_`${S.mine.indexOf(f.id)+1} on the remote`:f.id==='demo'?tr('Every effect, one after another'):f.id==='favs'?tr('Your starred effects, one after another'):`#${f.no} · ${tr(COL[f.color]).toLowerCase()}`,rev||cut.has(f.id)?`<button class="tg" data-tg="${f.id}"></button>`:mine&&editing?move(f):'')).join('')||`<p class="soft">${tr('No effects left here. Set Show to All effects and Colors to Any.')}</p>`;$('all').scrollLeft=x;minis($('all'));marks();
}
function marks(){
  for(const c of document.querySelectorAll('.fx'))c.classList.toggle('on',c.dataset.id===(demo?demo.fav?'favs':'demo':S.fx));
  for(const b of $('all').querySelectorAll('.star')){const f=by[b.dataset.star],has=S.mine.includes(f.id);b.setAttribute('aria-pressed',has);b.hidden=rev;b.setAttribute('aria-label',has?_`${f.name} is in My effects. Remove it`:_`Add ${f.name} to My effects`)}
  for(const b of $('all').querySelectorAll('.tg')){const f=by[b.dataset.tg];b.textContent=cut.has(f.id)?tr('Bring back'):tr('Delete');b.setAttribute('aria-label',`${b.textContent} ${f.name}`)}
}
const reveal=()=>{const r=$('all'),c=r.querySelector('.on');if(c)r.scrollTo({left:c.offsetLeft-r.clientWidth/2+c.clientWidth/2,behavior:still?'auto':'smooth'})};
const change=(m,fn)=>{const was=[...S.mine];fn();ui();if(m)toast(m,()=>{S.mine=was;ui()})},drop=i=>S.mine.length>1?change(_`Removed ${by[i].name} from My effects`,()=>S.mine=S.mine.filter(v=>v!==i)):toast(tr('Keep at least one effect in the list'),null);
const run=i=>{test=null;if(SHOW[i])return demoStart(i==='favs');demoStop('colors');S.fx=i;S.tune={};S.on=1;T=0;warm=false;ui()},step=d=>{if(test)return testAt(test.i+d);const k=S.mine.indexOf(demo&&!(demo.fav&&!S.mine.includes('favs'))?demo.fav?'favs':'demo':S.fx),n=S.mine.length;run(S.mine[k<0?(d>0?0:n-1):(k+d+n)%n]);reveal()};
const mv=(L,v)=>{const[k,d]=v.split(',').map(Number);[L[k],L[k+d]]=[L[k+d],L[k]]};
/* the two menus. Choices with nothing in them can't be picked. Only written again when something changed, so a menu that is open stays open */
const chips=()=>{if(kind==='cut'&&!cut.size)kind='all';const menu=(id,L,on,has)=>{const h=L.map(([k,t])=>`<option value="${k}"${has(k)||k===on?'':' disabled'}>${tr(t)}</option>`).join('');if($(id).dataset.h!==h){$(id).innerHTML=h;$(id).dataset.h=h}$(id).value=on},is=(k,c)=>k==='mine'?S.mine.some(i=>c==='all'||by[i].color===c):FX.some(f=>inK(f,k)&&inC(f,c));
menu('gs',[['all','All effects'],['mine','★ My effects'],...Object.entries(STYLE),...(cut.size&&!DEV?[['cut','Deleted']]:[])],kind,k=>is(k,col));menu('gc',[['all','Any'],...Object.entries(COL)],col,c=>is(kind,c));$('gh').hidden=col==='all';$('gh').textContent=tr(HELP[col])};
for(const id of['gs','gc'])$(id).onchange=e=>{if(id==='gs')kind=e.target.value;else col=e.target.value;editing=false;chips();rowAll();ui()};
document.querySelectorAll('.a').forEach(b=>b.onclick=()=>{const r=$(b.dataset.of);r.scrollBy({left:b.dataset.by*r.clientWidth*(lang==='he'?-.8:.8),behavior:still?'auto':'smooth'})});
$('edit').onclick=()=>{editing=!editing;ui()};$('reset').onclick=()=>change(tr('Original list restored'),()=>S.mine=begin());
$('all').onclick=e=>{const b=e.target.closest('button'),d=b?.dataset;if(!d)return;if(d.run)return run(d.run);if(d.mv){change('',()=>mv(S.mine,d.mv));return}if(d.tg)return del(d.tg,!cut.has(d.tg));const i=d.star;if(!i)return;
  if(S.mine.includes(i))drop(i);else if(S.mine.length>=MAX)toast(_`My effects is full, ${MAX} is the most. Take one out first.`,null);else change(_`Added ${by[i].name} to My effects`,()=>S.mine.push(i))};
