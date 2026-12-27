import os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];os.chdir(ROOT);os.makedirs('out',exist_ok=True)
import json
from playwright.sync_api import sync_playwright
A=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']
with sync_playwright() as p:
    b=p.chromium.launch(args=A);err=[]
    # loop pacing with a fake clock: 165 Hz display
    pg=b.new_page(viewport={'width':320,'height':180});pg.on('pageerror',lambda e:err.append(str(e)))
    pg.add_init_script("window.q=[];window.requestAnimationFrame=f=>{q.push(f);return 1}")
    pg.goto((ROOT/'wallpaper/index.html').as_uri())
    print(pg.evaluate("""()=>{const out={};let t=0;const tick=ms=>{t+=ms;const l=q;q=[];l.forEach(f=>f(t));};tick(1);
      let n=0;const od=Vigil.E;
      const run=(hz,fps,sec=3)=>{Vigil.set('fps',Vigil.FPS.indexOf(fps));let c=0,p=od.t;for(let i=0;i<hz*sec;i++){Vigil.look(1,1);const a=od.t;tick(1000/hz);if(od.t!==a)c++;}return Math.round(c/sec);};
      for(const [hz,f] of [[165,30],[165,60],[165,120],[165,144],[165,165],[165,0],[60,120],[120,90]])out[hz+'Hz cap '+(f||'none')]=run(hz,f);
      // auto quality: a display that can only manage 40 fps on High
      Vigil.set('fps',7);Vigil.set('gfx',0);const lv=[];for(let k=0;k<10;k++){for(let i=0;i<60;i++){Vigil.look(1,1);tick(Vigil.auto.level>=3?25:8);}lv.push(Vigil.auto.level);}
      out.autoSlow=lv;Vigil.set('gfx',0);const up=[];for(let k=0;k<10;k++){for(let i=0;i<480;i++){Vigil.look(1,1);tick(6);}up.push(Vigil.auto.level);}out.autoFast=up;
      return out;}"""))
    pg=b.new_page(viewport={'width':1280,'height':720});pg.on('pageerror',lambda e:err.append(str(e)))
    pg.goto((ROOT/'wallpaper/index.html').as_uri());pg.wait_for_timeout(500)
    for g in (1,2,3,4):
        pg.evaluate(f"Vigil.set('gfx',{g});Vigil.set('gfx_stats',true)");pg.wait_for_timeout(1800);print(pg.evaluate("[...document.querySelectorAll('div')].map(d=>d.textContent).pop()"));pg.screenshot(path=f'out/q{g}.png')
    # code round trip into a fresh page, at startup, with old sliders arriving after it
    code=pg.evaluate("(()=>{Vigil.set('theme',4);Vigil.set('gal_style',2);Vigil.set('chars',5);Vigil.set('own_chars','héllo 眼 ');Vigil.set('cust_a','#123456');return Vigil.encode()})()");print(len(code),code[:40])
    n=b.new_page(viewport={'width':640,'height':360});n.goto((ROOT/'wallpaper/index.html').as_uri())
    print(n.evaluate("c=>{livelyPropertyListener('code',c);livelyPropertyListener('theme',1);livelyPropertyListener('gfx',2);return [Vigil.S.theme,Vigil.S.gal_style,Vigil.S.chars,Vigil.S.own_chars,Vigil.S.cust_a,Vigil.S.gfx]}",code))
    n.wait_for_timeout(4500);print('later edit wins',n.evaluate("(livelyPropertyListener('theme',1),Vigil.S.theme)"),'bad code',n.evaluate("Vigil.set('code','rubbish')"))
    # panel
    m=b.new_page(viewport={'width':390,'height':800},device_scale_factor=2);m.on('pageerror',lambda e:err.append(str(e)))
    m.goto((ROOT/'web/index.html').as_uri());m.wait_for_timeout(1000);m.get_by_text('Customise').click();m.wait_for_timeout(400)
    m.get_by_role('button',name='Graphics',exact=True).click();m.wait_for_timeout(400);m.get_by_role('button',name='Medium').first.click();m.locator('#gfx_scale').fill('70');m.wait_for_timeout(900)
    print('panel gfx',m.evaluate("[Vigil.S.gfx,Vigil.S.gfx_scale,Vigil.S.gfx_cols]"));m.screenshot(path='out/g1.png')
    m.get_by_role('button',name='Eye',exact=True).click();m.wait_for_timeout(400);m.locator('#code').fill(code);m.wait_for_timeout(500);print('panel code',m.evaluate("[Vigil.S.theme,Vigil.S.own_chars,Vigil.S.gfx]"))
    m.evaluate("Vigil.set('pos',20)");m.wait_for_timeout(500);m.screenshot(path='out/g2.png')
    print('errors',err);b.close()
