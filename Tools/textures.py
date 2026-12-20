"""Bake tileable winter surface maps and a morning sky from seeded noise."""
from pathlib import Path
from math import sin, cos, pi
import random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

out = Path(__file__).resolve().parents[1] / "Saved/Winter"
out.mkdir(exist_ok=True, parents=True)
rng = np.random.default_rng(59)
random.seed(16)
n = 2048


def noise(w,h=None):
    h = h or w
    field = rng.normal(size=(h,w)).astype(np.float32)
    padded = Image.fromarray(np.pad(field, 3, mode="wrap"))
    return np.asarray(padded.resize((n,n), Image.Resampling.BICUBIC, (3,3,w+3,h+3)))


def save(name, rgb):
    Image.fromarray(np.clip(rgb,0,255).astype("uint8")).save(out/(name+".png"))


def normal(name, field):
    x,y = [np.roll(field,-1,i)-np.roll(field,1,i) for i in [1,0]]
    length = np.sqrt(1+x*x+y*y)
    save(name, 128+127*np.stack([-x/length,y/length,1/length],axis=2))


powder = noise(21,51)*.48+noise(43,117)*.25+noise(67,259)*.12+noise(550)*.08+noise(n)*.055
normal("T_Powder_N",powder*.52)
save("T_Powder", (235+powder[:,:,None]*12+noise(n)[:,:,None]*8)*np.array([.99,1,1]))

# Fractures and bubbles under the surface, wrapped across tile edges.
mask = Image.new("L",(n,n))
draw = ImageDraw.Draw(mask)
rand = random.uniform
def fracture(x,y,angle,count,width):
    for step in range(count):
        angle += rand(-.20,.20)
        length = rand(6,39)
        a,b = x+length*cos(angle),y+length*sin(angle)
        for i in (-n,0,n):
            for j in (-n,0,n):
                draw.line((x+i,y+j,a+i,b+j),fill=int(rand(82,237)),width=width)
        if width>1 and random.random()<.14:
            fracture(x,y,angle+random.choice([-1,1])*rand(.53,1.24),random.randint(4,17),width-1)
        x,y = a,b
for i in range(19):
    fracture(rand(0,n),rand(0,n),rand(0,6.28),random.randint(14,48),random.choice([1,1,2,3]))
for i in range(1250):
    x,y = rand(0,n),rand(0,n)
    for j in range(random.randint(1,11)):
        a,b,r=x+rand(-18,18),y+rand(-18,18),rand(.12,1.63)
        draw.ellipse((a-r,b-r,a+r,b+r),int(rand(36,167)))
cracks = np.asarray(mask)*.62+np.asarray(mask.filter(ImageFilter.GaussianBlur(5)))*1.3
frost = noise(11,17)*.56+noise(34,63)*.28+noise(126)*.14+noise(488)*.076
veins = np.maximum(0, frost-.35)*.39+cracks*.003+np.maximum(0,powder)*.041
save("T_Frost", veins[:,:,None]*np.array([206,237,251]))
normal("T_Ice_N", noise(33)*.38+noise(221)*.047+noise(n)*.009+cracks*.0005)

# The upper half is a sunlit sky. The bottom fades to the horizon below the hills.
n = 4096
height = n//2
alt = (.5-np.arange(height,dtype=np.float32)[:,None]/height)*np.pi
azi = (np.arange(n,dtype=np.float32)[None,:]/n-.5)*np.pi*2
elev = np.maximum(0,alt)
dist = np.arccos(np.clip(np.sin(alt)*sin(.28)+np.cos(alt)*cos(.28)*np.cos(azi-.41),-1,1))
sky = np.stack([np.interp(elev,[0,.15,.38,.84,1.58],c) for c in
                [(255,255,158,76,45),(209,204,182,133,91),(172,187,209,187,157)]],axis=2).astype("float32")
cloud = sum(noise(w,h)[:height]*k for w,h,k in [(13,28,.54),(33,68,.29),(72,154,.16),(193,346,.09),(421,831,.05)])
alpha = (np.clip(cloud+.05,0,1)*np.clip(1.1-elev,0,.8))[:,:,None]
rgb = sky*(1-alpha)+alpha*np.array([255,233,222],dtype="float32")
rgb += np.exp(-dist[:,:,None]*5)*np.array([141,68,16],dtype="float32")
rgb += np.exp(-dist[:,:,None]*24)*np.array([80,68,55],dtype="float32")
rgb[dist<.018] = 255
save("T_Morning",rgb)
