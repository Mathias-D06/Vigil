# Builds assets/ui.html, the settings window, from ui.src.html and the shared engine
import base64,json,os,re
os.chdir(os.path.dirname(os.path.abspath(__file__)))
b=lambda p:base64.b64encode(open(p,'rb').read()).decode()
s=open('ui.src.html').read();e=open('../wallpaper/index.html').read()
fonts=f"""@font-face{{font-family:"Atkinson Hyperlegible Next";font-weight:200 800;src:url(data:font/woff2;base64,{b('../fonts/atkinson-hyperlegible-next-latin-wght-normal.woff2')})}}
@font-face{{font-family:"Optician Sans";src:url(data:font/woff2;base64,{b('../fonts/optician-sans-latin-400-normal.woff2')})}}"""
eng=''.join(re.findall(r'<script id="\w+" type="x-shader">.*?</script>\n?',e,re.S))+'<div id="err" style="display:none;position:fixed;inset:0;z-index:99;place-items:center;text-align:center;padding:40px;background:#0b1012;color:#e8f0ef;font:17px/1.5 Segoe UI,sans-serif">The settings window needs your graphics card, and it is not available right now.<br>Close this window and open Vigil again. If it keeps happening, update your graphics driver.</div>\n'+re.findall(r'<script>\n\{.*?</script>',e,re.S)[-1]
eng=eng.replace("form(i){doBlink(i);}","form(i){doBlink(i);},pendingForm(){return pending>=0?pending:E.form;}")
n=eng.count('Math.min(W*.385,H*.62)');assert n==1,n
eng=eng.replace('Math.min(W*.385,H*.62)','(window.vigilFit?window.vigilFit(W):Math.min(W*.385,H*.62))')
import re
keys = re.compile(r"addEventListener\('keydown',e=>\{if\(e\.ctrlKey.*")
assert len(keys.findall(eng))==1
eng=keys.sub('',eng)   # the engine's own shortcuts would fire while you type in the settings window
n=eng.count('location.reload()');assert n==1,n
eng=eng.replace('location.reload()','vigilLost()')   # this page came from a string, so only the app can load it again
assert 'pendingForm' in eng
s=s.replace('/*FONTS*/',fonts).replace('<!--ENGINE-->',eng).replace('/*SCHEMA*/',json.dumps(json.load(open('../schema.json')))).replace('/*THUMBS*/',open('assets/thumbs.json').read())
open('assets/ui.html','w').write(s);print(len(s)//1024,'KB (limit 2048)')
