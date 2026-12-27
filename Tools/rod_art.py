"""First-person ice tackle. Dimensions in cm, X runs from grip to tip."""
from math import sin, cos, pi, tau
from copy import deepcopy
import numpy as np


def unit(v):
    return v / np.linalg.norm(v)


def build(Mesh, upgraded=False):
    navy = (6, 14, 24)
    cloth = (11, 33, 48)
    rubber = (4, 7, 10)
    steel = (99, 142, 158)
    brass = (226, 105, 18)
    gold = (251, 169, 50)
    cork = (180, 95, 39)
    toast = (92, 40, 13)
    cream = (231, 210, 149)
    red = (147, 20, 7)
    orange = (210, 44, 9)
    rust = (79, 10, 5)
    if upgraded:
        navy, cork, toast = (3,24,28), (3,89,82), (3,34,39)
        orange, gold = (11,169,149), (245,177,49)
    X,Y,Z = np.eye(3)
    m = Mesh()

    def v(p,c):
        return m.vert(p*.01, c)

    def skin(rings, closed=False):
        for a,b in zip(rings,rings[1:]):
            m.link(a,b)
        if closed:
            m.link(rings[-1],rings[0])
        else:
            for cap in (rings[0][::-1],rings[-1]):
                for i in range(2,len(cap)):
                    m.f.append((cap[0],cap[i-1],cap[i],0))

    def tube(points, widths, color, sides=16, axis=Z):
        # Transport a perpendicular around each bend for round hose and seams.
        pts = np.array(points,dtype=float)
        rings = []
        u = axis
        for i,p in enumerate(pts):
            d = unit(pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)])
            if abs(np.dot(d,u))>.98:
                u = X if abs(d[0])<.9 else Y
            b = unit(np.cross(d,u))
            u = np.cross(b,d)
            radius = widths[i] if isinstance(widths,list) else widths
            rings.append([v(p+radius*(u*cos(a)+b*sin(a)),color)
                          for a in (tau*j/sides for j in range(sides))])
        skin(rings)

    def lathe(origin, direction, profile, color, sides=32):
        u = Z if abs(direction[2])<.9 else X
        b = np.cross(direction,u)
        rings = [[v(origin+direction*t+(u*cos(a)+b*sin(a))*r,color)
                  for a in (tau*j/sides for j in range(sides))] for t,r in profile]
        skin(rings)

    def disc(origin,direction,t,h,r,c,sides=32):
        bevel = min(.14,h*.22,r*.15)
        lathe(origin,direction,[(t,r-bevel),(t+bevel,r),(t+h-bevel,r),(t+h,r-bevel)],c,sides)

    def torus(center,n,r,w,c):
        u = Z if abs(n[2])<.9 else X
        b = np.cross(n,u)
        rings = []
        for i in range(40):
            a = tau*i/40
            radial = cos(a)*u+sin(a)*b
            rings.append([v(center+(r+w*cos(t))*radial+w*sin(t)*n,c)
                          for t in (tau*j/10 for j in range(10))])
        skin(rings,True)

    def shaft(t,h,r,c):
        disc(X*0,X,t,h,r,c)

    # Cork grip, reel seat, graphite blank, metallic ferrules.
    shaft(-14,41,1.39,navy)
    for start,length in [(-13,19),(15,14)]:
        lathe(X*0,X,[(start,1.5),(start+.45,1.9),(start+length-.38,1.78),
                     (start+length,1.55)],cork)
        for i in range(length-1):
            t = start+.8+i
            shaft(t,.058,1.915-.12*(t-start)/length,toast if upgraded or i%4==0 else (145,68,22))
        for t in (start-.18,start+length):
            shaft(t,.23,1.78,brass)
    if upgraded:
        for t in (19,20,26,27):
            shaft(t,.42,1.97,gold)
    shaft(-14.6,1.55,2.1,rubber)
    for t in (6.4,13.4,29.3):
        shaft(t,1.2,1.58,navy)
        shaft(t+.1,.24,1.61,gold)
    for i in range(9):
        shaft(7.7+i*.56,.22,1.46,steel if i in (0,8) else rubber)
    lathe(X*0,X,[(30,.96),(31,.71),(62,.44),(91,.23)],(5,20,28))
    shaft(30.42,1.5,.87,orange)
    shaft(31.95,.36,.78,cream)

    # Inline reel tilted towards the angler. The spool is a separate moving mesh.
    axle = np.array([10.3,0,-6.8])
    tube([(10,0,-.8),(10.2,0,-3.1),(10.3,1.8,-5.7)],.81,navy)
    disc(axle,Y,-1.9,4.35,4.52,navy,48)
    disc(axle,Y,2.2,.43,4.2,brass,48)
    torus(axle-1.89*Y,Y,4.52,.25,gold)
    # Line threaded beneath each guide, ending at (91,0,-.9).
    prev = (11.,0.,-9.)
    for t,r,drop in [(37,.69,2.4),(50,.58,1.94),(65,.48,1.49),(79,.36,1.13),(91,.25,.9)]:
        shaft(t-1.36,1.65,r+.11,orange)
        shaft(t-1.57,.22,r+.10,cream)
        shaft(t+.29,.21,r+.09,gold)
        eye = (t,0,-drop)
        torus(np.array(eye),X,.32+.43*(91-t)/54,.102,steel)
        tube([(t-1.15,0,-r),(t,0,-drop+.38)],.10,steel,8)
        tube([prev,eye],.059,cream,8)
        prev = eye
    m.save("AnglerRod2" if upgraded else "AnglerRod")
    m = Mesh()
    # Pivot at spool centre, local Y is the axle.
    o = X*0
    disc(o,Y,-2.16,.41,4.16,brass,48)
    disc(o,Y,-2.35,.27,3.8,(4,81,78) if upgraded else (68,31,9),48)
    torus(o-2.36*Y,Y,3.7,.11,gold)
    for i in range(10):
        p = (cos(i*tau/10)*X+sin(i*tau/10)*Z)*2.84
        disc(p,Y,-2.407,.09,.57,rubber,16)
    disc(o,Y,-2.65,.36,1.86,brass)
    disc(o,Y,-2.99,.40,1.22,navy)
    tube([(0,-3,0),(2,-3.37,-1.4),(2.86,-3.56,-2.3)],.36,steel)
    disc(o,Y,-3.4,.51,.63,gold)
    disc(2.86*X-2.3*Z,Y,-5.8,2.37,.68,rubber)
    disc(2.86*X-2.3*Z,Y,-5.91,.22,.59,brass)
    m.save("AnglerSpool2" if upgraded else "AnglerSpool")
    if upgraded:
        return

    # Sculpted mitten shells with a rounded finger pocket wrapping the cork,
    # separate thumb, dark palm panel, piping, knitted cuff and padded sleeve.
    def mitten(grip,side):
        nonlocal m
        m = Mesh()
        # Sweep from the elbow through the wrist towards the wrapped fingers.
        direction = unit(np.array([-.91,.24,-.56]) if side==1 else np.array([-.21,-1.,-.34]))
        wrist = np.array([grip-3,side*6.4,-3.7])
        u = unit(np.cross(direction,Z))
        b = np.cross(direction,u)
        def band(profile,c,fold=0):
            rings = []
            for t,r in profile:
                p = wrist+direction*t
                rings.append([v(p+(u*cos(a)+b*sin(a))*(r+fold*cos(24*a)),c)
                              for a in (tau*i/96 for i in range(96))])
            skin(rings)
        band([(6,5.25),(7,6.6),(10,7.15),(11,6.94),(13,7.7),(19,8.35),
              (20,7.9),(22,8.55),(29,9.3),(30,8.9),(32,9.52),(58,10.3)],cloth,.07)
        for t,r in [(10.5,7.11),(20,8.14),(30,9.14)]:
            band([(t-.27,r),(t,r+.11),(t+.27,r)],navy)
        band([(-1,4.74),(0,5.62),(6,6.13),(7,5.96)],navy,.11)
        for t,w,c in [(.15,.43,orange),(1,.32,cream),(4.9,.37,cream),(5.6,.68,orange)]:
            band([(t,5.76+.08*t),(t+w,5.76+.08*(t+w))],c,.095)
        # Fair Isle diamonds around each cuff.
        for j in range(20):
            def stitch(t,k):
                a = tau*(j+k)/20
                return v(wrist+direction*t+(u*cos(a)+b*sin(a))*(6+.079*t),cream)
            m.quad(stitch(3,-.48),stitch(4.5,0),stitch(3,.48),stitch(1.5,0),0)
        # Palm from wrist to a soft closed fist with thumb laid over the grip.
        def pos(a,h,z):
            return np.array([grip+a,side*h,z])
        def shell(sections,color):
            rings = []
            for dx,h,z,ry,rz in sections:
                rings.append([v(pos(dx,h+side*ry*cos(a),z+rz*sin(a)),color)
                              for a in (tau*i/32 for i in range(32))])
            skin(rings)
        shell([(-6,4,-3,.5,.5),(-5.1,3.7,-2.3,2.9,3.2),(-3.6,2.36,-1.4,4.35,4.68),
               (-.9,1.27,-.82,5.25,5.53),(2,.82,-.5,5.46,5.5),(4.66,.53,-.42,4.22,4.8),
               (5.7,.48,-.4,2.5,3.37),(6.1,.48,-.4,.48,.9)],red)
        tube([wrist+direction*.9,pos(-2,4.8,-2.83),pos(.6,3,-1.5)],
             [4.88,5.03,4.32],red,32)
        shell([(-4,-.54,-1.7,.3,.7),(-3,-1.3,-1.48,2.51,3.13),
               (0,-2.12,-1.21,2.83,3.56),(3,-2.22,-1.02,2.85,3.75),
               (5.15,-1.67,-1,2.25,3.18),(5.92,-.91,-.96,.79,1.58)],rubber)
        # Thumb and cuff piping.
        path = [pos(-4,5.23,-.4),pos(-3.6,4.25,2.4),pos(-2.31,2.32,4.11),
                pos(.3,.08,4.26),pos(2.58,-.87,3.48),pos(3.44,-1.14,2.97)]
        tube(path,[2.1,2.59,2.37,2.22,1.79,.58],orange,24)
        tube([p+Z*r for p,r in zip(path[1:],[2.5,2.36,2.24,1.77,.57])],.094,toast,8)
        tube([pos(-4,6.2,1.23),pos(-.85,5.25,2.86),pos(1.99,4.4,3.69),
              pos(4.12,2.86,3.91),pos(5.5,1.46,3.06)],.16,rust,8)
        m.save("RightMitten" if side==1 else "LeftMitten")
    mitten(0,1)
    mitten(21.3,-1)

    # A one-metre length of line, stretched between the moving endpoints.
    m = Mesh()
    tube([o,100*X],.115,(8,26,34),8)
    m.save("FishingLine")
    m = Mesh()
    lathe(o,Z,[(-3.55,.27),(-2.01,.67),(-1.72,1.31),(-.83,1.99),(.03,2.1)],cream)
    lathe(o,Z,[(.02,2.1),(.41,2.12),(1.72,1.35),(2.2,.43),(4.83,.29)],orange)
    disc(o,Z,-.27,.45,2.16,rubber)
    disc(o,Z,3.83,.94,.33,gold)
    disc(o,Z,-4.39,1.33,.33,rubber)
    m.save("FishingFloat")
    m = Mesh()
    torus(o,Y,.43,.14,steel)
    hook = [o,-4.3*Z]
    hook += [(1.74+1.74*cos(a))*X+(-4.3+1.74*sin(a))*Z
             for a in (pi+pi*j/16 for j in range(1,17))]
    hook += [3.46*X-3.45*Z,3.04*X-2.52*Z]
    tube(hook,[.17]*(len(hook)-2)+[.12,.025],steel,10)
    tube([3.06*X-2.62*Z,2.72*X-3.45*Z],[.079,.012],steel,8)
    disc(o,Z,-2.62,1.81,.69,gold)
    bare_hook = deepcopy(m)
    # Curled bait threaded on the shank.
    tube([(0,0,-1.7),(-.9,0,-2.42),(-1.32,-.21,-3.8),(-.56,-.39,-4.9),
          (.9,-.35,-5.7),(1.32,-.41,-6.79),(.47,-.5,-7.7),(-.43,-.5,-7.26)],
         [.3,.64,.65,.6,.54,.49,.33,.16],(238,41,20),14)
    m.save("BaitedHook")

    # Alternate tackle uses exactly the same line attachment and hook point.
    m = deepcopy(bare_hook)
    for dx,dz in [(0,-3.35),(.21,-4.72),(1.54,-5.64)]:
        p = dx*X-.25*Y+dz*Z
        lathe(p,Z,[(-.74,.44),(-.38,.85),(.36,.92),(.72,.58)],(250,134,5),16)
        disc(p,Z,.6,.18,.61,(255,207,36),16)
    m.save("CornHook")

    m = deepcopy(bare_hook)
    tube([(0,-.3,-2.55),(-1.36,-.3,-3.1),(-1.78,-.32,-4.6),(-1.29,-.31,-6.1),
          (.18,-.34,-7.03),(1.57,-.3,-6.8)],[.42,.96,1,.75,.49,.21],(255,60,37),16)
    for dx,dz,r in [(-1.44,-3.48,.93),(-1.71,-4.78,.98),(-1.22,-6.05,.74)]:
        torus(dx*X-.31*Y+dz*Z,Z,r,.095,(255,172,111))
    for sign in (-1,1):
        tube([(1.47,-.3,-6.8),(2.14,-.3,-6.64+sign*.45)],[.36,.19],(248,37,34),10)
        tube([(-.46,-.3,-2.8),(.2,-.25,-2.21),(1.5,-.4,-2.4+sign*.48)],.06,(251,136,68),8)
        disc(-.84*X-3.1*Z,Y,sign*.91-.11,.22,.21,rubber,12)
    m.save("ShrimpHook")

    for name,back,w,length in [("MinnowHook",(21,144,122),1.02,6.6),
                                ("AnchovyHook",(24,55,142),.79,8.5)]:
        m = deepcopy(bare_hook)
        p = np.array([-.31,-.23,-2.47])
        axis = unit(-Z-.18*X)
        side = unit(X-.18*Z)
        rings = []
        for t,r in [(0,.12),(.09,.63),(.26,1),(.48,.91),(.72,.53),(.84,.24)]:
            ring = []
            for i in range(20):
                a = tau*i/20
                c = back if cos(a)<-.14 else (90,165,175) if cos(a)<.26 else (201,219,207)
                ring.append(v(p+t*length*axis+w*r*(side*cos(a)-.7*Y*sin(a)),c))
            rings.append(ring)
        skin(rings)
        for sign in (-1,1):
            tube([p+length*.81*axis,p+length*.93*axis+sign*.56*side,
                  p+length*axis+sign*1.03*side],[.22,.34,.06],back,10)
            eye = p+axis*(length*.14)
            disc(eye,Y,sign*.57*w-.09,.18,.3,cream,16)
            disc(eye,Y,sign*.69*w-.08,.16,.18,rubber,14)
        m.save(name)

    # Yellow perch hanging from the lip. The nose is the pivot, dorsal side +Y.
    m = Mesh()
    olive, jade, stripe = (37,57,20), (89,113,36), (10,30,20)
    yellow, belly, fin = (221,154,31), (230,223,160), (213,47,5)
    def blend(a,b,t):
        return tuple(round(x+(y-x)*t) for x,y in zip(a,b))
    # Distance along the fish, half thickness, half depth and lateral offset.
    profile = [(0,.53,.74,-.55),(1,1.05,1.58,-.32),(3,1.78,2.52,0),
               (5,2.29,3.21,.06),(8,2.69,3.97,.14),(10,2.7,4.01,.22),
               (13,2.52,3.75,.29),(16,2.08,3.01,.34),(19,1.45,2.13,.37),
               (22,.76,1.31,.45),(23,.58,1.17,.43)]
    rings = []
    for i, (start,w,h,off) in enumerate(profile[:-1]):
        end,w2,h2,off2 = profile[i+1]
        for t in np.linspace(0,1,int(5*(end-start))+1,endpoint=i==len(profile)-2):
            d = start+(end-start)*t
            ring = []
            for a in np.linspace(0,-tau,44,endpoint=False):
                s = sin(a)
                c = blend(olive,jade,min(1,(1-s)*2.1))
                c = blend(c,yellow,max(0,min(1,.9-s*1.6)))
                c = blend(c,belly,min(1,max(0,-s*1.7-.41)))
                if 6.1<d<22:
                    band = abs(((d+.5*s-7.5)/2.8+.5)%1-.5)
                    c = blend(c,stripe,max(0,min(.96,(.16+.13*s-band)*8,(s+.49)*4)))
                ring.append(v(np.array([(w+t*(w2-w))*cos(a),off+t*(off2-off)+s*(h+t*(h2-h)),-d]),c))
            rings.append(ring)
    skin(rings)
    for sign in (-1,1):
        n = X*sign
        eye = n*1.62+Y*.53-Z*3.1
        disc(eye,n,-.36,.62,.86,olive)
        disc(eye,n,.24,.14,.71,gold)
        disc(eye,n,.37,.11,.48,rubber)
        disc(eye+Y*.19+Z*.16,n,.48,.04,.14,cream,12)
        tube([n*w+Y*y-Z*d for d,w,y in [(4.6,1.31,2.1),(5.4,2.18,1.4),
              (5.8,2.49,.18),(5.5,2.29,-1.3),(4.1,1.25,-2.14)]],.095,olive,10)
        tube([n*.47-Y*.9,n*.94-Y*1.02-Z*.96,n*1.28-Y*1.08-Z*1.97],.1,stripe,10)
    # Thin, tapered fins with contrasting rays. Coordinates are depth and height.
    def fan(root,edge,base,tip,x=0):
        def point(pair,side=0):
            d,h = pair
            return np.array([x+side,h,-d])
        rows = []
        for p,q in zip(root,edge):
            rows.append([v(point(p,-.13),base),v(point(p,.13),base),
                         v(point(q,.03),tip),v(point(q,-.03),tip)])
            tube([point(p),point(q)],[.15,.048],base,8)
        if np.cross(point(root[0],.1)-point(root[0]),point(edge[0])-point(root[0])).dot(
                point(root[-1])-point(root[0])) < 0:
            rows.reverse()
        skin(rows)
    fan([(6.5+i*1.05,3.35) for i in range(9)],
        [(6.6,4),(8.2,6.45),(9.7,6.23),(11,6.39),(12.3,5.82),(13.5,5.9),
         (14.6,5.15),(15.3,4.67),(15.8,3.2)],jade,olive)
    fan([(16+i,2) for i in range(5)],[(16,3.5),(18.3,4.48),(19,4.14),(20,3.67),(20.5,2.1)],jade,yellow)
    fan([(22,.45+.25*i) for i in range(-4,5)],
        [(28.5,-4),(28.3,-2.72),(27.5,-1.6),(26.5,-.4),(26,.5),
         (26.5,1.4),(27.5,2.6),(28.3,3.8),(28.5,4.86)],orange,toast)
    fan([(15+i,-1.92) for i in range(4)],[(15,-3),(18,-4.43),(19.8,-4.25),(19,-1.8)],fin,orange)
    for sign in (-1,1):
        fan([(6.2,-1),(7,-.31),(7.7,.1)],[(10.4,-3.72),(11.6,-2.82),(10,-1)],fin,brass,2.31*sign)
    m.save("Perch")
