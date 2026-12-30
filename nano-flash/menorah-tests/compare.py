"""Compares two versions of the homepage: every effect, and every screen in 3 languages, on a phone and a wide screen.
Use it after moving code around, when nothing should look different: python compare.py old.html new.html"""
from playwright.sync_api import sync_playwright
import re,sys,os,tempfile
TMP=tempfile.mkdtemp()
def prep(src,dst):
    s=open(src,encoding='utf-8').read();assert s.count("speak(lang);const ro")==1
    s=s.replace("speak(lang);const ro","window.X={E,FX,by,S,CS,env,rate,speak};speak(lang);const ro");s=s.replace("'(prefers-reduced-motion:reduce)').matches","'(prefers-reduced-motion:reduce)').matches||true");open(dst,'w',encoding='utf-8').write(s)
prep(sys.argv[1],TMP+'/a.html');prep(sys.argv[2],TMP+'/b.html')
FX="""()=>{let H=0;const o={};for(const f of [...X.FX].sort((a,b)=>a.no-b.no)){let h=5381,n=0;for(const c of X.CS)for(const night of[0,5,8])for(const v of[26,128,255])for(const t of[.3,7.9,61.7,333.3]){if(c!==X.CS[0]&&(night!==5||v===26))continue;X.S.live=c.c;X.S.sm=c.s||0;X.S.night=night;X.S.tune[f.id]=[128,v];const s=X.env(f.id,t);for(let i=0;i<X.E.LED.length;i+=5)for(const q of f.f(X.E.LED[i],t,s)){h=(h*33+Math.round(q*1e6))%9007199254740881;n++}for(let a=0;a<9;a++)h=(h*33+(X.E.bulb(f.id,a,t,false)?1:0))%9007199254740881}
 o[f.no+' '+f.name]=h+'/'+n+'/'+X.E.round(f.id)+'/'+X.rate(255,f.id)}X.S.tune={};return o}"""
def walk(g):
    out=[]
    snap=lambda t:out.append((t,re.sub(r'\d\d:\d\d:\d\d','T',g.evaluate("""()=>{const o=[];const w=(e,d)=>{if(e.nodeType===3){if(e.data.trim())o.push(e.data.trim());return}if(e.nodeType!==1||['SCRIPT','STYLE'].includes(e.tagName))return;const r=e.getBoundingClientRect(),c=getComputedStyle(e);o.push(e.tagName+' '+[...e.attributes].map(a=>a.name+'='+a.value).sort().join(' ')+' '+[r.x,r.y,r.width,r.height].map(v=>Math.round(v*10)/10)+' '+c.color+c.backgroundColor+c.fontSize+c.fontWeight+c.padding+c.margin+c.borderRadius);for(const k of e.childNodes)w(k,d+1)};w(document.body,0);return o.join('\\n')}"""))))
    c=lambda s:(g.evaluate("s=>document.querySelector(s).click()",s),g.clock.run_for(20))
    for l in('en','he','zh'):
        g.evaluate("l=>X.speak(l)",l);snap(l+' home')
        for i in range(12):c(f'#k{i}')
        c('#k0');snap(l+' keys')
        for k in('two','full','fixed','all'):c(f'#gc [data-k={k}]');snap(l+' '+k)
        for k in('chanukah','nature','calm','playful','patterns','all'):c(f'#gs [data-k={k}]');snap(l+' '+k)
        for u in('Campus','Full color','Ocean to sky','Blue and white'):c(f'#pals [data-use="{u}"]');snap(l+' '+u)
        c('#edit');c('#mine [data-mv="1,1"]');snap(l+' edit');c('#edit');c('#rv');c('#rd');snap(l+' review');c('#un');c('#rv')
        c('#cNew');c('#cp');snap(l+' theme');g.fill('#cn','Mine '+l);c('#cf .go');snap(l+' theme saved')
        c('#lv button');snap(l+' wheel');c('#dots [data-c="4"]');c('#px');snap(l+' color')
        c('#gear');snap(l+' set');c('[data-m="24"]');c('#dp');c('[data-e=eco]');c('#prb');snap(l+' pair');c('#prt');snap(l+' paired');c('#pra')
        c('#wo');snap(l+' wifi');g.fill('#pwi','12345678');c('#pwf .go');snap(l+' wifi set');c('#wr')
        c('#ao');g.locator('#fi').count() and (g.fill('#fi','250836044'),c('#fc button'));snap(l+' adv');g.select_option('#sk','2');g.select_option('#co','1');g.select_option('[data-p="0"]','6');snap(l+' pins');c('#pg');snap(l+' pins saved')
        c('#st');snap(l+' test');c('#st');c('#cn1');c('[data-n="50"]');snap(l+' count');c('#ng');snap(l+' counted');c('#nx');c('#cal');c('#kc1');c('#ku1');snap(l+' cal');c('#kg')
        c('#fts [data-ft="6"]');snap(l+' 6ft');c('#un');c('#hb');snap(l+' reset');c('#hg');snap(l+' was reset')
        g.evaluate("history.back()");g.wait_for_timeout(150);g.evaluate("history.back()");g.wait_for_timeout(150);snap(l+' back')
    return out
R=[]
with sync_playwright() as p:
    b=p.chromium.launch()
    for f in('a','b'):
        r=[]
        for w,h in((390,844),(1200,850)):
            g=b.new_context(viewport={'width':w,'height':h}).new_page();g.clock.install(time=1798600000000);er=[];g.on('pageerror',lambda e:er.append(str(e)));g.goto(f'file://{TMP}/{f}.html');g.clock.run_for(500);g.clock.pause_at(1798600060000);r.append((walk(g),er))
        g=b.new_page();g.goto(f'file://{TMP}/{f}.html');g.wait_for_timeout(300);r.append(g.evaluate(FX));R.append(r)
A,B=R;bad=0
print('effects',len(A[2]),len(B[2]),'different:',[k for k in A[2] if A[2][k]!=B[2].get(k)])
for i in(0,1):
    print('errors',A[i][1],B[i][1]);n=0
    for(t,x),(u,y)in zip(A[i][0],B[i][0]):
        if x!=y:
            n+=1
            if n<4:
                d=[(p,q)for p,q in zip(x.split('\n'),y.split('\n'))if p!=q][:2];print('DIFF',t,d)
    print('screens',len(A[i][0]),'different',n)
