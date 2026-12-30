# Pictures for the settings window: every style as a lens, every look as a card. Drawn in grey, tinted by the current theme.
import os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];os.chdir(ROOT/'windows');os.makedirs('out',exist_ok=True)
import base64,io,json
from PIL import Image
from playwright.sync_api import sync_playwright
K=['iris','dial','chip','gal','hole'];out={}
def web(im,q=78): b=io.BytesIO();im.save(b,'WEBP',quality=q,method=6);return 'data:image/webp;base64,'+base64.b64encode(b.getvalue()).decode()
with sync_playwright() as p:
    b=p.chromium.launch(args=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']);g=b.new_page(viewport={'width':1600,'height':900});g.add_init_script('window.VIGIL_MANUAL=true');g.goto((ROOT/'wallpaper/index.html').as_uri())
    def shot(js,x=0,y=0,n=170):
        d=g.evaluate("""([js,x,y,n])=>{const V=Vigil;eval(js);for(let i=0;i<n;i++){V.look(x,y);V.update(1/60);}let k=0;while(V.E.open<V.E.openBase*.985&&k++<120){V.look(x,y);V.update(1/60);}for(let i=0;i<4;i++){V.draw();}return document.getElementById('c').toDataURL('image/png')}""",[js,x,y,n])
        return Image.open(io.BytesIO(base64.b64decode(d.split(',')[1]))).convert('RGB')
    base="V.set('theme',5);V.set('gfx',4);V.set('density',330);V.set('squint',false);V.set('light',0);V.set('noise',0);V.set('dust',0);V.set('lashes',false);"
    # a wide-open eye, so the lens shows the whole iris
    for f,k in enumerate(K):
        for v in range(4):
            im=shot(base+f"V.set('{k}_style',{v});V.form({f});V.E.openBase=1.6;",0,0); im=im.crop((800-214,500-214,800+214,500+214)).resize((200,200),Image.LANCZOS); out[f's{f}{v}']=web(im)
    for q in range(5):
        im=shot(base+f"V.set('iris_style',0);V.set('iris_pupil',{q});V.form(0);",0,0); im=im.crop((800-120,500-120,800+120,500+120)).resize((112,112),Image.LANCZOS); out[f'p{q}']=web(im)
    g.reload(); g.wait_for_timeout(200)
    for l in range(11):
        im=shot(f"V.set('theme',5);V.set('gfx',3);V.set('dust',0);V.set('look',{l});V.form(0);",.62,.35); im=im.crop((730,300,1090,525)).resize((288,180),Image.LANCZOS)
        if l in(8,9,10): im=shot(f"V.set('theme',3);V.set('gfx',3);V.set('dust',0);V.set('look',{l});V.form(0);",.62,.35).crop((730,300,1090,525)).resize((288,180),Image.LANCZOS)
        out[f'l{l}']=web(im,80)
    g.reload(); g.wait_for_timeout(200)
    for w in range(8): # living worlds, in their own colours
        d=g.evaluate("""w=>{const V=Vigil;V.set('gfx',4);V.set('theme',0);V.pickWorld(w);V.set('density',400);V.set('world_size',110);const q=V.spine,mid=()=>q.reduce((s,n)=>s+n.x/16,0),there=[()=>V.E.open>.95,()=>q[0].x>.5&&Math.abs(mid())<.2&&Math.abs(q[0].y)<.5,()=>Math.abs(q[0].x+.5)<.25&&Math.abs(q[0].y)<.35,,,,,()=>Math.abs(q[0].x+.1)<.25&&Math.abs(q[0].y)<.3][w];for(let i=0;i<420||there&&!there()&&i<9000;i++)V.update(1/60);for(let i=0;i<4;i++)V.draw();return document.getElementById('c').toDataURL('image/png')}""",w)
        out[f'w{w}']=web(Image.open(io.BytesIO(base64.b64decode(d.split(',')[1]))).convert('RGB').crop((102,0,1498,900)).resize((288,186),Image.LANCZOS),82)
    b.close()
json.dump(out,open('assets/thumbs.json','w'));print(len(out),sum(map(len,out.values()))//1024,'KB')
W=Image.new('RGB',(4*200+300,5*200+390),(20,20,20))
for f in range(5):
    for v in range(4): W.paste(Image.open(io.BytesIO(base64.b64decode(out[f's{f}{v}'].split(',')[1]))),(v*200,f*200))
for i in range(5): W.paste(Image.open(io.BytesIO(base64.b64decode(out[f'l{i+5}'].split(',')[1]))),(806,i*190))
for i in range(8): W.paste(Image.open(io.BytesIO(base64.b64decode(out[f'w{i}'].split(',')[1]))),(i%4*275,1005+i//4*190))
W.save('out/thumbs.png')
