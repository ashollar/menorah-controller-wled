import pathlib
PAGE=(pathlib.Path(__file__).resolve().parents[2]/'usermods/menorah/homepage.html').as_uri()
from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    b=p.chromium.launch();errs=[]
    for w,h in[(390,844),(360,640),(1200,850)]:
        g=b.new_context(viewport={'width':w,'height':h}).new_page();g.on('pageerror',lambda e:errs.append(str(e)));g.goto(PAGE);g.wait_for_timeout(500)
        q=lambda n:g.screenshot(path=f'/tmp/s_{w}_{n}.png')
        ov=lambda:g.evaluate('document.documentElement.scrollWidth-innerWidth')
        q('home');g.click('#k5');g.click('#k4');g.click('#k1');g.locator('#so').scroll_into_view_if_needed();y=g.evaluate('scrollY');q('nav');g.click('#so');g.wait_for_timeout(300);q('set');o1=ov()
        g.locator('#ao').scroll_into_view_if_needed();g.click('#ao');assert not g.is_visible('#lg');g.fill('#fi','250836044');g.click('#fc button');g.wait_for_timeout(300);q('adv');o2=ov()
        g.click('#lf [data-k=remote]');print(w,'log:',g.inner_text('#lg').replace('\n',' | '));g.click('#lf [data-k=all]');print(g.inner_text('#lg').replace('\n',' | '))
        g.locator('#st').scroll_into_view_if_needed();q('tools');g.click('#st');g.wait_for_timeout(1500);print(g.inner_text('#pos'),'/',g.inner_text('#st').replace('\n',' '));g.wait_for_timeout(4500);assert g.is_enabled('#st')
        g.click('#cn1');g.wait_for_timeout(200);q('cnt0');g.click('[data-n="10"]');g.click('[data-n="1"]');print('n',g.input_value('#ni'),g.inner_text('#pos'))
        g.click('#na');g.wait_for_timeout(1000);g.click('#na');n=g.input_value('#ni');g.wait_for_timeout(400);print('auto',n,n==g.input_value('#ni'));g.fill('#ni','18');g.wait_for_timeout(200);q('cnt1');g.click('#ng');print(g.inner_text('#ne'),'|',g.inner_text('#np').replace('\n',' '))
        g.fill('#ni','60');g.keyboard.press('Enter');g.wait_for_timeout(200);q('cnt2');print('dlg overflow',g.evaluate("(d=>d.scrollWidth-d.clientWidth)(document.querySelector('#nd'))"));g.click('#ng');g.click('#nx');print('len',g.inner_text('#fp').replace('\n',' '))
        g.click('#cal');g.wait_for_timeout(200);q('cal');print(g.inner_text('#pos'),g.inner_text('#kn'));g.click('#kc1');print(g.inner_text('#kn'));g.click('#kx')
        g.go_back();g.wait_for_timeout(200);a=g.is_visible('#setp');g.locator('#setp .bk').click();g.wait_for_timeout(300);print('back',a,g.is_visible('#home'),y,g.evaluate('scrollY'),'overflow',o1,o2)
        g.evaluate('scrollTo(0,0)');g.click('#gear');g.wait_for_timeout(200);print('gear',g.is_visible('#setp'),g.is_visible('#gear'));g.go_back();g.go_forward();g.wait_for_timeout(200);print('fwd',g.is_visible('#setp'))
        g.reload();g.wait_for_timeout(300);print('reload home',g.is_visible('#home'));
    print('errors',errs)
