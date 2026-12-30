# Copies the shared engine's shaders and tables into the app, so every version draws the same eye
import os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];os.chdir(ROOT/'windows');os.makedirs('out',exist_ok=True)
import json,re
from playwright.sync_api import sync_playwright
s=open('../wallpaper/index.html',encoding='utf-8').read()
for n in('scene','cells','bloom','compose'): 
    for d in('assets','../android/assets'): open(f'{d}/{n}.glsl','w',encoding='utf-8',newline='\n').write(re.search(r'<script id="%s"[^>]*>(.*?)</script>'%n,s,re.S).group(1).strip()+'\n')
with sync_playwright() as p:
    b=p.chromium.launch(args=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']);
    for d in('assets','../android/assets'):
        g=b.new_page();g.add_init_script('window.VigilApp=%d'%d.startswith('..'));g.goto((ROOT/'wallpaper/index.html').as_uri()) # phones have lighter quality levels
        t=json.loads(g.evaluate("JSON.stringify({lim:Vigil.LIM,def:Vigil.DEF,looks:Vigil.LOOKS,levels:Vigil.LEVELS,fps:Vigil.FPS,sets:Vigil.SETS,keys:Vigil.KEY,themes:Vigil.THEMES,heads:Vigil.HEADS,walk:Vigil.WALK})"));json.dump(t,open(f'{d}/tables.json','w',encoding='utf-8',newline='\n'),ensure_ascii=False)
    b.close()
