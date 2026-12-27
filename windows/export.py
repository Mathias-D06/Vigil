# Copies the shared engine's shaders and tables into the app, so every version draws the same eye
import os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];os.chdir(ROOT/'windows');os.makedirs('out',exist_ok=True)
import json,re
from playwright.sync_api import sync_playwright
s=open('../wallpaper/index.html').read()
for n in('scene','cells','bloom','compose'): open(f'assets/{n}.glsl','w').write(re.search(r'<script id="%s"[^>]*>(.*?)</script>'%n,s,re.S).group(1).strip()+'\n')
with sync_playwright() as p:
    b=p.chromium.launch(args=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']);g=b.new_page();g.goto((ROOT/'wallpaper/index.html').as_uri())
    t=json.loads(g.evaluate("JSON.stringify({lim:Vigil.LIM,def:Vigil.DEF,looks:Vigil.LOOKS,levels:Vigil.LEVELS,fps:Vigil.FPS,sets:Vigil.SETS,keys:Vigil.KEY,themes:Vigil.THEMES})"));b.close()
json.dump(t,open('assets/tables.json','w'),ensure_ascii=False)
