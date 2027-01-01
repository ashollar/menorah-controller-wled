import subprocess,threading,json,re,time,http.server,urllib.parse
from playwright.sync_api import sync_playwright
P=subprocess.Popen(['/tmp/host/sim'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True);K=threading.Lock();down=False;posts=[];times=[];counts=[];uploads=[];scans=[];wrote=[-1];tell=[False];saved=['',b'']
def do(l):
    with K: P.stdin.write(l+'\n');P.stdin.flush();return P.stdout.readline().strip()
h=open(__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'../../usermods/menorah/menorah_page.h')).read();page=bytes(map(int,re.search(r'\{(.*)\}',h,re.S)[1].strip().strip(',').split(',')))
class H(http.server.BaseHTTPRequestHandler):
    def log_message(s,*a):pass
    def out(s,b,t,enc=None,name=None):
        s.send_response(200);s.send_header('Content-Type',t)
        if enc:s.send_header('Content-Encoding',enc)
        if name:s.send_header('Content-Disposition',f'attachment; filename="{name}"')
        s.send_header('Content-Length',str(len(b)));s.end_headers();s.wfile.write(b)
    def do_GET(s):
        if down:s.connection.close();return
        
        if s.path=='/':s.out(page,'text/html','gzip')
        elif s.path=='/updating':s.out(json.dumps({'p':wrote[0]}).encode(),'application/json')
        elif s.path=='/json/net':scans.append(1);s.out(json.dumps({'networks':[] if len(scans)<3 else [{'ssid':'Shop','rssi':-60,'enc':3},{'ssid':'Shop','rssi':-80,'enc':3},{'ssid':'<b>Free','rssi':-85,'enc':0},{'ssid':'Company','rssi':-40,'enc':5},{'ssid':'Menorah-aabbcc','rssi':-30,'enc':0}]}).encode(),'application/json')
        elif s.path=='/currents':s.out(do('CURRENTS').encode(),'application/json')
        elif s.path=='/check':s.out(do('CHECK').encode(),'application/json')
        elif s.path.split('?')[0]=='/logbook':q=urllib.parse.parse_qs(urllib.parse.urlparse(s.path).query).get('dl',[None])[0];s.out(do('BOOK').replace('\t','\n').encode(),'text/plain',name=q)
        elif s.path=='/download':s.out(saved[1],'application/json' if saved[0].endswith('.json') else 'text/plain',name=saved[0]) # what the page sent to be saved, see web.h
        elif s.path.startswith('/log?after='):s.out(do('LOG '+s.path[11:]).encode(),'application/json')
        else:q=do('GET');s.out((q if tell[0] else re.sub(r'"es":"[^"]*"','"es":""',q)).encode(),'application/json') # the made-up menorah has no chips, and those messages would lie over everything
    def do_POST(s):
        if down:s.connection.close();return
        raw=s.rfile.read(int(s.headers['Content-Length']))
        if s.path.startswith('/download?name='):assert 'text/plain' in s.headers['Content-Type'];saved[:]=[urllib.parse.unquote(s.path[15:]),raw];s.out(b'ok','text/plain');return
        b=urllib.parse.unquote(raw.decode('latin1'));assert ('multipart' if s.path=='/update' else 'urlencoded') in s.headers['Content-Type'];
        if s.path=='/update':uploads.append(1);bad=b'OTHER' in raw;s.send_response(500 if bad else 200);q=b'Firmware release mismatch' if bad else b'ok';s.send_header('Content-Length',str(len(q)));s.end_headers();s.wfile.write(q);return
        if s.path=='/tool':counts.append(b);s.out(do('TOOL '+b).encode(),'application/json');return
        (times if b.startswith('tm=') else posts).append(b);s.out(do('POST '+b).encode(),'text/plain')
