# Regression tests for the December bug pass: web page and wallpaper engine
import os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];os.chdir(ROOT);os.makedirs('out',exist_ok=True)
import json,base64
from playwright.sync_api import sync_playwright
A=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader'];bad=[]
def check(n,ok,x=''):print('ok  ' if ok else 'FAIL',n,x);ok or bad.append(n)
with sync_playwright() as p:
    b=p.chromium.launch(args=A);err=[]
    for name in ('web/index.html','android/assets/index.html'):
        m=b.new_page(viewport={'width':420,'height':820});m.on('pageerror',lambda e:err.append(str(e)));m.goto((ROOT/name).as_uri());m.wait_for_timeout(700);J=m.evaluate
        m.get_by_text('Customise').click();m.get_by_role('button',name='Look',exact=True).click();m.wait_for_timeout(300);t=J('[Vigil.S.theme,Vigil.S.scale]')
        m.locator('#own_chars').click();m.keyboard.type('test sets 12345');m.wait_for_timeout(700);check(name+' typing leaves the eye alone',J('[Vigil.S.theme,Vigil.S.scale]')==t and J('Vigil.E.form')==0,J('[Vigil.S.theme,Vigil.E.form,Vigil.S.own_chars]'))
        code='VIGIL-'+base64.urlsafe_b64encode(json.dumps({'density':0,'scale':0,'theme':99,'look':3,'form':42,'gal_arms':1e9,'own_chars':'x'}).encode()).decode()
        J("c=>Vigil.set('code',c)",code);m.wait_for_timeout(900);s=J('[Vigil.S.density,Vigil.S.scale,Vigil.S.theme,Vigil.S.form,Vigil.S.gal_arms]');check(name+' hostile code held in range',s==[120,50,6,5,6] or (s[0]>=100 and s[1]>=40 and s[3]<=5),s)
    m=b.new_page(viewport={'width':420,'height':820});m.on('pageerror',lambda e:err.append(str(e)));m.goto((ROOT/'web/index.html').as_uri());m.wait_for_timeout(700);J=m.evaluate
    m.get_by_text('Customise').click();m.get_by_role('button',name='Graphics',exact=True).click();m.wait_for_timeout(300);m.locator('#gfx_shape').uncheck();check('turning shape matching off switches to Custom',J('[Vigil.S.gfx,Vigil.S.gfx_shape]')==[5,False],J('[Vigil.S.gfx,Vigil.S.gfx_shape]'))
    m.get_by_role('button',name='Eye',exact=True).click();m.wait_for_timeout(300);m.locator('#code').fill('VIGIL-'+base64.urlsafe_b64encode(json.dumps({'look':3}).encode()).decode());m.wait_for_timeout(300);check('a look inside a code becomes plain settings',J('[Vigil.S.look,Vigil.S.chars,Vigil.S.density]')==[0,6,260],J('[Vigil.S.look,Vigil.S.chars,Vigil.S.density]'))
    q=b.new_page(viewport={'width':320,'height':180});q.add_init_script('window.VIGIL_MANUAL=1');q.goto((ROOT/'wallpaper/index.html').as_uri());J=q.evaluate
    r=J("""()=>{Vigil.set('dial_on',false);Vigil.set('chip_on',false);let seen=false;for(let k=0;k<30;k++){for(let i=0;i<400;i++){if(i==100||i==112||i==124)Vigil.tap(100,90);Vigil.update(1/60);if(Vigil.E.form==1||Vigil.E.form==2)seen=true;}}return seen}""");check('storm skips eyes that are switched off',not r)
    r=J("()=>{for(let i=0;i<9000*60;i++)Vigil.update(1/60);return [Vigil.E.ph,Vigil.E.gt]}");check('phase stays small',max(r)<3800,r)
    check('no page errors',not err,err);b.close()
print(len(bad),'failed')
