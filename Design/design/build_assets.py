from PIL import Image,ImageDraw,ImageFont,ImageFilter
import numpy as np, math,json,hashlib,zipfile
from pathlib import Path
out=Path('Ghost-Absence');out.mkdir(exist_ok=True)
S=1.5
def size(w,h): return round(S*w),round(S*h)
def blank(w,h):return Image.new('RGBA',size(w,h))
def rect(d,b,**kw):d.rounded_rectangle(tuple(round(i*S) for i in b),**kw)
def font(h):return ImageFont.truetype('C:/Windows/Fonts/segoeui.ttf',round(h*S))
def text(im,x,y,s,h=23,c='#d9dcde',spacing=0):
 d=ImageDraw.Draw(im);f=font(h);width=sum(f.getlength(k) for k in s)+spacing*S*(len(s)-1);x=x*S-width/2
 for k in s:
  d.text((x,y*S),k,font=f,anchor='lm',fill=c);x+=f.getlength(k)+spacing*S
def save(im,n):im.save(out/(n+'.png'))
rng=np.random.default_rng(42)
def metal(w,h,base):
 W,H=size(w,h);y,x=np.ogrid[:H,:W];v=base+5*(1-y/H)+2*np.sin(x/W*4+y/H)+rng.normal(0,1.9,(H,W))
 return Image.fromarray(np.uint8(np.clip(np.stack([v,v+1,v+2],axis=-1),0,255))).convert('RGBA')
def panel(im,x,y,w,h,base,r):
 tile=metal(w,h,base);mask=Image.new('L',tile.size);d=ImageDraw.Draw(mask);d.rounded_rectangle((0,0,tile.width-1,tile.height-1),radius=r*S,fill=255);tile.putalpha(mask)
 d=ImageDraw.Draw(tile)
 for j,c in enumerate(['#060707','#49494a','#222324']):
  d.rounded_rectangle((j,j,tile.width-1-j,tile.height-1-j),radius=r*S,outline=c)
 im.alpha_composite(tile,size(x,y))
im=metal(1536,960,12)
panel(im,1,1,1534,99,16,5);panel(im,13,126,555,773,18,22);panel(im,588,129,937,288,5,20)
cols=[588,830,1070,1304];ws=[232,231,220,220]
for y in [438,676]:
 for x,w in zip(cols,ws):panel(im,x,y,w,219,18,18)
for x in [36,545]:
 for y in [149,872]:
  d=ImageDraw.Draw(im)
  for r,c in [(8,'#080909'),(6,'#424346'),(4,'#161718')]:d.ellipse((S*(x-r),S*(y-r),S*(x+r),S*(y+r)),fill=c)
  d.line((S*(x-3),S*(y-3),S*(x+3),S*(y+3)),fill='#050505',width=2)
text(im,145,50,'D.A PRODUCTION',17,spacing=3);text(im,397,50,'GHOST.',30,spacing=5);text(im,565,50,'ABSENCE',29,'#898b8e',2)
text(im,886,16,'PRESET',13,spacing=2);text(im,762,161,'SPECTRAL MEMORY',16,spacing=4)
text(im,1240,162,'━  SOURCE',13,spacing=1);text(im,1413,162,'━  RESIDUAL (MEMORY)',12,'#9b9c9e',1)
save(im,'panel-clean');plate=im.copy()
def knob(w,kind):
 W,H=size(w,w);yy,xx=np.mgrid[:H,:W];x=(xx+.5-W/2)/(W/2);y=(yy+.5-H/2)/(H/2);r=np.hypot(x,y);a=np.arctan2(y,x)
 if kind=='cap':
  v=16+23*np.maximum(0,np.cos(2*a+1.6))**5+3*(1-r)+rng.normal(0,1,r.shape)+1.4*np.sin(r*W*2)
  v=np.where(r>.89,20+18*np.cos(a+1.8)+6*np.sin(a*W*1.6),v);v=np.where(r>.966,40+29*np.cos(a+1.9),v)
 else:v=10+16*np.maximum(0,np.cos(a+1.8))+4*np.sin(r*W*.5)
 return Image.fromarray(np.uint8(np.clip(np.stack([v,v+1,v+2,np.clip((1-r)*W,0,1)*255],axis=-1),0,255)))
for n,w in [('primary',392),('secondary',103)]:
 for k in ['cap','socket']:save(knob(w,k),n+'-'+k)
 p=blank(w,w);ImageDraw.Draw(p).line((p.width/2,p.height*.09,p.width/2,p.height*.27),fill='#e2e4e6',width=max(3,round(w*.012*S)));save(p,n+'-pointer')
