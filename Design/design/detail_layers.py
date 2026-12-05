"""Generate optical dust under the Density dial, and editable static title layers."""
from pathlib import Path
import math,random
from PIL import Image,ImageDraw
root=Path(__file__).resolve().parents[2]
assets=root/'Assets'
rng=random.Random(631)
w,h=800,352
mist=Image.new('RGBA',(w,h))
d=ImageDraw.Draw(mist)
for _ in range(43000):
 x=rng.random(); z=rng.gauss(0,1)
 rise=.26+.51*math.sin(2.6*x+.36)+.11*math.sin(4.5*x)
 y=rise+.07*math.sin(8*x+z*.55)+.038*math.sin(32*x+z*.72)+z*.048
 alpha=int(42*math.exp(-abs(z)*.86)*(1-x*.75)*min(1,x*15,(1-x)*15))
 if 0<y<1:d.point((int(x*w),int(y*h)),fill=(199,202,205,alpha))
mist.save(assets/'mist.png')
plate=Image.open(assets/'panelclean.png')
for name,(x,y,ww,hh) in {'brand':(22,25,244,51),'product':(306,24,189,52),'edition':(486,24,182,52)}.items():
 box=(round(1.5*x),round(1.5*y),round(1.5*(x+ww)),round(1.5*(y+hh)))
 plate.crop(box).save(root/'Design'/(name+'-title.png'))