srv=http.server.ThreadingHTTPServer(('127.0.0.1',8099),H);threading.Thread(target=srv.serve_forever,daemon=True).start()
st=lambda:json.loads(do('GET'))
FXN=len(re.findall(r'\{\d+, mode_',open(__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'../../usermods/menorah/firmware/effect_table.h')).read()));MN=len(st()['mine'].split(','))
with sync_playwright() as p:
    b=p.chromium.launch();errs=[]
    def ctx():
        c=b.new_context(viewport={'width':390,'height':844})
        return c
    c=ctx()
    def new(c):
        g=c.new_page();g.on('pageerror',lambda e:errs.append(str(e)));g.goto('http://127.0.0.1:8099/');g.wait_for_timeout(1200);return g
    # the internet: what the newest release is, and its file
    net={'v':None,'cut':False,'got':0};BIN=b'\xe9'+b'1'*400000
    ALL=[{'version':v,'made':'2026-12-31','bytes':len(BIN),'file':'all/%s.bin'%v,'news':n} for v,n in(('beta-1a2b3c4d',{'en':['<b>new']}),('0.5.4',{'en':['sooner']}),('0.5.0',None))]+[{'version':'x','made':'','bytes':5,'file':'../evil.bin'}]
    def web(r):
        u=r.request.url;assert u.startswith('https://ashollar.github.io/menorah-controller-wled/update/'),u;H={'access-control-allow-origin':'*'}
        if net['v'] is None:return r.abort()
        if u.endswith('all.json'):return r.fulfill(headers=H,content_type='application/json',body=json.dumps(ALL))
        net['last']=u
        if u.endswith('.json'):return r.fulfill(headers=H,content_type='application/json',body=json.dumps({'version':net['v'],'bytes':len(BIN),**({'news':net['news']} if 'news' in net else {})} if net['v'] else {}))
        net['got']+=1;r.fulfill(headers=H,content_type='application/octet-stream',body=BIN[:200000] if net['cut'] else BIN)
    c.route('https://**/*',web)
    g=new(c);T=lambda i,g=g:g.inner_text('#'+i);w=lambda ms=900:g.wait_for_timeout(ms)
    def chk(n,ok,*x):print('ok ' if ok else 'FAIL',n,*x)
    def ap(g,k):
        '''open one page of the Advanced menu, from the menu or from another page'''
        if g.is_visible('[data-apg=%s]'%k):return
        for b in g.locator('[data-apg] .bk2').all():
            if b.is_visible():b.click();g.wait_for_timeout(200)
        g.click('#am [data-ap=%s]'%k);g.wait_for_timeout(300)
    chk('start',T('now')=='Rise to the flames' and not posts,T('now'),posts)
    chk('hidden',not g.is_visible('#rv') and g.is_visible('#so'))
    chk('cards',g.locator('#all .fx').count()==FXN+2,g.inner_text('#mh'),g.locator('#all .star[aria-pressed=true]').count()==MN)
    g.screenshot(path='/tmp/dev1.png');g.click('#gear');w(200);print('  settings:',g.inner_text('#setp').replace(chr(10),' | '));g.click('#ao');g.fill('#fi','250836044');g.click('#fc button');w(200);do('PRESS 19');w();do('PRESS 18');w();print('  adv:',g.inner_text('#advp').replace(chr(10),' | '));chk('Advanced opens on its menu',g.is_visible('#am') and g.locator('#am [data-ap]').count()==6 and not any(x.is_visible() for x in g.locator('[data-apg]').all()));g.click('#am [data-ap=cal]');w(300);chk('a menu page',g.is_visible('#fk3') and g.is_visible('#vis') and not g.is_visible('#am'));g.locator('[data-apg=cal] .bk2').click();w(300);chk('its back button goes to the menu',g.is_visible('#am') and not g.is_visible('#fk3'));g.click('#am [data-ap=fw]');w(300);g.go_back();w(400);chk('and so does the phone',g.is_visible('#am') and g.is_visible('#advp') and not g.is_visible('#lg'));g.click('#am [data-ap=pins]');w(300);g.locator('#advp .bk').click();w(300);chk('the top back button goes to the menu first',g.is_visible('#am') and g.is_visible('#advp'));g.locator('#advp .bk').click();w(200);g.locator('#setp .bk').click();w(200)
    # remote -> page
    for code,what in [(19,'S4'),(3,'moon'),(8,'dim'),(16,'S1'),(17,'S2'),(20,'S5'),(21,'S6'),(22,'S7'),(2,'off')]:
        t=time.time();a=g.evaluate("document.body.innerText+document.querySelector('#lv').innerHTML");do(f'PRESS {code}')
        try:g.wait_for_function('a=>document.body.innerText+document.querySelector("#lv").innerHTML!==a',arg=a,timeout=2000);print('ok  remote',what,'in',round(time.time()-t,2),'s')
        except Exception:print('FAIL remote',what)
        w(300)
    chk('no echo',not posts,posts);chk('pos off',T('pos')=='Lights are off',T('pos'));print(st())
    # page -> menorah
    for k in ['k0','k1','k5','k4','k6','k7','k9','k10','k11','k3']:
        n=len(posts);g.click('#'+k);w(700);print('  ',k,posts[n:])
    s=st();print(s,T('now'))
    # fast presses
    for _ in range(6):g.click('#k5')
    w();chk('fast',st()['fx']==int(g.evaluate("document.querySelector('#all .on small')&&1"))*st()['fx'],st()['fx'],T('now'))
    # the real remote and the on-screen one step the same way, 12 presses of each
    for key,code,name in [('k1',16,'S1'),('k7',17,'S2'),('k10',21,'S6'),('k9',20,'S5'),('k11',22,'S7')]:
        got=[]
        for by in 'page','remote':
            do('POST fx=127&sx=128&ix=128&c=0f5fc8,ffbe00,ffffff&sm=1');w(900);L=[]
            for _ in range(12):
                if by=='page':g.click('#'+key);w(350)
                else:do(f'PRESS {code}')
                L.append([st()[x] for x in('sx','ix','c','sm')])
            got.append(L)
        i=dict(S1=1,S2=0,S6=0,S5=2,S7=2)[name];chk(name+' on the page and the remote do the same',got[0]==got[1],[x[i] for x in got[1]],'' if got[0]==got[1] else [x[i] for x in got[0]])
    # pairing: the real remote is 040506
    g.click('#gear');w(300);chk('pairing is there',g.is_visible('#prb') and not g.is_visible('#prt') and not g.is_visible('#prw'));g.click('#prb');w(500);chk('waits for ON',g.is_visible('#prw') and 'seconds' in T('prs'),T('prs'));do('PRESS 2');w(300);do('PRESS 1');w()
    chk('paired by pressing ON',st()['pair']=='040506' and '040506' in T('prl') and not g.is_visible('#prw') and st()['on']==0,T('prl').replace(chr(10),' '),T('pr0'));g.screenshot(path='/tmp/dev_pair.png');do('PRESS 1');w(300);chk('and it works',st()['on']==1)
    do('POST pair=99AA00');w();n0=st()['night'];do('PRESS 3');w();chk('another remote does nothing',st()['night']==n0 and '99AA00' in T('prl'),T('prl').replace(chr(10),' '))
    g.click('#prb');w(300);g.click('#prx');w(300);do('PRESS 1');w();chk('cancel stops waiting',st()['pair']=='99AA00')
    g.click('#pra');w();do('PRESS 3');w();chk('any remote works again',st()['pair']=='' and st()['night']==(n0+1)%9);g.locator('#setp .bk').click();w(200)
    # every effect starts at its own speed and intensity, always
    do('POST fx=127&sx=230&ix=51');w(700);shown=lambda:(g.inner_text('#g7'),g.inner_text('#g1'));chk('changed',shown()==('90%','20%'),shown());do('PRESS 19');w(500);a=(st()['sx'],st()['ix'],shown());do('PRESS 18');w(500);chk('remote: next and back start at the default',a==(128,128,('50%','50%')) and (st()['sx'],st()['ix'],shown())==(128,128,('50%','50%')),a)
    g.click('#k7');w(400);chk('faster',st()['sx']==153);g.click('#k5');w(500);a=st()['sx'];g.click('#k3');w(500);chk('page: the same',a==128 and st()['sx']==128 and shown()[0]=='50%');g.click('#k7');g.click('#k1');w(500);q=(st()['fx'],st()['sx'],st()['ix']);g.click('#all [data-run=demo]');w(1500);chk('demo uses the defaults',st()['sx']==128,st()['fx']);g.click('#dst');w(900);chk('after the demo it is as it was',q==(st()['fx'],st()['sx'],st()['ix'])==(127,153,153),q)
    # when the night moves on, and saving power: page to menorah and back
    chk('the phone sent the time',times and abs(int(times[-1][3:].split('&')[0])-time.time())<200 and '&tz=' in times[-1],times[-1:])
    g.click('#gear');w(400);on=lambda q:g.get_attribute(q,'aria-pressed')=='true';chk('timer and power saving show',g.is_visible('[data-m="24"]') and g.is_visible('[data-e=eco]') and on('[data-m=sun]') and on('[data-e=off]'))
    g.click('[data-m="24"]');g.click('#dp');g.click('#dp');g.click('[data-e=eco]');w(700);a=st();chk('set on the page',(a['md'],a['dl'],a['ec'])==(2,2,1),a)
    g.click('[data-src="1"]');g.select_option('#ba9','2');g.fill('#bah','100.5');g.click('#baf .go');w(700);chk('the battery arrives',st()['bt']=='1,2,1005,1',st()['bt']);g.click('[data-pt="2"]');g.select_option('[data-pk="2l"]','1');g.click('[data-pk="2b"]');g.select_option('[data-pk="1h"]','3');w(700);chk('the schedule arrives',(st()['ps'],st()['bt'])==('0,3;0.5.1;1.5.1;1.1.0;360.0.5.1;1020.1.5.1;1320.1.2.1','1,2,1005,2'),st()['ps'],st()['bt'])
    do('POST ps=1,4;1.5.1;1.5.1;1.1.0;60.1.3.0');w(900);chk('and comes back',g.get_attribute('[data-ps="1"]','aria-pressed')=='true' and g.locator('#ba6 .pr').count()==1 and g.input_value('[data-pk="3l"]')=='3',g.locator('#ba6 .pr').count());do('POST bt=0,0,0,1');do('POST ps=0,5;0.5.1;1.5.1;1.5.1;360.0.5.1;1020.1.5.1;1320.1.2.1');w(500)
    do('POST md=1&ec=1');w(900);chk('set on the box',on('[data-m=sun]') and on('[data-e=eco]') and g.inner_text('#dv')=='0 sunsets',g.inner_text('#dv'));g.screenshot(path='/tmp/set.png',full_page=True)
    # by date: only with a clock chip
    chk('by date is greyed out without a clock chip',g.is_visible('#bd') and g.is_disabled('#bd') and g.is_visible('#bdn'));chk('next night: at sunset',g.inner_text('#nn')=='Next night: at the next sunset.',g.inner_text('#nn'));do('CHIP 104');w(900);chk('and usable with one',g.is_enabled('#bd') and not g.is_visible('#bdn'));g.click('#bd');w(900);a=st();chk('by date',a['md']==3 and a['ck'] in(1,3) and a['nx']>time.time() and g.inner_text('#nn').startswith('Next night: ') and "menorah's clock" in g.inner_text('#dc') and not g.is_visible('#dl'),g.inner_text('#nn'),g.inner_text('#dc'))
    g.fill('[data-at="1"]','15:45');g.press('[data-at="1"]','Tab');w(900);chk('its own time for Friday',st()['tl']=='1050,945,1095',st()['tl']);do('POST tl=1000,945,1095');w(900);chk('time set on another phone',g.input_value('[data-at="0"]')=='16:40');g.screenshot(path='/tmp/dev_date.png',full_page=True);n=len(posts);w(2000);chk('quiet by date',len(posts)==n);chk('no UV sensor: no sunset',g.is_disabled('[data-m=sun]'));do('POST md=1');w(900);chk('and it says so','no UV sensor' in g.inner_text('#dt'),g.inner_text('#dt'));do('CHIP 0');w(900);chk('chip gone: hidden again',not g.is_visible('#bd') and st()['md']==1)
    # the three chips
    do('CHIP 1104');w(300);do('PASS 5');w(900);g.locator('#setp .bk').click();g.click('#gear');g.click('#ao');w(200)
    if g.is_visible('#fi'):g.fill('#fi','250836044');g.click('#fc button');w(300)
    ap(g,'sens');c=lambda:g.inner_text('#nl2').replace(chr(10),' ');chk('chips',"UV 850, light 300 lux" in c() and "12.0 V, 3.40 A, 41 W" in c() and 'Not set yet' in g.inner_text('#nst'),c());g.click('#nw');w(900);chk('night starts at the UV of now',st()['sl']==850 and 'counts as day' in g.inner_text('#nst'),st()['sl'],g.inner_text('#nst'));g.locator('#nl2').scroll_into_view_if_needed();g.screenshot(path='/tmp/dev_chips.png')
    g.fill('#nr','5');g.press('#nr','Tab');w(700);chk('resistor',st()['sr']==50);g.fill('#nr','abc');g.press('#nr','Tab');w(500);chk('nonsense is refused',st()['sr']==50 and g.input_value('#nr')=='5',g.input_value('#nr'));n=len(posts);do('PASS 3');w(1500);chk('quiet with chips',len(posts)==n);do('POST sl=0&sr=20');do('CHIP 0');do('PASS 8');w(900);chk('chips gone',c().count('Not found')==3,c());g.locator('#advp .bk').click();w(200);g.locator('#advp .bk').click();w(200)
    # locks
    n=st()['night'];g.click('#lkr');w(600);do('PRESS 3');w(300);chk('remotes locked',st()['lr']==1 and st()['night']==n and on('#lkr') and 'Locked' in g.inner_text('#lkrt'));g.click('#lkr');w(600);do('PRESS 3');w(600);chk('and unlocked',st()['lr']==0 and st()['night']==(n+1)%9)
    g.click('#lkb');w(600);chk('box locked',st()['lb']==1);g.screenshot(path='/tmp/set2.png',full_page=True);do('POST lb=0');w(900);chk('unlocked elsewhere',not on('#lkb'))
    # the customer's Wi-Fi
    ht=lambda:g.inner_text('#hwt');chk('wifi: not connected','works fine without' in ht() and not g.is_visible('#hwf') and not g.is_visible('#hwd'),ht());g.click('#hws');w(3500);L=[x.replace(chr(10),' ') for x in g.locator('#hwl button').all_inner_texts()];chk('wifi: list',L==['Shop','<b>Free Weak signal · No password'],L)
    g.screenshot(path='/tmp/dev_wifi1.png',full_page=True);g.locator('#hwl button').first.click();g.click('#hwf .go');chk('wifi: empty password','8 characters' in g.inner_text('#hwe'));g.fill('#hwi','wrong1234');g.screenshot(path='/tmp/dev_wifi2.png',full_page=True);g.click('#hwf .go');w(300);chk('wifi: trying','Connecting to Shop' in ht(),ht())
    for _ in range(130):do('GET')
    w(600);chk('wifi: wrong password',"didn't work" in ht() and g.is_visible('#hws'),ht());g.click('#hws');w(1500);g.locator('#hwl button').first.click();g.fill('#hwi','Abcd-1234');posts.clear();g.click('#hwf .go');w(1500);chk('wifi: connected','192.168.1.50' in ht() and g.is_visible('#hwd') and not g.is_visible('#hws'),ht(),posts);g.screenshot(path='/tmp/dev_wifi3.png',full_page=True)
    g.click('#hwd');w(1000);chk('wifi: forgotten','works fine without' in ht() and st()['wi']==0,ht())
    # update
    open('/tmp/bad.txt','w').write('x');open('/tmp/other.bin','wb').write(b'\xe9OTHER'+b'0'*400000);open('/tmp/small.bin','wb').write(b'\xe9');open('/tmp/good.bin','wb').write(b'\xe9'+b'0'*400000)
    um=lambda:g.inner_text('#um');at=lambda x=None:(x or g).locator('#upl .on').inner_text().replace(chr(10),' ');chk('installed version',g.inner_text('#uv')=='Installed: a test version.',g.inner_text('#uv'))
    for q in('/tmp/bad.txt','/tmp/small.bin'):g.set_input_files('#uf',q);w(300);chk('not an update file',"isn't an update file" in um() and not uploads and not g.is_visible('#udr'),um());g.click('#udx');w(200)
    g.set_input_files('#uf','/tmp/other.bin');w(1500);chk('made for something else',"isn't for this menorah" in um() and g.is_enabled('#ub'),um());g.click('#udx');w(200);g.set_input_files('#uf','/tmp/good.bin');w(1500);chk('installing','starts again' in at() and g.is_disabled('#ub') and g.is_visible('#uw') and not g.is_visible('#udx') and g.locator('#upl li').count()==2,at());w(6500);chk('done','It works again' in um() and g.inner_text('#upn')=='✓',um());g.click('#udd');w(1200);chk('fresh page after that',g.is_visible('#gear') and len(uploads)==2)
    # update from the internet
    ua=lambda:(g.inner_text('#ua'),g.is_enabled('#ua'));openSet=lambda:(g.click('#gear'),w(900))
    openSet();chk('auto: no internet',ua()==('Connect to Wi-Fi to update automatically',False) and not g.is_visible('#uh'),ua());do('POST wn=Shop&wp=Abcd-1234');do('GET');do('GET');w();chk('auto: menorah on Wi-Fi, phone not','put this phone on Shop' in g.inner_text('#uh') and '192.168.1.50' in g.inner_text('#uh'),g.inner_text('#uh'))
    back=lambda:(g.locator('#setp .bk').click(),w(300));back();net['v']='';openSet();chk('auto: no release yet',ua()==('No updates yet',False) and not g.is_visible('#uh'),ua());back();net['v']='0.5.0';openSet();chk('auto: a test build can take it',ua()==('Install version 0.5.0',True),ua())
    n=len(uploads);net['cut']=True;g.click('#ua');w(1500);chk('auto: broken download',"didn't work" in um() and len(uploads)==n and ua()[1] and g.is_visible('#udr'),um());net['cut']=False;g.click('#udr');w(1500);chk('auto: try again installs','starts again' in at() and len(uploads)==n+1 and not ua()[1],at(),ua());w(6500);g.click('#udd');w(1200);chk('auto: fresh page after that',g.is_visible('#gear'));do('POST wn=');w()
    # the notice on the homepage, on a menorah that says it has 0.5.0
    c3=ctx();c3.route('https://**/*',web);mine={'v':'0.5.0'};NEWS={'0.5.0':{'en':['old']},'0.5.1':{'en':['one','two']},'0.5.3':{'en':['<b>new']},'0.6.0':{'en':['later']},'x':{'en':['bad']}}
    def old(r):
        if r.request.method!='GET':return r.continue_()
        q=r.fetch();r.fulfill(response=q,body=q.text().replace('"ver":"test"','"ver":"%s"'%mine['v']))
    c3.route('**/menorah',old);seen=lambda x:x.is_visible('#po') and x.get_attribute('#po','data-id')=='update'
    net['v']='0.5.0';g3=new(c3);chk('notice: not when it is the same',not seen(g3));g3.close();net['v']=None;g3=new(c3);chk('notice: not without internet',not seen(g3));g3.close();net['v']='0.5.2';chk('notice: not on a test build',not seen(g))
    g3=new(c3);chk('notice: there',seen(g3) and 'Version 0.5.2' in g3.inner_text('#pot'),g3.inner_text('#po'));g3.screenshot(path='/tmp/dev_news.png');g3.click('#por [data-k="1"]');g3.wait_for_timeout(200);chk('notice: later',not seen(g3));g3.close();g3=new(c3);chk('notice: still later',not seen(g3));g3.close();net['v']='0.5.3';g3=new(c3);chk('notice: an even newer one, no list',seen(g3) and not g3.is_visible('#pol'));g3.close();net['news']=NEWS;g3=new(c3);L=g3.locator('#pol li').all_inner_texts();chk('notice: what changed since 0.5.0, newest first',L==['<b>new','one','two'],L);g3.screenshot(path='/tmp/dev_news3.png')
    # any version, on the Advanced page
    c5=ctx();c5.route('https://**/*',web);mine5={'v':'0.5.0'}
    def old5(r):
        if r.request.method!='GET':return r.continue_()
        q=r.fetch();r.fulfill(response=q,body=q.text().replace('"ver":"test"','"ver":"%s"'%mine5['v']))
    c5.route('**/menorah',old5);g5=new(c5);g5.wait_for_timeout(500);g5.keyboard.press('Escape');g5.wait_for_timeout(200);g5.click('#gear');g5.click('#ao');g5.fill('#fi','250836044');g5.click('#fc button');g5.wait_for_timeout(600);ap(g5,'fw');O=g5.locator('#vs option').all_inner_texts();q='0.5.0';chk('any version: the list',O==['Test build · 2026-12-31','0.5.4 · 2026-12-31','0.5.0 · 2026-12-31'+(' · installed' if q=='0.5.0' else '')] and g5.input_value('#vs')=='2' and g5.inner_text('#vb')=='Install again',O,g5.inner_text('#vb'))
    g5.select_option('#vs','1');chk('any version: 0.5.4',g5.inner_text('#vb')=='Install version 0.5.4' and g5.inner_text('#vl')=='sooner' and not g5.is_visible('#vw') and g5.get_attribute('#vd','href').endswith('/update/all/0.5.4.bin'));g5.select_option('#vs','0');chk('any version: the test build','Nobody tried it' in g5.inner_text('#vw') and '<b>new' in g5.inner_text('#vl'),g5.inner_text('#vw'));g5.locator('#vs').scroll_into_view_if_needed();g5.screenshot(path='/tmp/dev_any.png')
    n=len(uploads);g5.click('#vb');g5.wait_for_timeout(1500);chk('any version: installs it',net['last'].endswith('all/beta-1a2b3c4d.bin?v=beta-1a2b3c4d') and len(uploads)==n+1 and 'starts again' in at(g5),net['last'],at(g5));mine5['v']='beta-1a2b3c4d';g5.wait_for_timeout(8000);chk('any version: done','with a test version' in g5.inner_text('#um'),g5.inner_text('#um'));g5.close(run_before_unload=False);c5.close()
    # someone leaves in the middle
    n=len(uploads);held=[];hang=lambda r:held.append(r);c3.route('**/update',hang);g3.click('#por [data-k="0"]');g3.wait_for_timeout(1500);p=lambda:int(g3.inner_text('#upn').rstrip('%'));a=p();wrote[0]=50;g3.wait_for_timeout(900);q=p();wrote[0]=90;g3.wait_for_timeout(900);chk('update screen: the bar is what the menorah wrote',(a,q,p())==(15,47,73),a,q,p());wrote[0]=-1;chk('update screen: says to stay',g3.is_visible('#uw') and not g3.is_visible('#udx') and g3.inner_text('#udt')=='Updating your menorah',at(g3));g3.screenshot(path='/tmp/dev_up1.png')
    for _ in range(3):g3.keyboard.press('Escape');g3.wait_for_timeout(150)
    chk('update screen: Escape does not close it',g3.is_visible('#uw'));g3.evaluate("history.pushState({},'');history.back()");g3.wait_for_timeout(400);chk('update screen: nor does back',g3.is_visible('#uw'))
    chk('update screen: one upload',len(held)==1,len(held));g3.close(run_before_unload=False);c3.unroute('**/update');w(500);n=len(uploads);g3=new(c3);chk('left in the middle: the page says so',seen(g3) and "didn't finish" in g3.inner_text('#pot') and 'version 0.5.0' in g3.inner_text('#pox'),g3.inner_text('#po'));g3.screenshot(path='/tmp/dev_up2.png')
    g3.click('#por [data-k="0"]');g3.wait_for_timeout(1500);chk('notice: update now',len(uploads)==n+1 and 'starts again' in at(g3),at(g3),len(uploads)-n);chk('notice: the progress is on the screen',g3.evaluate("document.querySelector('#um').getBoundingClientRect().bottom<innerHeight"));g3.screenshot(path='/tmp/dev_news2.png');a=p();mine['v']='0.5.3';g3.wait_for_timeout(2500);chk('update screen: the bar moves while it starts again',80<=a<p()<100,a,p());g3.wait_for_timeout(4000);chk('update screen: done, with the version','now has version 0.5.3' in g3.inner_text('#um') and g3.is_visible('#udd') and not g3.is_visible('#uw'),g3.inner_text('#um'));g3.screenshot(path='/tmp/dev_up3.png');g3.click('#udd');g3.wait_for_timeout(1200);chk('notice: gone after that',not seen(g3) and g3.is_visible('#gear'));g3.evaluate("localStorage.setItem('bol-up','0.5.0')");g3.close();g3=new(c3);chk('left while it started again: says it worked','now has version 0.5.3' in g3.inner_text('#toast'));c3.close();net['v']=None
    g.click('#gear');w(500);do('POST ec=0');w(700);g.go_back();w(400)
    # theme, rainbow
    g.locator('#pals [data-use]').nth(6).click();w();print('  theme',st()['c'],st()['sm'],T('pos'))
    g.locator('#pals [data-use]').nth(1).click();w();chk('Rainbow is six blended colors',st()['c']=='ff0000,ffff00,00ff00,00ffff,0000ff,ff00ff' and st()['sm']==1 and 'Rainbow' in T('pos'),T('pos'))
    # add/remove in list
    g.locator('#all .star[aria-pressed=false]').nth(1).click();w();g.screenshot(path='/tmp/dev3.png');chk('mine',len(st()['mine'].split(','))==MN+1,st()['mine'])
    # My effects as a filter, the menorah has the same list and order
    g.select_option('#gs','mine');w();L=st()['mine'].split(',');N=lambda:g.evaluate("[...document.querySelectorAll('#all .fx small')].length");chk('the filter shows the list of the menorah',N()==len(L),N());g.click('#edit');g.click('[data-mv="0,1"]');w();chk('new order on the menorah',st()['mine'].split(',')==[L[1],L[0]]+L[2:],st()['mine']);g.click('[data-mv="1,-1"]');w();chk('and back',st()['mine'].split(',')==L);do('POST mine=18,1,2');w();chk('another phone changed the list',N()==3 and '3' in g.inner_text('#mh'),N());do('POST mine='+','.join(L));w();g.click('#edit');g.select_option('#gs','all');w()
    # color wheel live
    g.locator('#pals [data-use]').nth(0).click();w();n=len(posts)
    if g.locator('#lv button').count()==0:g.locator('#pals [data-use]').nth(1).click();w()
    g.locator('#lv button').first.click();g.wait_for_timeout(300);bx=g.locator('#wh').bounding_box();g.mouse.move(bx['x']+30,bx['y']+90);g.mouse.down()
    for i in range(20):g.mouse.move(bx['x']+30+i*5,bx['y']+90);g.wait_for_timeout(30)
    g.mouse.up();w();chk('wheel live',len(posts)>n+2,len(posts)-n,st()['c']);g.click('#px');w();chk('wheel kept',T('pos')=='Two colors',T('pos'));g.locator('#pals [data-use]').nth(1).click();w();do('PRESS 20');w();do('PRESS 22');w();q=st();tile=lambda:g.locator('#pals .sm i').first.evaluate('e=>e.style.background');k=tile();chk('colors from the remote show on Two colors',T('pos')=='Two colors' and q['c'].count(',')==1 and 'rgb(%d, %d, %d)'%tuple(bytes.fromhex(q['c'][:6])) in k,q['c'],k[:60]);g.locator('#pals [data-use]').nth(1).click();w();chk('the tile keeps them',tile()==k);g.locator('#pals [data-use]').first.click();w();chk('and brings them back',st()['c']==q['c'],st()['c'])
    # demo, then remote ends it
    was=st();do('PRESS 20');w();was=st();dm=lambda:st()['dm'];g.click('#all [data-run=demo]');w(1500);chk('demo runs on the menorah',dm()==1 and g.is_visible('#dst') and T('pos').startswith(f'Demo 1 of {FXN}') and 'on' in g.locator('#all [data-id=demo]').get_attribute('class'),dm(),T('now'),T('pos'))
    a=st();do('PRESS 20');w();q=st();chk('remote color ends it, the effect stays',q['dm']==0 and q['fx']==a['fx'] and not g.is_visible('#dst'),T('now'),T('pos'))
    do('POST fx=%d'%was['fx']);do('POST c=%s&sm=%d'%(was['c'],was['sm']));w();g.click('#all [data-run=demo]');w();g.click('#dst');w(1000);q=st();chk('stop brings back the effect and the theme',[q[k] for k in('dm','fx','c','sm')]==[0,was['fx'],was['c'],was['sm']],q['fx'],q['c'])
    g.click('#all [data-run=demo]');w();a=st();g.locator('#pals [data-use]').nth(3).click();w(1000);q=st();chk('a theme ends it, the effect stays',q['dm']==0 and q['fx']==a['fx'] and q['c']!=was['c'],q['fx'],q['c'],T('pos'))
    do('POST c=%s&sm=%d'%(was['c'],was['sm']));w();g.click('#all [data-run=demo]');w();a=st();g.locator('#all [data-run=%s]'%('rise' if a['fx']!=18 else 'comets')).click();w(1000);q=st();chk('another effect ends it, the theme comes back',q['dm']==0 and q['fx'] in(18,35) and q['c']==was['c'],q['fx'],q['c'])
    g.click('#all [data-run=demo]');w();x=st()['fx'];g.locator(f'#all [data-id]:not([data-id=demo]).on').count();i=g.evaluate("document.querySelector('#now').textContent");g.locator('#all .fx',has_text=i).first.locator('.run').click();w(1000);q=st();chk('picking the effect that is on also ends it',q['dm']==0 and q['fx']==x and q['c']==was['c'],q['fx'],x,q['c'])
    # favorites
    m=st()['mine'];names=lambda:g.evaluate("document.querySelector('#now').textContent");do('POST mine=18,136,35&fx=60');w(1000);c0=st()['c'];g.click('#all [data-run=favs]');w(1500);q=st();chk('favorites start',q['dm']>0 and q['df']==1 and q['fx']==18 and q['c']==c0 and T('pos').startswith('Favorites 1 of 2') and 'on' in g.locator('#all [data-id=favs]').get_attribute('class').split(),q['fx'],T('pos'));g.screenshot(path='/tmp/dev_fav.png')
    g.locator('#pals [data-use]').nth(3).click();w(1000);q=st();chk('a theme does not end it',q['df']==1 and q['dm']>0 and q['c']!=c0,T('pos'));c1=q['c'];n=len(posts);w(2000);chk('quiet during favorites',len(posts)==n,posts[n:])
    do('PASS 40');w(1500);q=st();chk('the next one',q['fx']==35 and T('pos').startswith('Favorites 2 of 2'),q['fx'],T('pos'));g.click('#all [data-run=demo]');w(1500);q=st();chk('favorites to demo',q['dm']>0 and q['df']==0 and T('pos').startswith('Demo'),T('pos'));g.click('#all [data-run=favs]');w(1500);q=st();chk('and back, own colors',q['df']==1 and q['c']==c1,q['c'],c1)
    g.click('#dst');w(1000);q=st();chk('favorites stop',q['dm']==0 and q['df']==0 and q['fx']==60 and q['c']==c1,q['fx']);chk('no star on Favorites itself',g.locator('#all [data-star=favs]').count()==0);do('POST mine=%s&fx=%d&c=%s&sm=%d'%(m,was['fx'],was['c'],was['sm']));w(1000)
    m=st()['mine'];g.click('#all [data-star=demo]');w();chk('demo in My effects',st()['mine']==m+',136',st()['mine']);do('POST fx=18');w();do('PRESS 18');w(1000);q=st();chk('S3 on the remote reaches it',q['dm']==1 and T('pos').startswith('Demo'),T('pos'));do('PRESS 19');w(1000);q=st();chk('S4 goes on from it',q['dm']==0 and q['fx']==18 and q['c']==was['c'],q['fx'])
    do('PRESS 18');w();do('PRESS 2');w();chk('off keeps the demo for later',st()['on']==0 and dm()>0);do('PRESS 1');w();chk('on again',st()['on']==1 and dm()>0);do('POST dm=0&mine=%s'%m);w(1000);chk('the end',dm()==0 and not g.is_visible('#dst'))
    # two phones
    c2=ctx();g2=new(c2);g.click('#k4');w();chk('two phones',g2.inner_text('#g4')==g.inner_text('#g4'),g2.inner_text('#now'),g.inner_text('#now'))
    n=len(posts);w(2500);chk('quiet',len(posts)==n)
    # connection lost and back
    down=True;w(4500);chk('lost','Lost' in T('pos'),T('pos'));do('PRESS 19');down=False;w(1500);chk('back','Lost' not in T('pos'),T('pos'))
    # the log on the board: real presses, once each, newest on top
    g.goto('http://127.0.0.1:8099/');w();g.click('#gear');g.click('#ao');g.fill('#fi','250836044');g.click('#fc button');w(300);vis=lambda k,*q:(ap(g,k),all(g.is_visible(x) for x in q))[1]
    chk('board shows the tools',vis('cal','#cn1','#st','#cal','#vis') and vis('size','#co','#fp','#fts') and vis('pins','#pl') and not g.is_visible('#bds') and vis('fw','#hb'));ap(g,'cal');print('  card:',g.inner_text('#cn1').replace(chr(10),' | '));ap(g,'fw');g.click('#lf [data-k=remote]');g.click('#lx')
    from pathlib import Path;codes=[1,2,1,3,8,9,16,17,18,19,20,21,22,77]
    for q in codes:do(f'PRESS {q}');w(120)
    w();L=g.inner_text('#lg').split(chr(10));print('  '+chr(10).join(L).replace(chr(10),chr(10)+'  '));got=[int(m) for m in re.findall(r'code (\d+)',chr(10).join(L))]
    chk('every press once, newest on top',got==codes[::-1],got);chk('names the remote',all('remote 040506' in x for x in L if 'code' in x))
    g.click('#lf [data-k=all]');g.screenshot(path='/tmp/dev_log.png');w(1500);chk('no repeats',len(re.findall('code ',g.inner_text('#lg')))==14)
    # count LEDs on the real strip
    do('PRESS 1');lit=lambda:[int(v) for v in do('LIT 0').split()];full=lit()[0];S0=st()
    ap(g,'cal');g.click('#cn1');w(500);print('  top:',lit(),g.inner_text('#nh'));chk('top, 1 lit',lit()[2]==1 and g.input_value('#ni')=='1')
    g.locator('#np [data-s="8"]').click();w(300);chk('night 1 after its bulb',lit()[1:]==[1,1],lit())
    for _ in range(3):g.click('[data-n="50"]')
    w(400);chk('counts past the estimate',lit()[1:]==[1,151],lit());g.screenshot(path='/tmp/dev_count.png')
    do('PRESS 19');do('PRESS 2');w(5000);chk('stays on, presses wait',lit()[2]==151,len(counts))
    g.click('#na');w(1500);g.click('#na');w(300);chk('keep adding reaches the strip',lit()[2]==int(g.input_value('#ni')),lit(),g.input_value('#ni'))
    g.click('#ng');w(400);print('  saved:',g.inner_text('#ne'));down=True;w(5500);chk('count lost','Lost' in T('pos'),T('pos'));down=False;w(2500);chk('count back','lit' in T('pos'),T('pos'))
    g.click('#nx');w(700);chk('done: back to normal',lit()[0]==full+163-110 and st()['fx']==S0['fx'] and st()['on']==1,lit())
    L=g.inner_text('#lg');chk('presses during count are in the log','S4, next effect · code 19' in L and 'OFF, off · code 2 ' in L)
    ap(g,'cal');g.click('#cn1');w(300);g.evaluate('location.href="about:blank"');w(300);chk('page closed, still counting',lit()[0]>full)
    # measuring the current, on the real lines
    g.goto('http://127.0.0.1:8099/');w();g.click('#gear');g.click('#ao');g.fill('#fi','250836044');g.click('#fc button');w(300);col=lambda:do('COLORS 0');posts.clear()
    chk('10 lines, first 4 on the usual outputs',do('LINES 0').split()[0].startswith('5:') and [x.split(':')[2] for x in do('LINES 0').split()]==['0']*4+['1']*6,do('LINES 0'))
    ap(g,'cur');chk('no power meter: it says so','No power meter' in g.inner_text('#cu1') and not g.is_visible('#cu2') and g.inner_text('#st').startswith('1. Measure'),g.inner_text('#cu1'))
    ap(g,'cal');g.click('#st');w(600);a=col();chk('it lights one by one, right to left',st()['cl'] and g.is_disabled('#st') and 'Measuring' in T('now',g),st()['cl'],T('pos',g))
    seen=set();alone=[]
    for _ in range(60):
        q=st()['cl']
        if not q:break
        a=col();seen.add(q);lit1=[k for k,x in enumerate(a.split(']')[:10]) if len(x)>1]
        if q=='2:8':chk('night 1 red, the rest dark',lit1==[0] and 'FF0000*' in a.split(']')[0] and '00FF00' not in a,a)
        if 'FFFFFF*1 ' in a:alone.append(lit1) # the clock runs with every request, so the step may be over by now
        w(60)
    chk('one bulb at a time',sum(len(x)==1 for x in alone)>1,alone);chk('all steps',len(seen)>10 and max(seen)[0]=='4',len(seen));w(700);chk('over, nothing changed',posts==['measure=1'] and st()['fx']==S0['fx'] and g.is_enabled('#st'),posts)
    do('CHIP 1000');do('PASS 3');w(900);ap(g,'cur');chk('a meter, no table yet','There is no measurement' in g.inner_text('#cu1'),g.inner_text('#cu1'));ap(g,'cal');g.click('#st');w(500);do('PASS 12');w(1400);ap(g,'cur');chk('the table shows',g.is_visible('#cu2') and g.locator('#cu2 tr').count()==11 and '3400 mA' in g.inner_text('#cu2') and 'Crossed' not in g.inner_text('#cu2') and g.inner_text('#cu1').startswith('Normal'),g.inner_text('#cu1'),g.inner_text('#cu2').replace(chr(10),' '))
    g.locator('#cu3').evaluate("e=>e.closest('details').open=true");tu=st()['tu'].split(',');chk('the numbers',g.locator('[data-tu]').count()==len(tu)==25 and [g.input_value('[data-tu="%d"]'%k) for k in range(25)]==tu and g.is_disabled('#cu4'),tu)
    g.fill('[data-tu="8"]','80');g.press('[data-tu="8"]','Tab');w(800);chk('a new number arrives',st()['tu'].split(',')[8]=='80');g.fill('[data-tu="1"]','20');g.press('[data-tu="1"]','Tab');w(600);chk('an impossible one is refused',st()['tu'].split(',')[1]=='100' and g.input_value('[data-tu="1"]')=='100');g.locator('#cu1').evaluate("e=>e.closest('.card').scrollIntoView()");w(200);g.locator('.card:has(#cu1)').screenshot(path='/tmp/dev_current.png');g.click('#cu4');w(800);chk('factory numbers',st()['tu'].split(',')[8]=='60')
    # what is wrong: the menorah says which and how bad, the page has the words
    say={'v':None};n=0
    def odd(r):
        if r.request.method!='GET' or say['v'] is None:return r.continue_()
        q=r.fetch();r.fulfill(response=q,body=re.sub(r'"ac":\d+,"li":-?\d+,"pr":-?\d+','"ac":%d,"li":2100,"pr":2400'%n,re.sub(r'"es":"[^"]*"','"es":"%s"'%say['v'],q.text())))
    g.route('**/menorah',odd);say['v']='202.1.0.512';w(900);a=g.inner_text('#cu1');say['v']='202.1.0.2';w(900);b2=g.inner_text('#cu1');say['v']='204.1.0.0';w(900);chk('a branch is gone','the shamash' in a and '2.10 A' in a and 'night 7' in b2 and 'not one missing' in g.inner_text('#cu1'),a,b2,g.inner_text('#cu1'));say['v']='202.1.0.68';w(900);chk('two are gone','More than one' in g.inner_text('#cu1') and 'Night 7' not in g.inner_text('#cu1') and 'Night 3' in g.inner_text('#cu1'),g.inner_text('#cu1'))
    for v,t in(('201.3.0.512','is damaged, unplug it: the shamash'),('203.2.0.64','The bulb of branch 3 from the right'),('103.3.0.0','the power was cut'),('102.3.0.0','Short circuit'),('101.3.0.0','The voltage is wrong'),('106.3.0.0','change the MOSFET')):
        n+=1;say['v']=v;w(900);chk('the text: '+t,t in g.inner_text('#cu1') and g.is_visible('#cu5')==v.startswith('102'),g.inner_text('#cu1'));w(1100);chk('and as a pop-up',g.is_visible('#po') and g.inner_text('#poc')=='Code E'+v[:3] and t in g.inner_text('#pox'),g.inner_text('#po'));g.keyboard.press('Escape');w(300);chk('closed stays closed',not g.is_visible('#po'))
    n+=1;say['v']='102.3.0.0,203.2.1.64';w(1900);m=len(posts);chk('a new one shows again',g.is_visible('#po'));g.click('#por [data-k="0"]');w(600);chk('start again',posts[m:]==['restart=1'],posts[m:]);w(1200);chk('one that was seen already does not show',not g.is_visible('#po'))
    say['v']=None;g.unroute('**/menorah');do('CHIP 0');w(1500);chk('gone when it is over',not g.is_visible('#po'))
    # Got it: saved on the menorah, so no phone shows it again
    tell[0]=True;c6=ctx();g6=new(c6);chk('missing parts: not right away',not g6.is_visible('#po'));g6.wait_for_timeout(8000);chk('missing parts',g6.is_visible('#po') and g6.inner_text('#poc')=='Code E301',g6.inner_text('#po'));g6.screenshot(path='/tmp/dev_pop.png');g6.click('#por [data-k="0"]');g6.wait_for_timeout(1500);chk('the next one',g6.inner_text('#poc')=='Code E302' and '301.2.1.0' in st()['es'],st()['es']);g6.click('#por [data-k="0"]');g6.wait_for_timeout(1500);c6.close();c6=ctx();g6=new(c6);g6.wait_for_timeout(8000);chk('another phone does not see them either',not g6.is_visible('#po') and st()['es']=='301.2.1.0,302.2.1.0,304.1.0.0',st()['es']);c6.close();tell[0]=False
    # the self-check, the alarm and Troubleshooting. tell = what the made-up menorah says instead
    say2={};RES={'ok':1,'at':0,'ver':'t','auto':0,'n':3,'rows':[[8,66,0,66,66],[7,55,49,49,49],[2,0,0,33,33]],'dead':[[8,5,7],[8,9,4],[7,20,7]]}
    def odd2(r):
        if r.request.method!='GET':return r.continue_()
        q=json.loads(r.fetch().text());q.update(say2);r.fulfill(json=q)
    c7=ctx();c7.route('**/menorah',odd2);c7.route('**/check',lambda r:r.fulfill(json=RES));g7=new(c7);W7=lambda ms=900:g7.wait_for_timeout(ms)
    say2.update(mv=12000,es='');g7.click('#gear');g7.click('#ao');g7.fill('#fi','250836044');g7.click('#fc button');W7(300);ap(g7,'cal');W7();chk('self-check: ready, no result yet',g7.is_enabled('#fk3') and not g7.is_visible('#fk4') and not g7.is_visible('#fk5') and not g7.is_visible('#fk6'));m=len(posts);g7.click('#fk3');W7(500);chk('it starts','check=1' in posts[m:],posts[m:])
    say2.update(fc=42,fa=0);W7();chk('progress',g7.is_visible('#fk4') and not g7.is_visible('#fk3') and '42%' in g7.inner_text('#fk1'),g7.inner_text('#fk1'));m=len(posts);g7.click('#fk4');W7(500);chk('cancel','check=0' in posts[m:],posts[m:]);say2.update(fa=1);W7();chk('at the first start nobody can stop it',not g7.is_visible('#fk4') and 'first start' in g7.inner_text('#fk1'),g7.inner_text('#fk1'))
    say2.update(fc=-1,fa=0,fn=77,es='206.2.0.5');W7(2600);x=g7.inner_text('#po');chk('dead LEDs pop up',g7.is_visible('#po') and 'E206' in x and '9 (blue)' in x and '20' in x,x);g7.screenshot(path='/tmp/h_dead.png');m=len(posts);g7.click('#por [data-k="0"]');W7(500);chk('got it','seen=206' in posts[m:],posts[m:]);say2.update(es='206.2.1.5');W7()
    g7.locator('#fk5 summary').click();x=g7.inner_text('#fk5');chk('the result',g7.is_visible('#fk6') and '55 / 49' in x and '9 (blue)' in x,x);g7.locator('.card:has(#fk1)').screenshot(path='/tmp/h_check.png');m=len(posts);g7.click('#fk6');W7(500);chk('use the lengths','check=2' in posts[m:],posts[m:])
    g7.locator('#advp .bk').click();W7(300);g7.locator('#advp .bk').click();W7(300);m=len(posts);g7.click('#va2');W7();chk('the alarm is on',st()['va']==1 and any('va=1' in q for q in posts[m:]),posts[m:]);g7.click('#va2');W7();chk('and off',st()['va']==0)
    do('POST lr=1&bri=1');say2.update(es='207.1.0.4');W7(2600);chk('plugged in while on','assemble the menorah unplugged' in g7.inner_text('#po'),g7.inner_text('#po'));g7.keyboard.press('Escape');W7(400);g7.click('#hlo');W7();x=g7.inner_text('#helpp');chk('troubleshooting',g7.is_visible('#helpp') and 'assemble the menorah unplugged' in x and 'The remotes are locked' in x and 'brightness is 20%' in x,x.replace(chr(10),' | '));g7.screenshot(path='/tmp/h_help.png',full_page=True)
    g7.locator('#hq .row:has-text("remotes") button').click();W7(1500);chk('unlock from there',st()['lr']==0 and 'remotes are locked' not in g7.inner_text('#hq'),g7.inner_text('#hq'))
    with g7.expect_download() as d:g7.click('#hs1')
    f=json.load(open(d.value.path()));chk('the support file',f['setup']['size']=='10 ft' and f['check']['n']==3 and len(f['log'])>5 and f['calibration'] and 'wn' not in f['status'] and 'wa' not in f['status'] and 'Abcd-1234' not in json.dumps(f) and 'Shop' not in json.dumps(f),list(f),len(json.dumps(f)))
    g7.click('#hr2');W7(300);chk('hard reset asks first',g7.is_visible('#hd'));g7.click('#hx');g7.locator('#helpp .bk').click();W7(300);chk('back to Settings',g7.is_visible('#setp') and not g7.is_visible('#helpp'));g7.click('#ao');W7(300);(g7.fill('#fi','250836044'),g7.click('#fc button'),W7(300)) if g7.is_visible('#fi') else 0;ap(g7,'cal');say2.update(mv=-1);W7();chk('no meter: no self-check',g7.is_disabled('#fk3') and 'power meter' in g7.inner_text('#fk1'));do('POST bri=5');c7.close()
    # line up
    ap(g,'cal');g.click('#cal');w(300);g.locator('#kp [data-s="8"]').click();w(300);a=col();chk('level line, night 1 yellow',a.startswith('[3C2A00*') and 'FFC800' in a.split(']')[0] and all('FFFFFF' in x and '3C2A00' not in x for x in a.split(']')[1:8]),a)
    for _ in range(3):g.click('#kc1');g.click('#ku1')
    g.click('#kf');w(300);n8=int(g.inner_text('#kn'));a=col();m=sum(int(v) for v in re.findall(r'\*(\d+)',a.split(']')[0]));chk('longer right away',m==n8,m,n8);g.screenshot(path='/tmp/dev_cal.png');g.click('#kg');w(900)
    print('  cal',st()['cal']);chk('calibration kept on the menorah',re.search(r'8:3:-?\d+:1:',st()['cal']) and int(do('LINES 0').split()[0].split(':')[1])==n8+1,do('LINES 0'))
    # the sensor test: made-up readings, a bar on every page while it is on
    ap(g,'sens');w(4500);chk('graphs',g.locator('#grs canvas').count()==3 and 'Voltage' in g.inner_text('#grs'),g.inner_text('#grs'));g.fill('#sxu','777');m=len(posts);g.click('#sxg');w(1500);chk('sensor test on',any(q.startswith('fake=1') and 'fu=777' in q for q in posts[m:]) and st()['uv']==777 and st()['fk']>0 and g.is_visible('#sxb') and g.is_visible('#sxh'),posts[m:])
    g.click('#sxx');w(1500);chk('and off from the bar',posts[-1]=='fake=0' and st()['fk']==-1 and not g.is_visible('#sxb'),posts[-1:]);g.fill('#sxu','')
    # the visual check: runs by itself on the menorah, only to look at
    ap(g,'cal');m=len(posts);g.click('#vis');w(900);chk('visual check starts on the menorah','visual=1' in posts[m:] and st()['vc']>=0 and g.is_visible('#vis1') and g.is_disabled('#vis') and T('now')=='Visual check',posts[m:],T('vis1'))
    g.click('#vis2');w(900);chk('and stops',posts[-1]=='visual=0' and st()['vc']==-1 and not g.is_visible('#vis1') and g.is_enabled('#vis'),posts[-2:])
    # technical settings
    ap(g,'size');val=lambda k:g.input_value(f'[data-t="{k}"]');L0=do('LINES 0').split();chk('preset is shown',[val(k) for k in('H','W','angle','tip','stem','foot','top','density','per','limit')]==['120','92','39.5','105','110.7','5','12','60','1','5000'] and st()['sh']=='120,92,39.5,105,110.7,5,12,60,1',st()['sh'])
    bad=lambda k,v:(g.fill(f'[data-t="{k}"]',v),g.is_visible('#te') and g.is_disabled('#tg') and T('te'))[1]
    print('  refused:',[bad(*q) or 'NOT REFUSED' for q in[('H','20'),('H','abc')]],[(g.click('#tu'),bad(*q) or 'NOT REFUSED')[1] for q in[('angle','5'),('tip','130'),('foot','70'),('top','60'),('density','300'),('per','1.5'),('limit','50'),('limit','')]]);g.click('#tu');chk('undo changes',val('limit')=='5000' and g.is_disabled('#tg') and not g.is_visible('#te'))
    for q in ['20,92,39.5,105,110.7,5,12,60,1','120,92,39.5,105,110.7,5,12,60','nan,92,39.5,105,110.7,5,12,60,1','120,92,39.5,105,110.7,5,12,300,1']:do('POST sh='+q)
    chk('the menorah refuses the same',st()['sh']=='120,92,39.5,105,110.7,5,12,60,1' and do('LINES 0').split()==L0)
    for k,v in [('H','96'),('W','80'),('tip','84'),('stem','88'),('top','0'),('density','30'),('skip','1'),('limit','3000')]:g.fill(f'[data-t="{k}"]',v)
    g.select_option('[data-t="white"]','2');g.locator('[data-b="4"]').click() if 0 else None;g.click('#tg');w(1200);q=st();n=[int(x.split(':')[1]) for x in do('LINES 0').split()]
    shown=[int(x) for x in re.findall(r'(\d+)(?: ✓)?(?=\n|$)',g.inner_text('#fp')) ];chk('new shape is saved',q['sh']=='96,80,39.5,84,88,5,0,30,1' and (q['wh'],q['sp'],q['mx'])==(2,1,3000),q['sh'],q['wh'],q['sp'],q['mx']);chk('one-piece stem: 9 lines',len(n)==9,n)
    chk('counted part keeps its LEDs, the page shows the same counts',n[0]==n8+1 and [g.evaluate(f'lenOfTest({i})') for i in(8,7,6,5,3,2,1,0,4)]==[v-1 for v in n],n) if g.evaluate('typeof lenOfTest')=='function' else chk('counted part keeps its LEDs',n[0]==n8+1,n[0],n8,g.inner_text('#fp').replace(chr(10),' '))
    g.locator('#tl [data-b="7"]').click();g.click('#tg');w(1000);n2=[int(x.split(':')[1]) for x in do('LINES 0').split()];chk('night 2 without a bulb: one LED less on its line',n2[1]==n[1]-1 and n2[0]==n[0] and re.search(r'7:0:0:0:0:1',st()['cal']),st()['cal']);g.screenshot(path='/tmp/dev_tech.png',full_page=True)
    g.click('#tp');w(1200);q=st();chk('back to preset',q['sh']=='120,92,39.5,105,110.7,5,12,60,1' and q['cal']=='' and (q['wh'],q['sp'],q['mx'])==(0,0,5000) and [x.split(':')[1] for x in do('LINES 0').split()]==['111','84','56','29','29','56','84','111','143','19'],do('LINES 0'))
    g.click('#un');w(1200);chk('undo brings the shape back',st()['sh']=='96,80,39.5,84,88,5,0,30,1' and '7:0:0:0:0:1' in st()['cal'],st()['cal']);do('POST sh=120,92,39.5,105,110.7,5,12,60,1&cal=8:3:'+str(n8-110)+':1:1&sp=0&wh=0&mx=5000');w(1200)
    # color order, pins, size, reset
    g.select_option('#co','1');w(900);chk('color order on every line',all(x.endswith(':1') for x in do('LINES 0').split()))
    g.select_option('#sk','1');w(900);chk('strip type',st()['st']==1 and g.inner_text('#sh1').startswith('12V'),g.inner_text('#sh1'))
    ap(g,'fw')
    with g.expect_download() as d:g.click('#advp [data-book]')
    d.value.save_as('/tmp/log.txt');q=open('/tmp/log.txt').read();chk('the log downloads',d.value.suggested_filename.startswith('menorah-log-20') and '==== START' in q and '\n' in q and 'page          ' in q and 'Abcd-1234' not in q and 'Shop' not in q,q[-600:]);w(300);g.locator('#advp .card').nth(1).screenshot(path='/tmp/logcard.png')
    with g.expect_download() as d:g.click('#ex')
    d.value.save_as('/tmp/setup.json');q=json.load(open('/tmp/setup.json'));a=st();print(d.value.suggested_filename,q);chk('setup file is what the menorah has',all(str(q['settings'][k])==str(a[k]) for k in q['settings']) and len(q['settings'])==9 and len(q['leds'])>8,[(k,q['settings'][k],a[k]) for k in q['settings']])
    ap(g,'pins');g.select_option('[data-p="0"]','6');g.click('#pg');w(900);L9=do('LINES 0').split();chk('two pins swapped',L9[0].startswith('6:') and L9[1].startswith('5:') and st()['pins'].startswith('6,5,7'),L9);g.screenshot(path='/tmp/dev_pins.png',full_page=True)
    c4=ctx();g4=new(c4);g4.click('#gear');g4.click('#ao');g4.fill('#fi','250836044');g4.click('#fc button');w(300);ap(g4,'pins');chk('another phone sees it',g4.input_value('[data-p="0"]')=='6' and g4.input_value('#co')=='1' and g4.inner_text('#fp')==g.inner_text('#fp'),g4.inner_text('#fp').replace(chr(10),' '))
    g4.select_option('[data-p="9"]','20') if g4.locator('[data-p="9"] option[value="20"]').count() else None
    ap(g,'size');chk('size switch decides the size',g.is_disabled('#fts [data-ft="6"]') and g.is_visible('#fsw') and g.input_value('[data-p="19"]')=='14');g.locator('#advp').screenshot(path='/tmp/adv.png');ap(g,'pins');g.select_option('[data-p="19"]','');g.click('#pg');w(1200);ap(g,'size');chk('switch not used: the page decides',not g.is_disabled('#fts [data-ft="6"]') and not g.is_visible('#fsw'))
    g.locator('#fts [data-ft="6"]').click();w(1200);chk('6 ft: 9 lines',len(do('LINES 0').split())==9 and st()['cal']=='' and st()['ft']==6 and 'Top' not in g4.inner_text('#fp'),do('LINES 0'))
    g.click('#un');w(1200);chk('undo brings size and calibration back',len(do('LINES 0').split())==10 and '8:3:' in st()['cal'],st()['cal'])
    n=len(posts);w(1500);chk('quiet after setup',len(posts)==n,posts[n:])
    ap(g,'fw');g.click('#hb');g.click('#hg');w(1200);q=st();chk('hard reset',q['cal']=='' and q['pins'].startswith('5,6,7') and q['co']==1 and q['st']==1 and q['night']==1 and q['fx']==18 and T('now',g)=='Rise to the flames' and g.input_value('[data-p="0"]')=='5',q)
    full=lit()[0];ap(g,'cal');g.click('#cn1');w(300);g.evaluate('location.href="about:blank"');w(300)
    for _ in range(105):do('LIT 0')
    chk('stops by itself',lit()[0]==full,lit(),full);g.goto('http://127.0.0.1:8099/');do('WIRE 30');w();g.click('#gear');g.click('#ao');g.fill('#fi','250836044');g.click('#fc button');w(300);ap(g,'cal');g.click('#cn1');w(500);print('  bench:',g.inner_text('#nh'));chk('bench starts at LED 1',lit()[1:]==[0,1],lit());g.click('#nx');w(500)
    print('errors',errs)
