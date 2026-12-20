"""Generate original Winter Lake meshes, in metres with Z up."""
import json
from pathlib import Path
import random as rng
import struct
import thin_ice
import drill_art
import rod_art
from math import sin, cos, pi, tau, sqrt, exp, atan2, hypot

out = Path(__file__).resolve().parents[1] / "Saved/Winter"
out.mkdir(exist_ok=True, parents=True)
rng.seed(814)
rand = rng.uniform
assets, actors = {}, []
snow = (197, 216, 236)
pine = (7, 23, 24)
bark = (35, 18, 12)


def shade(c, k):
    return tuple(min(255, max(0, round(v*k))) for v in c)


def place(name, x, y, z, yaw=0, size=1):
    actors.append([name, x, y, z, yaw, size])


class Mesh:
    def __init__(self):
        self.v, self.f = [], []

    def vert(self, p, color, uv=None):
        x, y, z = p
        u, v = uv if uv is not None else (x+.41*z, y+.88*z)
        self.v.append(struct.pack("<5f4B", x, y, z, u, v, *color[:3], color[3] if len(color)>3 else 255))
        return len(self.v)-1

    def quad(self, a, b, c, d, smooth=1):
        self.f.extend([(a,b,c,smooth), (a,c,d,smooth)])

    def link(self, bottom, top, smooth=1):
        for i in range(len(top)):
            self.quad(bottom[i-1], bottom[i], top[i], top[i-1], smooth)

    def box(self, x, y, z, w, d, h, color, roll=0, yaw=0):
        rings = []
        for dz in (-h/2,h/2):
            ring = []
            for dx,dy in ((-w/2,-d/2),(w/2,-d/2),(w/2,d/2),(-w/2,d/2)):
                a = dy*cos(roll)-dz*sin(roll)
                ring.append(self.vert((x+dx*cos(yaw)-a*sin(yaw), y+dx*sin(yaw)+a*cos(yaw),
                                       z+dz*cos(roll)+dy*sin(roll)), color))
            rings.append(ring)
        self.link(*rings, 0)
        self.quad(*rings[0][::-1], 0)
        self.quad(*rings[1], 0)

    def trunk(self, x, y, z0, z1, r, r1, color, n=9):
        rings = []
        for z,rad in ((z0,r),(z1,r1)):
            rings.append([self.vert((x+rad*cos(tau*i/n),y+rad*sin(tau*i/n),z),color) for i in range(n)])
        self.link(*rings)
        for i in range(2,n):
            self.f.append((rings[1][0],rings[1][i-1],rings[1][i],0))

    def save(self, name, mat="Paint", solid=False):
        with (out / (name+".mesh")).open("wb") as file:
            file.write(struct.pack("<ii", len(self.v), len(self.f)))
            file.writelines(self.v)
            file.writelines(struct.pack("<4I", *f) for f in self.f)
        assets[name] = [mat, solid]


def clamp(v):
    return min(1,max(0,v))


def shore(x, y):
    # Approximate signed distance, positive on land.
    return 110*(((abs(x-6)/110)**3.4+(abs(y)/116)**3.4)**(1/3.4)-1) + (
        2.8*sin(.071*y+.035*x)+1.4*cos(.162*x-.087*y)+.72*sin(.32*y+.21*x)+.29*sin(.88*x-.3*y))


def ground(x, y):
    d = shore(x, y)
    drift = .28*sin(.51*x+.29*y)+.36*cos(.35*y-.16*x)+.08*cos(1.38*x+.62*y)
    rises = 1+.47*sin(x*.085+y*.058)+.34*sin(x*.072-y*.118)
    h = .19*min(10,d) + drift*(.4+.6*clamp(d/4)) + .205*max(0,d-10)*rises
    pad = clamp((10-hypot(x+112,y+5))/5)
    return h*(1-pad)+1.58*pad


def grid(mesh, xs, ys, sample):
    prev = []
    for y in ys:
        row = [sample(x,y) for x in xs]
        if prev:
            for i in range(1,len(row)):
                mesh.quad(prev[i-1],prev[i],row[i],row[i-1])
        prev = row


land = Mesh()
# Fine sampling at the bank, coarser behind the forest.
axis = list(range(-240,-135,3)) + list(range(-135,136)) + list(range(138,241,3))
def bank(x,y):
    height = max(-3,ground(x,y))
    return land.vert((x,y,height),shade(snow,rand(.97,1.015)*(.86+.14*clamp(height))))
grid(land,axis,axis,bank)
land.save("Snowbank","Snow",True)
place("Snowbank",0,0,0)

