# Layer 1: the settings window in Chromium with a stand-in for the wallpaper process
import os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];os.chdir(ROOT/'windows');os.makedirs('out',exist_ok=True)
import json,sys
from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    b=p.chromium.launch(args=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']);err=[]
    g=b.new_page(viewport={'width':1240,'height':768});g.on('pageerror',lambda e:err.append(str(e)));g.on('console',lambda m:m.type=='error' and err.append(m.text))
    g.goto((ROOT/'windows/assets/ui.html').as_uri());g.wait_for_timeout(500)
    J=g.evaluate;host=lambda o:J('o=>fromHost(o)',o)
    scr=[dict(id='D1',x=0,y=0,w=3840,h=2160,hz=165,primary=True,on=True),dict(id='D2',x=3840,y=400,w=1920,h=1080,hz=60,primary=False,on=True)]
    host(dict(t='state',s={},screens=scr,start=False,paused=False))
    for i in range(90): host(dict(t='stats',fps=164.6-(i%7)*.8-(34 if 50<i<57 else 0),gpu=.84,cpu=.2,w=3840,h=2160,cols=320,rows=111,level=4,form=0,style=0,hz=165,name='AMD Radeon RX 9070 XT',why='',screens=2,active=2))
    last=lambda:J("(()=>{const s=sent.filter(x=>x.t==='save').pop();return s?s.s:null})()")
    B=lambda n,s='body':g.locator(s).get_by_role('button',name=n,exact=True)
    shot=lambda n,w=1300:(g.wait_for_timeout(w),g.screenshot(path=f'out/ui_{n}.png'))
    g.mouse.move(560,250);shot('eye',3200)
    B('Galaxy','#dock').click();g.wait_for_timeout(700);B('Ring','#side').click();g.wait_for_timeout(300);print('galaxy ring',last(),'told wallpaper',J("sent.filter(x=>x.t==='show').pop()"));g.mouse.move(640,700);shot('galaxy')
    B('Look','#nav').click();g.wait_for_timeout(300);B('Fine braille','.looks').click();g.mouse.move(1000,300);shot('look',1700);print('look',last())
    B('Colour','#nav').click();g.wait_for_timeout(300);B('Solar','.dyes').click();g.mouse.move(1000,250);shot('colour',1700)
    B('Behaviour','#nav').click();g.wait_for_timeout(500);s=g.locator('.sl[data-k=tracking]').bounding_box();g.mouse.move(s['x']+120,s['y']+20);g.mouse.down();g.mouse.move(s['x']+250,s['y']+20,steps=5);print('drag',last().get('tracking'));g.mouse.move(s['x']+s['width']+90,s['y']+20,steps=4);shot('drag',150);g.mouse.up();shot('beh',700);print('past the end',last().get('tracking'))
    B('Performance','#nav').click();shot('perf');B('Ultra','#side').click();g.wait_for_timeout(200);print('ultra',{k:v for k,v in last().items() if 'gfx' in k});B('Custom','#side').click();g.wait_for_timeout(300);print('custom sliders',g.locator('#gfx_scale').count())
    B('Desktop','#nav').click();shot('desk');g.get_by_role('button',name='Display 2, 1920 by 1080').click();g.wait_for_timeout(100);print('off',last().get('app'))
    g.get_by_role('switch',name='Start with Windows').click();print('start',J("sent.filter(x=>x.t==='start').pop()"));g.locator('#undo').click();g.wait_for_timeout(300);print('undo ->',last().get('app'))
    g.keyboard.press('Control+k');before=J('JSON.stringify([Vigil.S.theme,Vigil.wantStyle(3)])');g.keyboard.type('twist');print('typing leaves the eye alone',before==J('JSON.stringify([Vigil.S.theme,Vigil.wantStyle(3)])'));shot('find',500);g.keyboard.press('Enter');g.wait_for_timeout(900);print('find -> eye',J('Vigil.pendingForm()'),'visible',g.locator('.sl[data-k=gal_twist]').is_visible())
    B('Desktop','#nav').click();g.wait_for_timeout(300);B('Reset everything').click();g.wait_for_timeout(500);print('reset',last());B('Surprise me').click();g.wait_for_timeout(600);print('surprise',len(last()),'keys');shot('sup',1500)
    B('Pause').click();print('pause',J("sent.filter(x=>x.t==='pause').pop()"),g.locator('#status').inner_text())
    g.wait_for_timeout(1000);host(dict(t='state',s=dict(look=3,theme=2),screens=scr,start=False,paused=False));g.wait_for_timeout(300);B('Look','#nav').click();g.wait_for_timeout(400);g.locator('#density').fill('300');g.wait_for_timeout(300);print('tray surprise, then a slider:',last(),'(density must be 300 with no look left)')
    J("document.getElementById('c').dispatchEvent(new Event('webglcontextlost',{cancelable:true}))");g.wait_for_timeout(700);print('graphics reset asks the app to reload:',J("sent.some(x=>x.t==='reload')"))
    for w,h in ((900,620),(1920,1040)): g.set_viewport_size({'width':w,'height':h});B('Eye','#nav').click();shot(f'{w}',1500);print(w,'overflow',J('[document.documentElement.scrollWidth,document.documentElement.scrollHeight]'),'inspector overflow',J("document.getElementById('scroll').scrollWidth-document.getElementById('scroll').clientWidth"))
    print('unnamed controls',J("[...document.querySelectorAll('button,input')].filter(e=>!(e.ariaLabel||e.textContent.trim()||e.labels?.length||e.placeholder)).length"),'errors',err);b.close()
