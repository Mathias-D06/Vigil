# Builds the Lively and Wallpaper Engine files, the web page and out/Vigil.zip from wallpaper/index.html, web/panel.html and schema.json
import json,zipfile,os,re
os.chdir(os.path.dirname(os.path.abspath(__file__)));os.makedirs('out',exist_ok=True)
ALL=json.load(open('schema.json',encoding='utf-8'));SC=[g for g in ALL if g[0]!='Phone'];OWN=['Same as main theme']+SC[0][1][2][3]
liv,we,n={},{},0
def add(k,d): 
    global n
    d.update(order=100+n,index=n);we[k]=d;n+=1
for gi,(g,items) in enumerate(SC):
    liv[f'h{gi}']=dict(type='label',value=g.upper()); add(f'g{gi}',dict(type='group',text=g,value=''))
    for k,t,ty,o,v in items:
        if ty in('dd','theme'):
            o=o or OWN; liv[k]=dict(type='dropdown',value=v,text=t,items=o)
            add(k,dict(type='combo',text=t,value=str(v),options=[dict(label=x,value=str(i)) for i,x in enumerate(o)]))
        elif ty=='sl':
            liv[k]=dict(type='slider',value=v,text=t,min=o[0],max=o[1],step=o[2]); add(k,dict(type='slider',text=t,value=v,min=o[0],max=o[1],step=o[2],fraction=False))
        elif ty=='tx': liv[k]=dict(type='textbox',value=v,text=t); add(k,dict(type='textinput',text=t,value=v))
        elif ty=='col':
            liv[k]=dict(type='color',value=v,text=t); add(k,dict(type='color',text=t,value=' '.join('%.3f'%(int(v[i:i+2],16)/255) for i in(1,3,5))))
        else: liv[k]=dict(type='checkbox',value=v,text=t); add(k,dict(type='bool',text=t,value=v))
    add(f'e{gi}',dict(type='groupend',text='',value=''))
w=lambda f,d:open('wallpaper/'+f,'w',encoding='utf-8',newline='\n').write(json.dumps(d,indent=2) if not isinstance(d,str) else d)
desc='An interactive ASCII eye with five forms, 20 styles and 10 looks, and seven living worlds that react to you. Everything can be customised.'
w('LivelyProperties.json',liv)
w('LivelyInfo.json',dict(AppVersion='2.0.0.0',Title='Vigil',Thumbnail='preview.jpg',Preview='preview.jpg',Desc=desc,Author='',License='',Contact='',Type=1,FileName='index.html',Arguments='',IsAbsolutePath=False))
w('project.json',dict(file='index.html',general=dict(properties=we),preview='preview.jpg',tags=['Abstract'],title='Vigil',type='web',visibility='private',description=desc))
LK=dict(ALL)['Look'][0][3];looks=', '.join(LK[1:6])+',\n'+', '.join(LK[6:])
styles='\n'.join(f'{g:<15}'+', '.join(i[0][3]) for g,i in [x for x in SC if x[1][0][0].endswith('_style')])
w('README.txt',f'''VIGIL - interactive ASCII eye wallpaper

LIVELY WALLPAPER (free, Microsoft Store)
1. Remove any older Vigil from your library.
2. Drag Vigil.zip into the Lively window (don't unzip it), then click it.
3. If it ignores your mouse, turn on mouse input in Lively's wallpaper settings.
4. Right-click it and pick Customise to change anything below.

WALLPAPER ENGINE (Steam)
1. Unzip into its own folder.
2. Drag project.json onto the Wallpaper Engine editor, then save.
3. Settings are in the right sidebar, one section per form.
   For more than 60 fps, raise Wallpaper Engine's own limit too (Performance tab).

BROWSER OR OBS
Open index.html, or add it as a local file in an OBS Browser Source.
Keys: 1-5 form, S next style, T next theme.

FORMS AND STYLES
{styles}

Each form also has its own controls and can have its own colours.
"What a click does" can step through forms, through styles, or pick at random.
Untick "Include when clicking through" to skip a form.
Changing a form's setting makes the eye show that form.

LOOKS
{looks}
Pick a ready-made look, or choose "Use the settings below" and set the characters,
finish, contrast, shimmer and cursor light yourself. If you change one of those
while a look is on, your change wins until the wallpaper restarts.

LIVING WORLDS
Emerald Dragon, Crimson Web, Gravity Nebula, Storm Beacon, Parting Falls,
Dandelion Field and Night Scorpion are full scenes that react to the cursor and to
clicks. The eye steps aside for them: tick "Show the eye in living worlds" to keep it.
Change any part of a world with the settings under it. The background, companion,
cursor effect, colour theme and look come from the world again when the wallpaper
restarts; colours, size, speed, detail and the eye keep your choice.
Background      Rain, Code, Web, Lighthouse, Waterfall, Galaxy, Dandelions, Desert
Companion       None, Dragon, Spider, Fireflies, Scorpion
Cursor effect   Glow, Lightning, Gravity, Wind, Parting

GRAPHICS
Auto watches your frame rate and picks Low, Medium, High or Ultra by itself.
"Match display" runs at your monitor's refresh rate (120, 144, 165 Hz and so on).
"Drop to 30 fps when left alone" saves power after 20 seconds without the mouse.

CONFIGURATOR
Open "Vigil Configurator.html" in a browser to design your eye with a live preview.
Press Copy code, then paste it into "Settings code" at the bottom of Lively's
Customise menu or Wallpaper Engine's sidebar. The same codes work on the phone app.

MOUSE
Move closer          the pupil tightens
Hover over the eye   it squints and speeds up
Top-right corner     it looks up and blinks
3 quick clicks       glitch storm
''')
P=open('web/panel.html',encoding='utf-8').read().replace('/*SCHEMA*/',json.dumps(ALL)).replace('/*THUMBS*/',open('windows/assets/thumbs.json',encoding='utf-8').read()) # the same pictures as the Windows settings window
s=open('wallpaper/index.html',encoding='utf-8').read()
open('android/assets/index.html','w',encoding='utf-8',newline='\n').write(s.replace('</body>',P)) # the phone app shows the same page
s=s.replace('<title>Vigil</title>','<title>Vigil</title>\n<meta name="claude:search" content="Vigil, an interactive ASCII art eye drawn in WebGL as a live wallpaper demo. The eye follows the cursor or finger, blinks, squints and changes between five forms on tap: iris, clock dial, circuit, galaxy and event horizon. A Customise panel gives each form four styles, its own sliders and its own colours, and a Look tab switches between ASCII, braille, halftone, CRT, glass and blueprint rendering. Seven living worlds fill the screen: a dragon, a spider on its web, a galaxy, a lighthouse in a storm, a waterfall, dandelions and a scorpion. Dark background.">')
s=s.replace('</body>',P)
os.makedirs('web',exist_ok=True);open('web/index.html','w',encoding='utf-8',newline='\n').write(s)
open('wallpaper/Vigil Configurator.html','w',encoding='utf-8',newline='\n').write(s)
with zipfile.ZipFile('out/Vigil.zip','w',zipfile.ZIP_DEFLATED) as z:
    for f in sorted(os.listdir('wallpaper')):z.write('wallpaper/'+f,f)
