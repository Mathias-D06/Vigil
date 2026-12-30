# Regression tests for the December bug pass: web page and wallpaper engine
import os
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];os.chdir(ROOT);os.makedirs('out',exist_ok=True)
import json,base64,re
from playwright.sync_api import sync_playwright
A=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader'];bad=[]
ENGINE=os.environ.get('VIGIL_ENGINE','wallpaper/index.html')
def check(n,ok,x=''):print('ok  ' if ok else 'FAIL',n,x);ok or bad.append(n)
with sync_playwright() as p:
    b=p.chromium.launch(args=A);err=[]
    for name in ('web/index.html','android/assets/index.html'):
        m=b.new_page(viewport={'width':420,'height':820});m.on('pageerror',lambda e:err.append(str(e)));m.goto((ROOT/name).as_uri());m.wait_for_timeout(700);J=m.evaluate
        m.get_by_text('Customise').click();m.get_by_role('button',name='Look',exact=True).click();m.wait_for_timeout(300);t=J('[Vigil.S.theme,Vigil.S.scale]')
        m.locator('#own_chars').click();m.keyboard.type('test sets 12345');m.wait_for_timeout(700);check(name+' typing leaves the eye alone',J('[Vigil.S.theme,Vigil.S.scale]')==t and J('Vigil.E.form')==0,J('[Vigil.S.theme,Vigil.E.form,Vigil.S.own_chars]'))
        code='VIGIL-'+base64.urlsafe_b64encode(json.dumps({'density':0,'scale':0,'theme':99,'look':3,'form':42,'gal_arms':1e9,'own_chars':'x'}).encode()).decode()
        J("c=>Vigil.set('code',c)",code);m.wait_for_timeout(900);s=J('[Vigil.S.density,Vigil.S.scale,Vigil.S.theme,Vigil.S.form,Vigil.S.gal_arms]');check(name+' hostile code held in range',s==[120,50,6,5,6] or (s[0]>=100 and s[1]>=40 and s[3]<=5),s)
        lw_code='VIGIL-'+base64.urlsafe_b64encode(json.dumps({'bg_style':99,'cursor_fx':-2,'companion':1.6}).encode()).decode()
        J("c=>Vigil.set('code',c)",lw_code);m.wait_for_timeout(200);lw=J('[Vigil.S.bg_style,Vigil.S.cursor_fx,Vigil.S.companion]');check(name+' Living Worlds code clamped and rounded',lw==[4,0,2],lw)
        # presets and codes must reach every control on the open page, not only the settings behind it
        m=b.new_page(viewport={'width':420,'height':820});m.on('pageerror',lambda e:err.append(str(e)));m.goto((ROOT/name).as_uri());m.wait_for_timeout(700);J=m.evaluate;V=lambda i:J("i=>{const e=document.getElementById(i);return [e.type=='checkbox'?e.checked:e.value,e.type=='range'?e.labels[0].lastChild.textContent:'']}",i)
        m.get_by_text('Customise').click();m.get_by_role('button',name='Graphics',exact=True).click();m.wait_for_timeout(300);m.locator('button[data-k=gfx][data-i="1"]').click();m.wait_for_timeout(300);l=J('Vigil.LEVELS[1]');v=[V('gfx_scale'),V('gfx_cols'),V('gfx_fx')]
        check(name+' a Graphics preset moves the controls',abs(int(v[0][0])-l['gfx_scale'])<5 and v[0][1]==str(l['gfx_scale']) and v[1:]==[[str(l['gfx_cols'])]*2,[False,'']],v) # the slider moves in steps of 5, Low is 67
        m.get_by_role('button',name='Eye',exact=True).click();m.wait_for_timeout(300)
        for c in ('#3366FF','0.2 0.4 1'):
            J("()=>Vigil.set('scale',100)");m.locator('#code').fill('VIGIL-'+base64.urlsafe_b64encode(json.dumps({'scale':150,'lashes':False,'cust_a':c}).encode()).decode());m.wait_for_timeout(300);v=[V('scale'),V('lashes'),V('cust_a')]
            check(name+f' a code with the colour {c} moves the controls',v==[['150','150'],[False,''],['#3366ff','']],v)
    new=re.findall(r'Object\.(?:hasOwn|fromEntries)\b|\.flatMap\(|\bcatch\s*\{|\?\?|\{\.\.\.|\.aria[A-Z]|\bariaLabel:',open('android/assets/index.html',encoding='utf-8').read());check('the phone page sticks to what an Android 8 WebView knows',not new,new)
    e=open('wallpaper/index.html',encoding='utf-8').read();sh=''.join(re.findall(r'<script id="\w+" type="x-shader">.*?</script>',e,re.S))
    back=[x for x in re.findall(r'\bsmoothstep\((-?[\d.]+),(-?[\d.]+),',sh) if float(x[0])>=float(x[1])];check('shaders: every smoothstep has its smaller edge first',not back,back);check('shaders: no squares by pow(), no character picked by a float mod()',',2.)' not in ''.join(re.findall(r'\bpow\([^;]*?,2\.\)',sh)).replace('pow(abs(f.y)/max(fr,.001),2.)','') and 'mod(cell' not in sh)
    # a display that slows from 165 to 60 Hz is not a slow graphics card
    m=b.new_page(viewport={'width':320,'height':180});m.on('pageerror',lambda e:err.append(str(e)));m.add_init_script("window.q=[];window.requestAnimationFrame=f=>{q.push(f);return 1}");m.goto((ROOT/'wallpaper/index.html').as_uri())
    r=m.evaluate("""()=>{let t=0;const A=Vigil.auto,run=(ms,n)=>{for(let i=0;i<n;i++){Vigil.look(1,1);t+=ms;const l=q;q=[];l.forEach(f=>f(t));}return [A.level,+A.disp.toFixed(1)]};Vigil.set('gfx',0);const fast=run(1000/165,600),slow=run(1000/60,500);Vigil.set('fps',7);const reset=A.disp;const struggling=(run(25,200),run(25,1),A.level<3);const da=WebGL2RenderingContext.prototype.drawArrays;WebGL2RenderingContext.prototype.drawArrays=()=>{};let from2;try{Vigil.set('gfx',0);run(1000/120,600);A.level=A.top=2;A.hold=1000;A.good=A.bad=A.slow=0;from2=run(1000/60,4000);}finally{WebGL2RenderingContext.prototype.drawArrays=da;}return {fast,slow,reset,struggling,from2}}""")
    check('Auto follows a display that slows down, and still helps a slow graphics card',r=={'fast':[3,6.1],'slow':[3,16.7],'reset':0,'struggling':True,'from2':[4,16.7]},r)
    m=b.new_page(viewport={'width':420,'height':820});m.on('pageerror',lambda e:err.append(str(e)));m.goto((ROOT/'web/index.html').as_uri());m.wait_for_timeout(700);J=m.evaluate
    m.get_by_text('Customise').click();m.get_by_role('button',name='Graphics',exact=True).click();m.wait_for_timeout(300);m.locator('#gfx_shape').uncheck();check('turning shape matching off switches to Custom',J('[Vigil.S.gfx,Vigil.S.gfx_shape]')==[5,False],J('[Vigil.S.gfx,Vigil.S.gfx_shape]'))
    m.get_by_role('button',name='Eye',exact=True).click();m.wait_for_timeout(300);m.locator('#code').fill('VIGIL-'+base64.urlsafe_b64encode(json.dumps({'look':3}).encode()).decode());m.wait_for_timeout(300);check('a look inside a code becomes plain settings',J('[Vigil.S.look,Vigil.S.chars,Vigil.S.density]')==[0,6,260],J('[Vigil.S.look,Vigil.S.chars,Vigil.S.density]'))
    q=b.new_page(viewport={'width':320,'height':180});q.add_init_script('window.VIGIL_MANUAL=1');q.goto((ROOT/'wallpaper/index.html').as_uri());J=q.evaluate
    r=J("""()=>{Vigil.set('dial_on',false);Vigil.set('chip_on',false);let seen=false;for(let k=0;k<30;k++){for(let i=0;i<400;i++){if(i==100||i==112||i==124)Vigil.tap(100,90);Vigil.update(1/60);if(Vigil.E.form==1||Vigil.E.form==2)seen=true;}}return seen}""");check('storm skips eyes that are switched off',not r)
    r=J("()=>{for(let i=0;i<9000*60;i++)Vigil.update(1/60);return [Vigil.E.ph,Vigil.E.gt]}");check('phase stays small',max(r)<3800,r)
    r=J("()=>{Vigil.E.gt=3599.5;let was=3599.5;for(let i=0;i<1200;i++){Vigil.update(1/60);if(Vigil.E.gt<was)return [Vigil.E.open,+(was+1/60-Vigil.E.gt).toFixed(3)];was=Vigil.E.gt;}}");check('the clock goes back exactly an hour, behind a closed lid',r==[0,3600],r)
    q.on('pageerror',lambda e:err.append(str(e)))
    r=J("""()=>{for(let b=0;b<5;b++)for(let f=0;f<5;f++)for(let c=0;c<4;c++){Vigil.set('bg_style',b);Vigil.set('cursor_fx',f);Vigil.set('companion',c);Vigil.point(100+f*20,60+c*10);if(f==1||f==2||f==3||c==1)Vigil.tap(160,90);Vigil.update(1/30);Vigil.draw();}return true;}""");check('cycling all Living Worlds backgrounds, cursor fx and companions works without error',r)
    # 0 = the same picture, 1 = as different as two unrelated moments
    SHOT="""()=>{Vigil.draw();const c=document.querySelector('canvas'),k=document.createElement('canvas');k.width=80;k.height=45;const x=k.getContext('2d');x.drawImage(c,0,0,80,45);return [...x.getImageData(0,0,80,45).data].filter((v,i)=>i%4!=3)}"""
    q.close();q=b.new_page(viewport={'width':640,'height':360});q.on('pageerror',lambda e:err.append(str(e)));q.add_init_script('window.VIGIL_MANUAL=1');q.goto((ROOT/ENGINE).as_uri());J=q.evaluate
    apart=lambda a,b:sum(abs(x-y) for x,y in zip(a,b))/len(a)
    J("()=>{for(const [k,v] of Object.entries({noise:100,dust:0,flicker:0,light:100,companion:0,cursor_fx:3}))Vigil.set(k,v);for(let i=0;i<60;i++)Vigil.update(1/60)}")
    at=lambda t:(J("t=>{Vigil.E.gt=t}",t),J(SHOT))[1]
    for i,n in ((1,'code'),(2,'web'),(3,'waves'),(4,'waterfall')):
        J("i=>Vigil.set('bg_style',i)",i);one,hour,other=at(2.05),at(3602.05),at(1300.05);r=apart(one,hour)/max(apart(one,other),1e-6);check(f'the {n} background joins up when the clock goes back an hour',r<.15,round(r,2))
    # Gravity and Parting have to move the characters themselves on the Rain and Code backgrounds. Their glow only adds light, so in the scene pass a place can only get darker if something moved
    SCENE="""()=>{const g=document.querySelector('canvas').getContext('webgl2'),d=g.drawArrays;let out=null;g.drawArrays=function(...a){d.apply(g,a);if(out)return;const v=g.getParameter(g.VIEWPORT),hf=g.getParameter(g.IMPLEMENTATION_COLOR_READ_TYPE)!==g.UNSIGNED_BYTE,b=hf?new Float32Array(v[2]*v[3]*4):new Uint8Array(v[2]*v[3]*4);g.readPixels(0,0,v[2],v[3],g.RGBA,hf?g.FLOAT:g.UNSIGNED_BYTE,b);out=[...b].filter((x,i)=>i%4===1).map(x=>hf?x:x/255);};Vigil.draw();delete g.drawArrays;return out}"""
    J("()=>{Vigil.point(110,60);for(let i=0;i<90;i++)Vigil.update(1/60)}")
    for i,n in ((0,'rain'),(1,'code')):
        J("i=>{Vigil.set('bg_style',i);Vigil.S.cursor_fx=9;Vigil.E.gt=2.05;Vigil.S.noise=0}",i);bare=J(SCENE);J("()=>{Vigil.S.noise=100}");still=J(SCENE);much=sum(x-y for x,y in zip(still,bare)) # 9 is no effect at all
        for f,w in ((2,'gravity'),(4,'parting')):
            J("f=>{Vigil.S.cursor_fx=f}",f);r=sum(max(0,x-y) for x,y in zip(still,J(SCENE)))/much;check(f'{w} bends the {n} background',r>.05,round(r,3))
    check('no page errors',not err,err);b.close()
print(len(bad),'failed');raise SystemExit(bool(bad))