def noise(x,y):
    a,b = int(x//1),int(y//1)
    u,v=x-a,y-b
    def val(i,j):
        return (sin(i*49.23+j*93.12)*12345.7)%1
    return ((1-u)*val(a,b)+u*val(a+1,b))*(1-v)+v*((1-u)*val(a,b+1)+u*val(a+1,b+1))


def ice(x,y):
    # Swept snow is thickest near the shore. Alpha drives surface roughness.
    d = shore(x,y)
    a,b = x+.39*y, y-.39*x+4*sin(x*.054)
    drift = noise(a/29,b/13)*.45 + noise(a/14,b/4)*.36 + noise(a/6,b/2)*.19
    k = clamp((drift-.54)*2.65 + .73*clamp((d+10)/9))
    color = tuple(int(a+(b-a)*k) for a,b in zip((11,39,66),snow))
    return color+(round(80+151*k),)

thin_ice.make_ice(Mesh,ice,shore,ground,place)
thin_ice.sounds(out)

# Two folded ridgelines beyond the forest
for layer in range(2):
    peaks = Mesh()
    def mountain(i,j):
        a = -i*tau/660
        r = 165+layer*223+j*6
        x,y = r*cos(a),r*sin(a)
        h = sum(abs(noise(x/s,y/s)-.51)*s for s in (188,94,47,23,11,5))
        top = (1-abs(j/34-1))*(.84+.17*sin(a*7)+.13*sin(13*a+.6))
        z = -16+top*(170+layer*160-h*(1.12+layer*.45))
        line = 68+layer*39+22*sin(a*32+j*.29)+rand(-9,9)
        c = (39,58,77) if z<line or (noise(x/26,y/39)>.62 and z<line+86) else snow
        return peaks.vert((x,y,z*.71),shade(c,rand(.82,1)))
    grid(peaks,range(661),range(68),mountain)
    name = "Ridgeline"+str(layer)
    peaks.save(name,"Snow")
    place(name,0,0,0)

# Spruces have hanging, tapered boughs and uneven pillows of snow.
for variant in range(5):
    m = Mesh()
    m.trunk(0,0,-.8,9.95,.205,.03,bark)
    dense = variant != 4
    for level in range(14 if dense else 9):
        f = level/(13 if dense else 8)
        height = 1.65+8.45*f
        R = (1-f)**.75*(1.55+.18*variant)+.16
        offset = rand(0,tau)
        n = (11 if dense else 8)-int(4*f)
        for branch in range(n):
            angle = offset+tau*branch/n+rand(-.12,.12)
            length = R*rand(.75,1.22)
            width = (pi/n)*length*rand(.84,1.31)
            drop = rand(.24,.57)*length
            z0 = height+rand(-.24,.15)
            coat = shade(snow,rand(.71,.99)) if rng.random()>.18 else shade(pine,1.2)
            rings = []
            for t,bulge in ((.015,.09),(.51,1),(.85,.60),(1,.045)):
                ring = []
                for k in range(8 if dense else 4):
                    a = k*tau/(8 if dense else 4)
                    dx = length*t+rand(-.045,.045)
                    dy = width*bulge*cos(a)*rand(.8,1.24)
                    z = z0-drop*t**1.55+(.24+.09*length)*sin(a)*bulge + rand(-.055,.055)
                    color = coat if .01<sin(a) and t<1 else pine
                    ring.append(m.vert((dx*cos(angle)-dy*sin(angle),dx*sin(angle)+dy*cos(angle),z),color))
                if rings:
                    m.link(rings[-1],ring)
                rings.append(ring)
    m.save("Spruce"+str(variant),"Paint",dense)

for i in range(4):
    rock = Mesh()
    prev = []
    for z,rad in ((-.4,.82),(.16,1),(.57,.84),(.69,.78),(.85,.56),(.91,.18)):
        ring = []
        for j in range(10):
            a = tau*j/10
            r = rad*rand(.89,1.12)
            c = shade(snow,rand(.92,1)) if z>.6 else shade((40,48,57),rand(.52,1.18))
            ring.append(rock.vert((cos(a)*r+.2*z,sin(a)*r*.75,z+rand(-.06,.06)),c))
        if prev:
            rock.link(prev,ring,1 if z>.6 else 0)
        prev = ring
    for j in range(2,10):
        rock.f.append((ring[0],ring[j-1],ring[j],1))
    rock.save("Stone"+str(i),"Paint",True)

rush = Mesh()
for i in range(47):
    x,y = rand(-.46,.46),rand(-.32,.32)
    h = rand(.24,.79)
    c = shade((133,76,28),rand(.5,1.4))
    a = rush.vert((x,y,-.15),bark)
    b = rush.vert((x+.025,y,-.15),bark)
    p = rush.vert((x*1.6+.1,y*1.6,h),c)
    rush.f.extend([(a,b,p,0),(b,a,p,0)])
rush.save("Reeds")

for i in range(5400):
    x,y = rand(-193,193),rand(-193,193)
    d = shore(x,y)
    if d<3 or hypot(x+112,y+3)<10 or (x<-90 and abs(y)<5):
        continue
    if d>19 and rng.random()<.30:
        continue
    variety = rng.randrange(4) if d<19 else 4
    # Keep the low-detail, collision-free trees entirely outside the play area.
    if variety == 4 and max(abs(x),abs(y)) < 128:
        variety = i%4
    place("Spruce"+str(variety),x,y,ground(x,y)-.18,rand(0,360),rand(.44,1.58))

for i in range(1700):
    a = rand(0,tau)
    r = rand(102,146)
    x,y = 6+r*cos(a),r*sin(a)
    if not -.65<shore(x,y)<6 or (x<-90 and abs(y)<4):
        continue
    for j in range(rng.randrange(1,5)):
        X,Y = x+rand(-1,1),y+rand(-1,1)
        name = "Reeds" if i%2 else "Stone"+str(i%4 if j==0 else rng.randrange(4))
        yaw,size = rand(0,360),rand(.33,1.45)
        if hypot(X+106,Y+5.6)>2.35:
            place(name,X,Y,max(0,ground(X,Y))-.08,yaw,size)

for x,y,s in [(-109,6,1.17),(-114,5,1.32),(-105,-10,1.09),(-111,-12,1.4),
              (-118,-7,1.12),(-107,5,.61),(-108,4,.36),(-104,8,.95)]:
    place("Spruce1",x,y,ground(x,y)-.2,rand(0,360),s)
for x,y,s in [(-108,3.8,.99),(-108.5,3.1,.42),(-105,3.7,.67),(-104,4,1.2),(-103,-5,.78)]:
    place("Stone2",x,y,ground(x,y)-.12,rand(0,360),s)
    place("Reeds",x+.5,y-.66,ground(x+.5,y-.66),17,1.15)

# Red timber hut with cream trim, standing seam roof, porch and stove pipe.
hut,glass = Mesh(),Mesh()
red,cream,metal = (131,13,6),(213,187,133),(11,14,18)
box = hut.box
box(0,0,-.4,4.6,3.6,1,bark)
box(0,0,1.34,4.5,3.5,2.52,red)
for side in (-1,1):
    for j in range(-10,11):
        box(.215*j,side*1.77,1.32,.207,.08,2.5,shade(red,rand(.68,1.12)))
    for j in range(-8,9):
        h = 3.74-.14*abs(j)
        box(side*2.28,.208*j,h/2,.095,.20,h,shade(red,rand(.65,1.15)))
    for s in (-1,1):
        box(side*2.3,s*1.78,1.31,.16,.17,2.62,cream)
    box(0,side*1,3.09,5.55,2.63,.18,metal,-side*.572)
    box(0,side*1.04,3.235,5.67,2.66,.25,snow,-side*.572)
    box(0,side*2.1,2.38,5.58,.13,.19,cream)
    for s in (-1,1):
        box(2.74*s,side*1.04,3.035,.13,2.54,.18,cream,-side*.572)
    box(0,side*1.82,.2,4.57,.09,.16,bark)
    for j in (-1,1):
        x,y = j*1.13,side*1.865
        box(x,y,1.46,1.09,.11,1.27,cream)
        glass.box(x,y+.07*side,1.46,.93,.04,1.08,(255,122,26))
        box(x,y+.11*side,1.46,.048,.04,1.19,bark)
        box(x,y+.11*side,1.46,.98,.04,.05,bark)
        box(x,y+.11*side,.84,1.22,.25,.085,snow)
    box(side*2.61,0,.14,.55,2.22,.11,bark)
    box(side*2.37,0,1.19,.1,1.18,2.28,cream)
    box(side*2.44,0,1.14,.06,.99,2.11,bark)
    glass.box(side*2.48,0,1.71,.045,.58,.61,(255,122,26))
    box(side*2.51,0,1.71,.04,.045,.65,metal)
    box(side*2.51,0,1.71,.04,.62,.045,metal)
    box(side*2.53,.39,1.07,.13,.06,.11,cream)
hut.trunk(-1.35,-.73,2.93,4.86,.143,.143,metal,14)
hut.trunk(-1.35,-.73,4.78,4.91,.22,.22,metal,14)
hut.trunk(-1.35,-.73,4.91,4.96,.21,.19,snow,14)
hut.save("Hut","Paint",True)
glass.save("Windows","Glow")
for name in ("Hut","Windows"):
    place(name,-108.8,-6.2,1.6,9)

# Sky enclosing the entire vista. UVs are equirectangular.
sky = Mesh()
def dome(i,j):
    u,v = i/160,j/80
    a,b = (u-.5)*tau,(.5-v)*pi*.9999
    return sky.vert((2000*cos(a)*cos(b),2000*sin(a)*cos(b),2000*sin(b)),snow,(u,v))
grid(sky,range(161),range(81),dome)
sky.save("Dome","Sky")
place("Dome",0,0,0)
(out/"layout.json").write_text(json.dumps(dict(assets=assets,actors=actors,start=[-113,0,ground(-113,0)+1.04])))

# Spawned at runtime, imported separately by import_drill.py.
drill_art.build(Mesh,out)
rod_art.build(Mesh)
rod_art.build(Mesh, upgraded=True)
