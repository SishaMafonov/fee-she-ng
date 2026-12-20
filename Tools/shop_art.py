"""Original tackle shop and keeper. Build with Python 3 and numpy, then import_shop.py."""
from math import cos, sin, tau, pi, sqrt
from pathlib import Path
import random
import struct
import numpy as np

out = Path(__file__).resolve().parents[1]/"Saved"/"Winter"
out.mkdir(exist_ok=True,parents=True)
rng = random.Random(4837)
rand = rng.uniform
X,Y,Z = np.eye(3)
navy, pine, teal = (5,12,15),(4,33,30),(10,68,64)
brass, gold, linen = (155,72,13),(247,144,31),(239,205,136)
cherry, red, peach = (91,7,5),(201,23,6),(237,79,23)
walnut, oak, honey = (35,12,4),(97,39,12),(164,78,23)
black, grey, ice = (3,4,6),(46,62,69),(148,199,215)
colors = [teal,peach,brass,red,navy,linen,(22,57,96)]

def tint(c,k):
    return tuple(min(255,round(a*k)) for a in c)

class Mesh:
    def __init__(self):
        self.v,self.f = [],[]

    def point(self,p,c):
        x,y,z = p
        self.v.append(struct.pack("<5f4B",x*.01,y*.01,z*.01,(x+.47*z)*.01,(y+.81*z)*.01,*c,255))
        return len(self.v)-1

    def rings(self,rows,c,smooth=True):
        for j,row in enumerate(rows):
            ring = [self.point(p,c) for p in row]
            if j:
                for i in range(len(ring)):
                    a,b,d,e = prev[i-1],prev[i],ring[i],ring[i-1]
                    self.f.extend([(a,b,d,int(smooth)),(a,d,e,int(smooth))])
            else:
                self.cap(ring[::-1])
            prev = ring
        self.cap(prev)

    def cap(self,ring):
        for i in range(2,len(ring)):
            self.f.append((ring[0],ring[i-1],ring[i],0))

    def box(self,x,y,z,w,d,h,c,yaw=0):
        u,v = (X*cos(yaw)+Y*sin(yaw))*w/2,(Y*cos(yaw)-X*sin(yaw))*d/2
        self.rings([[p-u-v,p+u-v,p+u+v,p-u+v] for p in (np.array((x,y,z+t*h/2)) for t in (-1,1))],c,False)

    def profile(self,rows,c,n=18):
        self.rings([[(x+w*cos(a),y+d*sin(a),z) for a in angles(n)] for x,y,z,w,d in rows],c)

    def ball(self,x,y,z,w,d,h,c,n=16):
        self.profile([(x,y,z+h*sin(t),w*cos(t),d*cos(t)) for t in np.linspace(-1.54,1.54,n//2+1)],c,n)

    def tube(self,pts,r,c,n=10):
        pts = np.array(pts,dtype=float)
        rings,u = [],Y
        for i,p in enumerate(pts):
            axis = pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)]
            axis /= np.linalg.norm(axis)
            if abs(axis@u)>.98:
                u = X if abs(axis[0])<.9 else Z
            v = np.cross(axis,u)
            v /= np.linalg.norm(v)
            u = np.cross(v,axis)
            radius = r[i] if isinstance(r,list) else r
            rings.append([p+radius*(u*cos(a)+v*sin(a)) for a in angles(n)])
        self.rings(rings,c)

    def save(self,name):
        with (out/(name+".mesh")).open("wb") as file:
            file.write(struct.pack("<ii",len(self.v),len(self.f)))
            file.writelines(self.v)
            file.writelines(struct.pack("<4I",*f) for f in self.f)
        print(name,len(self.f),"triangles")

def angles(n):
    return [tau*i/n for i in range(n)]

def rod(p,q,r,c,n=10):
    m.tube([p,q],r,c,n)

def post(x,y,z,h,r,c,n=12):
    rod((x,y,z),(x,y,z+h),r,c,n)

def shadow(x,y,z,w,d):
    m.ball(x,y,z,w,d,.19,(24,10,5),12)

def planks():
    # Narrow floor boards with staggered ends, hand-cut grain and dowels.
    b = m.box
    b(10,0,-6,590,650,10,walnut)
    for i in range(32):
        y = -310+i*20
        x = -280
        while x<300:
            length = min(rand(102,207),300-x)
            c = tint(oak,rand(.65,1.23))
            b(x+length/2,y,-2,length-.2,19.65,4,c)
            for _ in range(3):
                b(x+length*.5,y+rand(-9,9),.02,length*rand(.15,.95),.32,.04,tint(c,.73))
            x += length
    b(10,0,335,600,660,10,walnut)
    for i in range(16):
        b(10,-300+i*40,331,580,39.6,4,tint((194,155,100),rand(.85,1.0)))
    for x in (-271,-130,10,150,290):
        b(x,0,317,16,650,25,walnut)
        b(x,0,305,17,648,3,oak)
    for sign in (-1,1):
        for i in range(32):
            y = -310+i*20
            x = 10+sign*293
            c = tint(honey,rand(.57,1.12))
            b(x,y,165,6,19.9,330,c)
            b(x-sign*3.1,y-9.6,165,.35,.74,330,walnut)
            for _ in range(6):
                b(x-sign*3.15,y+rand(-8,8),rand(60,270),.36,rand(.2,.6),rand(22,112),tint(c,.79))
            if i%3==0:
                m.ball(x-sign*3.1,y+rand(-5,5),rand(111,282),.4,1.45,3.8,tint(c,.51),10)
        for i in range(29):
            x = -270+i*20
            b(x,323*sign,165,19.9,6,330,tint(honey,rand(.52,1)))
            b(x-9.55,sign*319.9,165,.66,.5,330,walnut)
        for z,h in [(40,80),(298,12)]:
            b(10+sign*277,0,z,12,640,h,pine if z==40 else walnut)
            b(10,sign*315,z,580,12,h,pine if z==40 else walnut)
        b(10+sign*276,0,82,16,640,5,oak)
        b(10,sign*313,82,580,16,5,oak)
    # Nordic runner down the central aisle.
    b(-90,0,.7,310,175,1.3,pine)
    for s in (-1,1):
        for y,w,c in [(81,4,brass),(75,2,linen),(59,1,linen)]:
            b(-90,y*s,1.4,309,w,.2,c)
        for i in range(19):
            b(-234+16*i,s*67,1.5,8,8,.35,peach if i%2 else linen,pi/4)
    for x in range(-200,31,55):
        for size,c in [(35,teal),(25,pine),(11,brass)]:
            b(x,0,1.8-size*.01,size,size,.15,c,pi/4)
    # Interior door and frosted winter windows with pine silhouettes.
    b(-265,0,116,17,137,231,walnut)
    b(-255,0,111,5,121,220,pine)
    for y in (-29,29):
        b(-252,y,57,3,49,89,teal)
        b(-250,y,57,3,42,82,pine)
    b(-250,0,162,5,98,90,brass)
    b(-247,0,162,3,87,79,ice)
    b(-245,0,162,3,4,80,walnut)
    b(-245,0,162,3,90,4,walnut)
    m.ball(-246,48,100,6,5,5,gold)
    for side in (-1,1):
        y = side*179
        b(-273,y,172,18,167,163,walnut)
        b(-263,y,172,4,152,146,ice)
        b(-260,y,139,3,152,77,(213,232,245))
        for i in range(10):
            h = rand(48,102)
            for j in range(3):
                post(-257+i*.13,y-65+14*i,112+j*h*.23,h*.54,[13-j*2,.1],(37,76,88),6)
        b(-249,y,172,8,7,148,linen)
        b(-249,y,172,8,158,7,linen)
        b(-254,y,95,34,170,7,honey)

def cabinet(x,y,w,h):
    b = m.box
    b(x,y,h/2,58,w,h,walnut)
    b(x-30,y,h/2,5,w-6,h-9,oak)
    for j in range(round(w/52)):
        d = w/round(w/52)
        yy = y-w/2+d*(j+.5)
        b(x-33,yy,h*.51,3,d-3,h-14,tint(honey,rand(.78,1.1)))
        b(x-35,yy,h*.51,2,d-10,h-24,oak)
        b(x-36,yy,h*.51,2,d-13,h-27,tint(honey,.9))
        m.ball(x-39,yy,h-17,2.4,2.5,2.5,black,10)
    b(x-2,y,h,75,w+5,7,walnut)
    b(x-2,y,h+4,76,w+6,3,honey)
    b(x-40,y,h,1.6,w+5,1.2,brass)

def tray(x,y,z,w,d,n,k):
    b=m.box
    b(x,y,z,w,d,4,walnut)
    for j in range(n+1):
        b(x-w/2+j*w/n,y,z+3,1.35,d,6,honey)
    for j in range(k+1):
        b(x,y-d/2+j*d/k,z+3,w,1.35,6,honey)
    for i in range(n):
        for j in range(k):
            a,c = x-w/2+(i+.5)*w/n,y-d/2+(j+.5)*d/k
            col = rng.choice(colors)
            m.ball(a,c,z+4,3.55,2,1.6,col,8)
            m.ball(a-2.25,c,z+4.4,1.4,1.5,1.42,gold,8)

def bottle(x,y,z,c):
    post(x,y,z,22,6.1,c)
    post(x,y,z+4,4,6.22,linen)
    post(x,y,z+22,3,[6,4],c)
    post(x,y,z+25,4,4.5,black)
    post(x,y,z+25,1,4.6,brass)

def jar(x,y,z):
    post(x,y,z,14,7,(32,105,117),16)
    post(x,y,z+.2,2,7.2,ice)
    post(x,y,z+14,3,7.3,peach,16)
    post(x,y,z+16,1,7.4,gold)
    m.tube([(x-6.7,y+a,z+7+2.6*sin(a)) for a in np.linspace(-4,4,10)],1.2,(251,72,54),6)

def furniture():
    b=m.box
    cabinet(126,0,510,95)
    for s in (-1,1):
        tray(124,s*166,103,54,151,4,12)
        # Recessed pine shelves and colourful stock.
        y=s*175
        cabinet(264,y,199,88)
        b(297,y,171,4,196,158,walnut)
        for t in (-1,1):
            b(274,y+97*t,171,46,5,158,oak)
        for j in range(5):
            z = 94+39*j
            b(274,y,z,46,200,4,honey)
            b(251,y,z,3,201,4,walnut)
            if j==4: continue
            for i in range(10):
                yy=y-83+i*18
                col = colors[(i//3+j+2*s)%len(colors)]
                if j==1 or (j==3 and i<6):
                    bottle(264,yy,z+2,col)
                elif j==2:
                    for k in range(2+i%3):
                        post(266,yy,z+2+k*7,6,8,col,12)
                        post(266,yy,z+2+k*7,1,8.35,linen)
                elif s==1:
                    jar(265,yy,z+2)
                else:
                    b(268,yy,z+14,22,15,24,col)
                    b(256,yy,z+15,2,12,6,linen)
                    b(256,yy,z+6,2,14,2,brass)
    # Vintage register, brass bell, stack of ledgers and bait.
    b(128,-59,108,38,43,9,pine)
    b(132,-59,122,26,38,21,teal)
    b(132,-59,134,27,39,4,brass)
    b(118,-59,124,3,31,10,black)
    for i in range(7):
        b(116,-71+i*4,124,1,1.9,5,linen)
    for i in range(4):
        for j in range(6):
            post(111+i*3,-74+j*6,112,2,1.2,linen,8)
    for z,r,c in [(101,8,walnut),(103,7,brass),(105,6.8,gold),(112,1.55,black)]:
        post(105,-27,z,2,r,c,16)
    m.ball(105,-27,106,6.8,6.8,5.75,brass)
    for i in range(3):
        jar(122+i%2*13,45+17*i,101)
    b(121,6,101.3,27,37,1,cherry,.1)
    b(121,6,102,25,35,.6,linen,.1)
    for y in (-6,0,6,12,18):
        b(120,y,102.4,17,.4,.2,walnut,.1)
    # Right-hand fly display and divided sorting trays.
    for j in range(3):
        x = -181+j*115
        b(x,280,50,115,72,100,walnut)
        for i in range(3):
            b(x,242,49+(i-1)*29,109,4,27,honey)
            for s in (-1,1):
                b(x+s*28,238,49+(i-1)*29,15,4,3,navy)
        b(x,279,100,115,82,6,oak)
        tray(x,278,105,108,64,9,5)
        b(x,312,191,110,8,129,pine)
        for k in range(4):
            for i in range(6):
                xx=x-43+i*17
                z=147+k*29
                b(xx,306,z,15,4,23,linen)
                b(xx,303,z+8,15,2,6,colors[(i//2+k+j)%6])
                rod((xx-3,301,z-6),(xx+4,301,z+3),2,colors[(i+k+1)%5],7)
        b(x,302,259,116,31,6,walnut)
    # Left-hand rack with cork grips, reel wheels and tapered blanks.
    for z in (14,52,153):
        b(-52,-290,z,338,42,6,oak)
        b(-52,-267,z,340,5,5,walnut)
    for i in range(15):
        x = -205+i*22
        col = colors[i%5]
        post(x,-280,17,63,2.8,honey)
        post(x,-280,76,rand(160,204),[1.4,.38],navy)
        for z in (22,66,79,116,182,222):
            post(x,-280,z,3,3 if z<80 else 1.5,col)
        rod((x,-280,62),(x,-264,62),7,black,16)
        rod((x,-266,62),(x,-262,62),6.2,col,16)
        rod((x,-263,62),(x,-260,62),2.6,brass)
    # Wooden ceiling pendants with enamel shades.
    for x in (-100,87):
        for y in (-158,158):
            post(x,y,252,76,1,black)
            post(x,y,244,10,7,brass)
            post(x,y,230,17,[29,6],pine,32)
            post(x,y,228,2,29.3,brass,32)
            glow.ball(x,y,228,16,16,6,(237,151,58))

skin = (211,106,58)
hair, auburn = (55,12,4),(113,27,6)
wool = (211,165,99)

def keeper():
    # Apron over a cable-knit sweater. The head uses a separate neck pivot.
    for s in (-1,1):
        post(184,s*12,7,82,10,navy)
        m.ball(176,s*12,7,17,10,7,walnut)
    m.profile([(184,0,z,w,d) for z,w,d in [(77,15,23),(95,14,21),(111,15,21),
        (123,16,24),(130,13,24),(135,12,18),(140,9,10)]],wool,28)
    post(184,0,133,18,8,skin,22)
    for s in (-1,1):
        m.tube([(184,s*20,129),(184,s*26,123),(183,s*30,111),(177,s*32,102),
                (164,s*30,105),(152,s*26,108)],[7,10,9,9,8,7],wool,16)
        for i in range(5):
            rod((152+i*2,s*(26+i*.57),108-i*.4),(153.6+i*2,s*(26+i*.57),108-i*.4),7.6,tint(wool,.78),16)
        m.ball(144,24*s,105,10,6,4.1,skin)
        for j in range(4):
            m.ball(137+abs(j-1),s*(20.5+j*2.35),103.5,6-abs(j-1.6),1.38,1.58,skin,12)
        m.ball(143,s*18,104,4,2.4,2,skin)
        m.tube([(185,s*14,136),(177,s*14,135),(171,s*14,130),(169,s*13,115)],3,walnut)
    m.profile([(182,0,78,16,24),(182,0,100,14,22),(182,0,113,15,21),(182,0,121,16,19)],pine)
    for s in (-1,1):
        m.ball(169,13*s,121,2,2.8,2.8,brass)
        m.ball(167.5,13*s,121,1,1.4,1.4,gold)
    m.box(166,0,113,2,16,8,brass)
    m.box(164.8,0,113,.7,14,6,linen)
    for j in range(3):
        m.ball(184,0,134+4*j,16-j,20-j,5.3,red if j!=1 else peach,24)
    for i in range(10):
        y = 16+i*.18
        m.ball(166-i*.15,y,140-i*3.3,4.4-i*.19,5.4-i*.24,4.7,auburn if i%2 else hair)
    m.ball(164,18,109,3.8,4,3.4,teal)

def portrait():
    # Face towards -X, relative to the neck.
    m.ball(4,0,15,17,18.3,20,hair,32)
    m.profile([(x,0,z,w,d) for x,z,w,d in [(-5,-1,5,6),(-4,1,10,10),
        (-3,5,13.2,14),(-2,10,15,16.9),(-1,15,16,17.4),(0,23,16.3,17.5),
        (0,29,14,15),(0,34,10,11)]],skin,40)
    for s in (-1,1):
        m.ball(0,17*s,11,4,3.35,5.1,skin)
        m.ball(-1,18*s,6.8,2,1.8,2.3,gold)
        m.ball(-15.2,6.7*s,13.8,1.7,3.45,3.8,(250,220,172),24)
        m.ball(-16.64,6.28*s,13.9,1,2.32,2.91,(8,18,17),22)
        m.ball(-17.2,6.28*s,14,1,1.72,2.22,black)
        m.ball(-18.05,6.28*s-.53,15,.36,.78,.85,(255,254,232),12)
        m.tube([(-17,3.65*s,15.7),(-16.75,6.5*s,17.42),(-15.45,9*s,16.85),(-14.6,11*s,17.2)],
               [.2,.56,.58,.13],hair)
        m.tube([(-16.2,3.15*s,20),(-15.66,6.4*s,21.5),(-13.7,10*s,21.1),(-12.2,11.8*s,20)],
               [.65,1.01,.8,.24],hair)
        # Cheek freckles and curled side locks.
        for j in range(3):
            y = (8+j*1.35)*s
            m.ball(-2-15*sqrt(1-(y/16.9)**2),y,8.7+j%2,.39,.39,.39,(109,32,12),8)
        m.tube([(-3,s*16,29),(-8,s*16,23),(-7,17*s,16),(-5,s*17.6,10),(-6,s*17,4)],
               [5,4,3.3,2,.25],auburn,14)
    m.ball(-16.55,0,10.05,2.8,2.5,2.2,(205,84,38),22)
    m.tube([(-15.6,-5,6.6),(-16.35,-3,5.05),(-16.65,0,4.6),(-16.35,3,5.05),(-15.6,5,6.6)],
           [.27,.57,.65,.57,.27],(75,10,6))
    for j in range(5):
        m.ball(-11-j*.65,-12+j*4,25+j*.9,4.6,5,5.5,auburn,16)
    m.profile([(1,0,z,r,r*1.06) for z,r in [(25,18),(31,20),(38,18),(43,12),(46,6)]],teal,36)
    post(1,0,26,8,20.8,pine,36)
    for a in angles(40):
        post(1+20.4*cos(a),20.4*sin(a),26,8,1.37,teal,8)
    post(1,0,34,2,20.1,linen,36)
    post(1,0,36,1.7,19.65,peach,36)
    m.ball(1,0,49,6.8,7,6.8,linen,18)
    m.box(-20.9,0,30,1.4,9,6.5,honey)
    m.box(-21.7,0,30,.5,6.4,1.3,linen)

def sign():
    # Local +X faces out above the entrance. Brass trim and inset lettering.
    b = m.box
    b(0,0,0,10,207,47,walnut)
    b(5,0,0,3,202,43,brass)
    b(7,0,0,3,197,38,pine)
    # Five pixels across, seven high.
    rows={"T":[31,4,4,4,4,4,4],"A":[14,17,17,31,17,17,17],"C":[15,16,16,16,16,16,15],
          "K":[17,18,20,24,20,18,17],"L":[16,16,16,16,16,16,31],"E":[31,16,16,30,16,16,31],
          "S":[15,16,16,14,1,1,30],"H":[17,17,17,31,17,17,17],"O":[14,17,17,17,17,17,14],
          "P":[30,17,17,30,16,16,16]}
    for i,ch in enumerate("TACKLE SHOP"):
        for j,bits in enumerate(rows.get(ch,[])):
            for k in range(5):
                if bits & (16>>k):
                    b(9,(32-i*6-k)*2.8,(3-j)*3.2,1.7,2.87,3.26,linen if i<6 else gold)

if __name__ == "__main__":
    m,glow=Mesh(),Mesh()
    planks()
    furniture()
    m.save("TackleShop")
    glow.save("ShopLights")
    for name,build in [("ShopKeeper",keeper),("ShopPortrait",portrait),("ShopSign",sign)]:
        m=Mesh()
        build()
        m.save(name)