def key(name,w,h,label,active=False):
 p=blank(w,h);panel(p,0,0,w,h,42 if active else 18,9 if name!='freeze' else 24)
 if name=='freeze':
  x=w-24 if active else 24;d=ImageDraw.Draw(p);d.ellipse(((x-16)*S,6*S,(x+16)*S,38*S),fill='#c9cbcd' if active else '#999b9d',outline='#e5e5e6')
  text(p,32 if active else w-36,h/2,'ON' if active else 'OFF',17)
 elif name in ['previous','next']:
  x=w/2;y=h/2;v=1 if name=='previous' else -1
  ImageDraw.Draw(p).line([(S*(x+5*v),S*(y-8)),(S*(x-4*v),S*y),(S*(x+5*v),S*(y+8))],fill='#dbdbdd',width=3)
 elif label:text(p,w/2,h/2,label,16,spacing=2)
 save(p,name+('-on' if active else '-off') if name in ['freeze','bypass'] else name)
for b in [False,True]:key('freeze',129,46,'',b);key('bypass',147,46,'BYPASS',b)
for n,w,t in [('previous',59,''),('next',59,''),('preset',306,''),('save',115,'SAVE')]:key(n,w,45,t)
mask=blank(927,274);ImageDraw.Draw(mask).rounded_rectangle((0,0,mask.width-1,mask.height-1),radius=15*S,fill='white');save(mask,'display-mask')
spec=[('ghost_density','GHOST DENSITY',291,490,392,40,63,0,100,'%'),('trail_length','TRAIL LENGTH',703,549,103,4,6.4,.2,20,' s'),('spectral_spread','SPECTRAL SPREAD',945,549,103,35,48,0,100,'%'),('blur','BLUR',1180,549,103,55,72,0,100,'%'),('tone','TONE',1414,549,103,-25,-25,-100,100,'%'),('pitch_drift','PITCH DRIFT',703,789,103,12,18,0,100,' cents'),('motion','MOTION',945,789,103,25,31,0,100,'%'),('mix','MIX',1414,789,103,30,78,0,100,'%')]
def paste(im,n,x,y,w=None,h=None,rot=0):
 p=Image.open(out/(n+'.png'))
 if w:p=p.resize(size(w,h),Image.Resampling.LANCZOS)
 if rot:p=p.rotate(-rot,resample=Image.Resampling.BICUBIC)
 im.alpha_composite(p,size(x,y))
layout=[]
def component(id,role,bounds,asset=None,**kw):
 item=dict(id=id,role=role,parameterId=None,rect=bounds,hitArea=bounds,zIndex=3,pivot=None,angleRange=None,sliderTravel=None,labelRect=None,valueRect=None,fontRole='control',colourRole='text',asset=asset,scalingMode='proportional',stateAssets={},interactive=True,animated=False)
 item.update(kw);layout.append(item)
def build(high):
 im=plate.copy()
 for n,x,w in [('previous',748,59),('preset',824,306),('next',1145,59),('save',1222,115),('bypass',1358,147)]:
  asset=n+('-on' if high else '-off') if n=='bypass' else n
  paste(im,asset,x,32);text(im,977,53,'PHANTOM MEMORY',18,spacing=2) if n=='preset' else None
  if not high:component(n,'button' if n!='preset' else 'selector',[x,32,w,45],asset+'.png',parameterId='bypass' if n=='bypass' else None,stateAssets={'off':'bypass-off.png','on':'bypass-on.png'} if n=='bypass' else {})
 # Illustrative logarithmic harmonic profiles, current trace in white, captured tails below it.
 d=ImageDraw.Draw(im);xs=np.linspace(0,1,920)
 for j in range(7 if high else 5,-1,-1):
  z=xs-.013*j
  amp=sum(a*np.exp(-((z-f)/w)**2) for f,a,w in [(.09,.49,.038),(.174,.94,.024),(.25,.68,.032),(.32,.33,.06),(.47,.15,.09),(.67,.06,.12)])
  amp=amp*(.74+.26*np.abs(np.sin(z*630)*np.cos(z*143))) * (.85**j)
  pts=[(round((592+x*923)*S),round((393-205*v)*S)) for x,v in zip(xs,amp)]
  shade=223 if j==0 else max(36,105-j*10);d.line(pts,fill=(shade,shade+1,shade+2),width=2 if j==0 else 1)
 for id,label,x,y,w,default,value,lo,hi,unit in spec:
  if high:value=hi
  f=(math.log(value/lo)/math.log(hi/lo) if id=='trail_length' else (value-lo)/(hi-lo));ang=-140+280*f;n='primary' if w>200 else 'secondary'
  r=w*(.59 if w>200 else .61);box=[int(q*S) for q in (x-r,y-r,x+r,y+r)];d.arc(box,130,410,fill='#424345',width=round((9 if w>200 else 4)*S));d.arc(box,130,130+280*f,fill='#e0e1e3',width=round((9 if w>200 else 4)*S))
  for k,scale in [('socket',1.04),('cap',1),('pointer',1)]:paste(im,n+'-'+k,x-w*scale/2,y-w*scale/2,w*scale,w*scale,ang if k=='pointer' else 0)
  ly=216 if w>200 else y-86;vy=739 if w>200 else y+82;text(im,x,ly,label,28 if w>200 else 19,spacing=4 if w>200 else 2);text(im,x,vy,f'{value:g}'+unit,44 if w>200 else 24)
  if not high:component(id,'rotary',[x-w/2,y-w/2,w,w],n+'-cap.png',parameterId=id,pivot=[x,y],angleRange=[-140,140],labelRect=[x-(240 if w>200 else 107),ly-18,480 if w>200 else 214,36],valueRect=[x-90,vy-21,180,42],minimum=lo,maximum=hi,default=default,unit=unit,curve='log' if id=='trail_length' else 'linear',animated=True)
 text(im,1180,703,'FREEZE',19,spacing=2);paste(im,'freeze-on' if high else 'freeze-off',1115,765)
 if not high:
  component('freeze','switch',[1115,765,129,46],'freeze-off.png',parameterId='freeze',stateAssets={'off':'freeze-off.png','on':'freeze-on.png'},labelRect=[1095,687,170,34])
  component('spectral_memory','display',[593,136,927,274],'display-mask.png',interactive=False,animated=True)
 save(im,'reference-extremes' if high else 'reference-assembled')
