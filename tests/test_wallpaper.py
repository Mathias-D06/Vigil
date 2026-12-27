import os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];os.chdir(ROOT);os.makedirs('out',exist_ok=True)
import json
from playwright.sync_api import sync_playwright
A=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']
liv=json.load(open('wallpaper/LivelyProperties.json'));we=json.load(open('wallpaper/project.json'))['general']['properties']
with sync_playwright() as p:
    b=p.chromium.launch(args=A);err=[]
    pg=b.new_page(viewport={'width':1280,'height':720}); pg.on('pageerror',lambda e:err.append(str(e)))
    pg.goto((ROOT/'wallpaper/index.html').as_uri())
    J=pg.evaluate; S0=J('JSON.stringify(Vigil.S)')
    for k,d in liv.items():
        if d['type']!='label': J('([k,v])=>livelyPropertyListener(k,v)',[k,d['value']])
    print('lively defaults unchanged',S0==J('JSON.stringify(Vigil.S)'),'missing',[k for k in json.loads(S0) if k not in liv])
    J('p=>wallpaperPropertyListener.applyUserProperties(p)',{k:{'value':d['value']} for k,d in we.items()})
    a,c=json.loads(S0),json.loads(J('JSON.stringify(Vigil.S)'));print('WE diffs',{k for k in a if a[k]!=c[k]},'missing',[k for k in a if k not in we])
    pg.wait_for_timeout(3500)
    f=lambda:(J('Vigil.E.form'),J('Vigil.E.v'))
    J("livelyPropertyListener('gal_style',2)");pg.wait_for_timeout(1500);print('edit galaxy style -> shows',f())
    J("livelyPropertyListener('dial_on',false)");J("livelyPropertyListener('form',0)")
    q=[]
    for i in range(5): pg.mouse.click(700,300);pg.wait_for_timeout(1500);q.append(f())
    print('dial skipped',q)
    J("livelyPropertyListener('click',1)");q=[]
    for i in range(5): pg.mouse.click(700,300);pg.wait_for_timeout(1500);q.append(f())
    print('style clicks',q)
    J("livelyPropertyListener('theme',6);livelyPropertyListener('cust_a','#3366FF')");print('custom',J('Vigil.THEMES[6].a'))
    J("wallpaperPropertyListener.applyUserProperties({cust_a:{value:'0.2 0.9 0.4'}})");print('custom WE',J('Vigil.THEMES[6].a'))
    m=b.new_page(viewport={'width':390,'height':800},device_scale_factor=2,has_touch=True); m.on('pageerror',lambda e:err.append(str(e)))
    m.goto((ROOT/'web/index.html').as_uri());m.wait_for_timeout(1500)
    m.get_by_text('Circuit').click();m.wait_for_timeout(900);m.get_by_text('Customise').click();m.wait_for_timeout(600);m.get_by_text('Radar').click()
    m.locator('#chip_detail').fill('150');m.get_by_role('button',name='Rose').click();m.wait_for_timeout(2500);m.screenshot(path='out/m1.png')
    m.get_by_role('button',name='Eye',exact=True).click();m.wait_for_timeout(900);m.screenshot(path='out/m2.png')
    m.get_by_text('Done').click();m.wait_for_timeout(500)
    for i in range(4): m.get_by_text('Surprise me').click();m.wait_for_timeout(1500);print(m.evaluate('[Vigil.E.form,Vigil.E.v]'))
    m.screenshot(path='out/m3.png');m.reload();m.wait_for_timeout(1500);print('kept',m.evaluate('Vigil.S.chip_style'))
    m.get_by_text('Customise').click();m.wait_for_timeout(500);m.get_by_role('button',name='Look',exact=True).click();m.wait_for_timeout(500)
    m.get_by_role('button',name='Print dots').click();m.wait_for_timeout(2500);m.screenshot(path='out/m4.png');print('look',m.evaluate('[Vigil.S.chars,Vigil.S.density,Vigil.S.look]'))
    m.locator('#own_chars').fill('HELLO ');m.wait_for_timeout(1500);print('own',m.evaluate('[Vigil.S.chars,Vigil.S.own_chars]'));m.screenshot(path='out/m5.png')
    pg.evaluate("livelyPropertyListener('look',3)");pg.wait_for_timeout(400);a1=pg.evaluate("[Vigil.R('chars'),Vigil.R('density')]");pg.evaluate("livelyPropertyListener('chars',8)");print('host look',a1,'then change',pg.evaluate("[Vigil.R('chars'),Vigil.R('density')]"))
    print('overflow',m.evaluate('document.documentElement.scrollWidth'),'errors',err);b.close()
