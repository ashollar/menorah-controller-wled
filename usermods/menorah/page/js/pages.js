/* Moving between home, Settings and Advanced, and the message at the bottom with Undo */
const toast=(m,u)=>{log('system',m);undo=u;$('tm').textContent=m;$('un').hidden=!u;$('toast').hidden=false;clearTimeout(tt);tt=setTimeout(()=>$('toast').hidden=true,6000)};
$('un').onclick=()=>{$('toast').hidden=true;undo?.()};
/* three pages: home, Settings, and Advanced inside Settings. The phone's back button steps back through them too */
const PG={home:'home',set:'setp',adv:'advp'},UP={set:'home',adv:'set'};let pg='home';const pgY={home:0,set:0};
const show=(to,back)=>{if(to===pg)return;pairEnd();const from=pg;if(from==='adv'&&!$('pg').disabled)toast(tr('Pin changes were not saved'),null);else if(from==='adv'&&techDirty())toast(tr('Technical settings were not saved'),null);if(!back)pgY[from]=scrollY;pg=to;for(const k in PG)$(PG[k]).hidden=k!==to;$('gear').hidden=to!=='home';if(from==='adv')codeLock();editing=false;if(to==='set'&&!back)autoLook();if(to==='adv'){pinNew();techNew();logUi()}ui();if(back)size();scrollTo(0,back?pgY[to]:0);(back?$(from==='adv'&&to==='set'?'ao':'so'):$(to==='adv'?'ah':'sh')).focus({preventScroll:true})};
const open=to=>{show(to);try{history.pushState({pg:to},'')}catch(e){}},backUp=()=>{let h=0;try{h=history.state?.pg}catch(e){}show(UP[pg]||'home',true);if(h)try{history.back()}catch(e){}};
$('gear').onclick=$('so').onclick=()=>open('set');$('ao').onclick=()=>open('adv');for(const b of document.querySelectorAll('.bk'))b.onclick=backUp;
addEventListener('popstate',e=>{for(const d of document.querySelectorAll('dialog[open]'))d.close();const to=e.state?.pg||'home',o=['home','set','adv'];show(to,o.indexOf(to)<o.indexOf(pg))});try{history.scrollRestoration='manual';if(history.state?.pg)history.replaceState(null,'')}catch(e){}