build(False);build(True)
def js(name,obj):(out/name).write_text(json.dumps(obj,indent=2),encoding='utf-8')
js('layout.json',dict(coordinateSpace=[1536,960],exportScale=S,logicalCanvas=[768,480],components=layout))
js('design-tokens.json',dict(colours=dict(panel='#18191a',source='#dfe0e2',memory='#66686a',text='#d9dcde'),spacing=[4,8,16,24],radii=[9,20],strokes=[1,2],shadow='soft black offset 0,3',glow='subtle white on active freeze',font='Segoe UI',displayHz=30,sourceTrace='current log-frequency magnitude',residualTrace='captured magnitude; fade opacity exponentially with fragment age',focus='2 px light outline',hover='brighten cap rim',pressed='darken cap',disabledOpacity=.45,automation='redraw value arc from host parameter',freeze='hold residual traces while source trace continues'))
manifest=[]
for p in sorted(out.glob('*.png')):
 im=Image.open(p);im.verify();manifest.append(dict(filename=p.name,role=p.stem,format='PNG',pixels=im.size,designUnits=[v/S for v in im.size],scale=S,alpha='RGBA',source='Original Absence reconstruction',sha256=hashlib.sha256(p.read_bytes()).hexdigest()))
js('asset-manifest.json',manifest)
(out/'GHOST-ABSENCE.md').write_text('''# D.A PRODUCTION — GHOST / ABSENCE

Approved art direction: matte black machined metal, white source contour and progressively softer grey spectral memories. The left encoder sets Ghost Density. Reference images are newly assembled production artboards. The display is an illustration, not recorded telemetry.

## Integration
Load panel-clean first. Place sockets and caps at each rotary pivot. Keep cap reflections stationary and rotate the independent transparent pointer. Draw a 280-degree value arc, labels and values at the layout positions. All coordinates use a 1536 by 960 design plane. Multiply by 0.5 for the 768 by 480 logical canvas. Render at device pixel scale. Use the display mask for source and residual curves. The source remains sharp. Map fragment age to opacity, Blur to contour smoothing and Spectral Spread to dispersion. Freeze holds only captured residuals. Use high contrast focus outlines on keyboard navigation. Restore continuous values via their stable IDs.

## State
The assembled reference uses Phantom Memory at 63%, 6.4 s, 48%, 72%, -25%, 18 cents, 31%, Freeze off, Mix 78%. The extremes reference uses maximum controls with Freeze and Bypass on. Factory defaults appear separately in layout.json.

## Integration status
The two 2304 by 1440 images are artboards, not DAW screenshots. Asset integrity and dimensions are checked during packaging. The next engineering task is the independent fragment-capture and decay engine. Preserve dry timing, soften grain attacks, protect output headroom and audition against the approved quiet-trail demo before integrating the native editor. Native DSP, host automation, Windows VST3 and macOS AU builds and DAW validation remain pending.
''',encoding='utf-8')
with zipfile.ZipFile('GHOST-Absence-Design.zip','w',zipfile.ZIP_DEFLATED) as z:
 for p in out.iterdir():z.write(p,p.name)
 z.write(__file__,'design/build_assets.py')
with zipfile.ZipFile('GHOST-Absence-Design.zip') as z:assert z.testzip() is None
print(len(manifest),Image.open(out/'reference-assembled.png').size)

