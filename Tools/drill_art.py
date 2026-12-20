"""Original hand auger, shavings, cut ice, water and drilling audio."""
from math import sin, cos, pi, tau
import random
import wave
import numpy as np


def build(Mesh, out):
    rng = random.Random(384)
    auger = Mesh()
    dark = (7,13,19)
    metal = (126,153,167)
    orange = (223,47,5)
    gold = (254,139,23)
    def shaft(x,z,top,r,color):
        auger.trunk(x,0,z,top,r,r,color,24)
    def grip(x,z):
        shaft(x,z,z+.147,.025,dark)
        for i in range(10):
            shaft(x,z+.012+i*.013,z+.017+i*.013,.027,(16,27,34))
        for end in (z,z+.138):
            shaft(x,end,end+.009,.029,orange)

    shaft(0,-.013,.72,.021,orange)
    shaft(0,.66,.92,.017,metal)
    shaft(0,.65,.713,.029,dark)
    shaft(0,.684,.699,.031,gold)
    shaft(0,.87,.94,.024,dark)
    auger.box(0,0,.018,.267,.048,.03,dark)
    auger.box(0,0,.004,.26,.053,.008,metal)
    # Continuous four-turn steel flight with rolled, highlighted edge.
    last = []
    for i in range(257):
        a = i*tau/64
        z = .025+.60*i/256
        r = .134-.11*max(0,(i-237)/19)
        section = [auger.vert((radius*cos(a),radius*sin(a),z+h),c)
                   for radius,h,c in [(.019,0,(114,20,3)),(r,0,orange),
                                       (r,.009,gold),(r-.008,.01,orange),(.019,.011,orange)]]
        if last:
            auger.link(section,last,0)
        last=section
    auger.box(.102,0,.922,.235,.034,.032,metal)
    shaft(.202,.912,1.105,.016,metal)
    grip(.202,.941)
    auger.box(.005,0,1.10,.427,.032,.032,metal)
    shaft(-.191,1.087,1.275,.017,metal)
    grip(-.191,1.118)
    for x,z in [(0,.922),(.202,.922),(.202,1.1),(-.191,1.1)]:
        shaft(x,z-.022,z+.022,.024,dark)
        shaft(x,z+.022,z+.024,.017,orange)
    auger.save("HandAuger")

    rim,water,chips = Mesh(),Mesh(),Mesh()
    center = water.vert((0,0,-.079),(0,4,9))
    rows = [[],[],[],[]]
    for i in range(72):
        a = tau*i/72
        for row,(r,z,c) in zip(rows,[(.136,-.083,(7,38,61)),(.136,.001,(69,151,192)),
                                     (.148,rng.uniform(.005,.017),(202,230,252)),
                                     (rng.uniform(.175,.21),.001,(128,182,218))]):
            row.append(rim.vert((r*cos(a),r*sin(a),z),c))
        water.vert((.14*cos(a),.14*sin(a),-.079),(2,26,38))
    for i in range(72):
        for j in range(3):
            rim.quad(rows[j][i-1],rows[j+1][i-1],rows[j+1][i],rows[j][i])
        water.f.append((center,i+1,(i+1)%72+1,1))
    # Faceted slush around the bore, laid over the ice as the bit cuts.
    for i in range(290):
        a = rng.uniform(0,tau)
        r = .151 + rng.random()**1.8*.158
        size = rng.uniform(.006,.026)*(1.3-r*2)
        x,y = r*cos(a), r*sin(a)
        z = max(0,(.204-r)*.21)
        points = []
        for j in range(5):
            b = a+j*tau/5
            points.append(chips.vert((x+size*cos(b),y+.86*size*sin(b),z-.003),(95,161,201)))
        p = chips.vert((x+.25*size,y,z+size*rng.uniform(.45,1.38)),(220,243,255))
        for j in range(5):
            chips.f.append((points[j-1],points[j],p,0))
    rim.save("BoreWall")
    chips.save("IceChips")
    water.save("BoreWater","OpenWater")

    from PIL import Image
    Image.new("RGB",(4,4),(0,0,0)).save(out/"EmptyBores.png")

    rate = 44100
    t = np.arange(int(rate*2.6))/rate
    gen = np.random.default_rng(954)
    grit = gen.normal(size=len(t))
    def band(n):
        return np.convolve(grit,np.ones(n)/n**.5,mode="same")
    pulse = (.55+.45*np.cos(tau*(1.55*t-.08*np.sin(tau*t))))**2
    ramp = np.clip(t*9,0,1)*np.clip((2.58-t)*6,0,1)
    sound = ramp*((.21+pulse*.57)*(band(20)-.5*band(74))+.44*band(110))
    for time in gen.uniform(0,2.4,92):
        dt = np.maximum(0,t-time)
        sound += (dt>0)*grit*np.exp(-dt*125)*.38
    with wave.open(str(out/"AugerCut.wav"),"wb") as file:
        file.setparams((1,2,rate,0,"NONE",""))
        file.writeframes((sound*25000/np.max(np.abs(sound))).astype("<i2").tobytes())
