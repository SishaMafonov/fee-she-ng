"""Generate candidate ice plates with matching UVs, broken edges and ice sounds."""
from math import sin, cos, pi, hypot, atan2
import random
import wave


def sites(shore, ground):
    rng = random.Random(38501)
    points = []
    # Keep the landing, shallows and the starting walk completely safe.
    for _ in range(5000):
        x, y = rng.randint(-94, 105), rng.randint(-105, 105)
        if shore(x, y) > -25 or hypot(x+113, y) < 36:
            continue
        if any(hypot(x-a,y-b)<16 for a,b in points):
            continue
        if any(ground(x+a,y+b)>-3 for a in range(-5,6) for b in range(-5,6)):
            continue
        points.append((x,y))
        if len(points)==56:
            return points
    raise RuntimeError("Not enough deep ice for all candidate sites")


def make_ice(Mesh, sample, shore, ground, place):
    lake = Mesh()
    points = sites(shore,ground)
    cut = {(x+a,y+b) for x,y in points for a in range(-5,5) for b in range(-5,5)}
    corners = {}

    def vertex(x,y):
        if (x,y) not in corners:
            corners[x,y] = lake.vert((x,y,0),sample(x,y))
        return corners[x,y]

    for y in range(-125,125):
        for x in range(-125,125):
            if (x,y) not in cut:
                lake.quad(vertex(x,y),vertex(x+1,y),vertex(x+1,y+1),vertex(x,y+1))

    rng = random.Random(955)
    # Ring segments line up with the 1 m grid, with an irregular fracture
    # inside it. Each plug and the surrounding sheet use identical edge data.
    ring = []
    for i in range(-5,5):
        ring.append((i,-5))
    ring += [(5,i) for i in range(-5,5)] + [(-i,5) for i in range(-5,5)] + [(-5,-i) for i in range(-5,5)]
    angles = [atan2(y,x) for x,y in ring]
    radius = [rng.uniform(3.43,4.32) for _ in ring]
    rim = [(r*cos(a),r*sin(a)) for a,r in zip(angles,radius)]
    for index,(x,y) in enumerate(points):
        plug = Mesh()
        def local(a,b):
            return plug.vert((a,b,0), sample(x+a,y+b), (x+a,y+b))
        inner = [lake.vert((x+a,y+b,0),sample(x+a,y+b)) for a,b in rim]
        outer = [vertex(x+a,y+b) for a,b in ring]
        for j in range(len(rim)):
            lake.quad(inner[j-1],outer[j-1],outer[j],inner[j])
        center = local(0,0)
        prev = []
        for f in (.27,.54,.8,1):
            row = [local(a*f,b*f) for a,b in rim]
            for j in range(len(row)):
                if prev:
                    plug.quad(prev[j-1],row[j-1],row[j],prev[j])
                else:
                    plug.f.append((center,row[j-1],row[j],1))
            prev=row
        name = "IcePlate%02d" % index
        plug.save(name,"Ice",True)
        place(name,x,y,0)
    lake.save("LakeIce","Ice",True)
    place("LakeIce",0,0,0)

    hole = Mesh()
    center = hole.vert((0,0,-.22),(1,8,15))
    top = [hole.vert((a,b,0),(170,223,236)) for a,b in rim]
    bottom = [hole.vert((a,b,-.22),(9,52,77)) for a,b in rim]
    for j in range(len(top)):
        hole.quad(top[j-1],top[j],bottom[j],bottom[j-1],0)
        hole.f.append((center,bottom[j-1],bottom[j],1))
        if rng.random()<.78:
            a = angles[j]
            dist = radius[j] * rng.uniform(.72,.94)
            r = rng.uniform(.14,.41)
            frag = []
            for k in range(5):
                t = a + k*2*pi/5
                frag.append(hole.vert((dist*cos(a)+r*.73*cos(t),dist*sin(a)+r*sin(t),
                                       rng.uniform(-.2,-.08)),(135,193,217)))
            for k in range(2,5):
                hole.f.append((frag[0],frag[k-1],frag[k],0))
    hole.save("OpenWater","Paint")

    def fractures(name, branches, length, width, height):
        mesh = Mesh()
        # Paired strips give each jagged crack a blue centre and a frosty lip.
        def streak(x,y,a,total,w,branch):
            count = 9 if branch else 5
            for i in range(count):
                t = a+rng.uniform(-.49,.49)
                dx,dy = cos(t)*total/count,sin(t)*total/count
                span = w*(1-i/count)
                nx,ny = -sin(t)*span,cos(t)*span
                for l,h,c in [(-.68,.56,(1,10,20)),(.56,1.3,(174,225,249))]:
                    verts = [mesh.vert((x+u*dx+v*nx,y+u*dy+v*ny,height),c)
                             for u,v in ((0,l),(1,l),(1,h),(0,h))]
                    mesh.quad(*verts,0)
                x,y = x+dx,y+dy
                if branch and i in (2,5):
                    streak(x,y,t+rng.choice([-1,1])*1.15,total*.31,w*.61,False)
        for i in range(branches):
            streak(0,0,2*pi*i/branches+rng.uniform(-.16,.16),length*rng.uniform(.64,1),width,True)
        mesh.save(name,"Paint")

    fractures("Hairline",6,2.4,.035,.012)
    fractures("SplittingIce",14,3.8,.083,.024)


def sounds(out):
    import numpy as np
    rng = np.random.default_rng(314)
    rate = 44100
    t = np.arange(rate*2)/rate
    def noise(smoothing):
        return np.convolve(rng.normal(size=len(t)),np.ones(smoothing)/np.sqrt(smoothing),mode="same")
    crack = np.zeros_like(t)
    for start in [0,.084,.162,.29,.34,.5]:
        dt = np.maximum(0,t-start)
        tone = rng.uniform(340,970)
        crack += (dt>0)*(.8*noise(4)*np.exp(-dt*103)+
            np.sin(2*pi*tone*dt/(1+8*dt))*np.exp(-dt*22)*.42+noise(68)*np.exp(-dt*26)*.46)
    water = noise(27)*np.exp(-t*3)*.51 + noise(170)*np.exp(-t*6)*.8
    for start in rng.uniform(.05,1,80):
        dt = np.maximum(0,t-start)
        water += np.sin(2*pi*rng.uniform(200,850)*dt*(1+4*dt))*np.exp(-dt*38)*.17
    for name,data in [("IceCrack",crack),("Splash",water)]:
        with wave.open(str(out/(name+".wav")),"wb") as file:
            file.setparams((1,2,rate,0,"NONE",""))
            file.writeframes((data/np.max(np.abs(data))*28000).astype("<i2").tobytes())
