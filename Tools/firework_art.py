"""Build the Starburst prop and synthesize its three sound cues."""
import wave
from math import sin, cos, pi
import numpy as np
from shop_art import Mesh, out, gold, honey, navy, linen

m = Mesh()
red = (240, 10, 12)
m.box(0,0,12,3,3,32,honey)
m.profile([(0,0,z,r,r) for z,r in [(21,7),(23,8),(55,8)]],(3,62,91),32)
for z,r in [(22,8.5),(27,8.3),(53,11.8)]:
    m.profile([(0,0,z,r,r),(0,0,z+2,r,r)],gold,32)
m.profile([(0,0,z,r,r) for z,r in [(55,11.5),(62,8),(72,1.3),(73,.2)]],red,32)
for side in [-1,1]:
    m.tube([(0,side*7,33),(0,side*12,23),(0,side*13,18)],[3.6,2.4,.4],red)
    for i in range(5):
        a = i*2*pi/5
        m.tube([(side*8,0,41),(side*7.7,7*sin(a),41+7*cos(a))],[2.65,.16],gold)
    m.ball(side*8,0,41,1.7,3.2,3.2,gold)
m.tube([(-2,3,22),(-4,7,18),(-6,8,13),(-8,12,12),(-10,16,15)],.85,navy)
m.ball(-10,16,15,1.2,1.2,1.2,linen)
m.save("Starburst")

rate = 44100
rng = np.random.default_rng(42)
def timeline(seconds):
    return np.arange(int(seconds*rate))/rate

def noise(t,width):
    return np.convolve(rng.normal(size=len(t)),np.ones(width)/np.sqrt(width),"same")

def save(name,signal):
    with wave.open(str(out/(name+".wav")),"wb") as f:
        f.setparams((1,2,rate,0,"NONE","NONE"))
        f.writeframes((np.tanh(signal)*26500).astype("<i2").tobytes())

t = timeline(5)
save("StarFizz",(.023*noise(t,2)+.12*noise(t,1)*(rng.random(t.size)<.006))*
     (1+.42*np.sin(71*t))*np.minimum(1,t*20))
t = timeline(1.6)
save("StarRise",(.24*noise(t,22)*np.exp(-3*t)+.095*np.sin(2*pi*(440*t+330*t*t)))*
     np.sin(pi*t/1.6)**.5)
t = timeline(3)
pop = (noise(t,9)*.39*np.exp(-14*t)+noise(t,190)*.66*np.exp(-3.9*t)
       +.35*np.sin(2*pi*(48*t-9*t*t))*np.exp(-6*t))
for delay in [.14,.27,.39]:
    pop += np.roll(pop,int(rate*delay))*.18
for start in rng.uniform(.26,2.36,180):
    i = int(start*rate)
    pop[i:i+900] += .11*noise(t[:900],3)*np.exp(-260*t[:900])*(1-start/3)
save("StarBloom",pop)
