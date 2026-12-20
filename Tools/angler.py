"""Anglerfish head, lantern and paired fins for the shared Blender fish rig."""
from math import sin, cos, pi, tau
import numpy as np
from mathutils import Vector


def sculpt(vertex,join,faces,ball,fin,section,skin):
    def tube(points,radii,color,groups,sides=8):
        # Transport the cross section around bends without spinning it.
        path = list(map(Vector,points))
        axis = Vector((0,1,0))
        for j,p in enumerate(path):
            direction = (path[min(j+1,len(path)-1)]-path[max(0,j-1)]).normalized()
            if abs(axis.dot(direction))>.99:
                axis = direction.orthogonal()
            normal = direction.cross(axis).normalized()
            axis = normal.cross(direction)
            row = [vertex(p+(axis*cos(a)+normal*sin(a))*radii[j],color,groups[j])
                   for a in np.arange(sides)*tau/sides]
            if j:
                join(prev,row)
            else:
                faces.append(row[::-1])
            prev = row
        faces.append(row)

    def shell(d,a):
        w,h,c = section(d)
        sweep = max(0,1-d/13)*cos(a)**2
        return Vector((d+7.9*sweep,w*cos(a),c+h*sin(a)-1.25*sweep))

    def weight(d,a):
        if d>=11:
            return skin(d)
        jaw = min(1,max(0,-sin(a)*2.8))*max(0,1-(d/9)**1.5)
        return {"Lip":1-jaw,"Jaw":jaw}

    angles = np.arange(64)*tau/64
    for j,d in enumerate(np.linspace(0,24.1,83)):
        row = []
        for a in angles:
            p = shell(d,a)
            row.append(vertex(p,(.012+.976*p.x/24.1,.265+.245*sin(a)),weight(d,a)))
        if j:
            join(prev,row)
        prev = row
    faces.append(row)

    # Recessed palate. The inside follows the same hinge as the lower lip.
    for j,t in enumerate(np.linspace(0,1,18)):
        row = [vertex(shell(0,a).lerp(Vector((8.7,0,-3.85)),t*.98)
                      +Vector((-1.4*sin(t*pi),0,0)),11,weight(t*9,a)) for a in angles]
        if j:
            join(row,prev)
        prev = row
    faces.append(row[::-1])

    # Stagger the two sets of hooked ivory teeth.
    for sign in (-1,1):
        arc = np.linspace(0,pi,65)*sign
        tube([shell(0,a) for a in arc],[.31+.075*(sign<0)+.05*abs(sin(a)) for a in arc],
             7,[weight(0,a) for a in arc],12)
        tube([shell(0,a)+Vector((-.17,0,.19*sign)) for a in arc],
             [.11+.075*abs(sin(a)) for a in arc],10,[weight(0,a) for a in arc])
        for i,k in enumerate(np.linspace(-.91,.91,19 if sign>0 else 18)):
            a = sign*np.arccos(k)
            root = shell(0,a)
            length = (.52+2.03*sin(a)**2)*(.74 if i%2 else 1)
            t = np.linspace(0,1,6)
            tube([root+Vector((.12+.48*f*f,-.34*k*f,-sign*length*f)) for f in t],
                 .018+(.135+.13*abs(sin(a)))*(1-t)**1.22,3,[weight(0,a)]*len(t))

    for side,tag in [(-1,"L"),(1,"R")]:
        def flank(d,s,lift=0):
            a = np.arcsin(s)
            p = shell(d,a if side>0 else pi-a)
            p.y += side*lift
            return p

        # Raised sockets, amber irises and two pin lights on each pupil.
        center = flank(2.65,.78,.08)
        for out,r,depth,color in [(0,1.52,.83,1),(.38,1.29,.69,0),(.62,1.07,.62,5),
                                    (.83,.88,.48,2),(.94,.77,.49,4)]:
            ball(center+Vector((0,out*side,0)),(r,depth,r),color,slices=24)
        for dx,dz,r in [(-.23,.32,.195),(.25,-.18,.085)]:
            ball(center+Vector((dx,1.365*side,dz)),(r,)*3,6)
        t = np.linspace(0,1,22)
        tube([center+Vector((-1.43+3.18*f,side*(.29-.51*f),.46+.78*sin(f*pi*.9))) for f in t],
             .06+.32*np.sin(pi*t),7,["Lip"]*len(t))
        for j in range(3):
            s = np.linspace(-.58,.63,23)
            tube([flank(5.2+j*1.72-3.1*a*a,a,.06) for a in s],
                 .04+.12*np.sin(np.linspace(0,pi,len(s))),1,["Gill"+tag]*len(s))
        for j,d in enumerate(np.linspace(2.9,22.9,16)):
            h = .32+.115*sin(d*.41)
            r = (.19 if j%3 else .29)*(1-.48*j/16)
            ball(flank(d,h,.015),(r,.62*r,r),8,skin(d),slices=10)
            ball(flank(d+.4,h+.105,.015),(r*.39,)*3,10,skin(d),slices=8)
        fin([(12,side*4.32,-1.01),(12.47,side*4.48,-2.62)],
            [(14.7,side*6.28,.22),(17.92,side*7.42,.09),(19,side*7.34,-1.3),
             (18.7,side*7.08,-2.9),(16.81,side*6.54,-4.55),(14.6,side*5.77,-4.7)],
            2,"Fin"+tag,12)

    # Arched illicium with a second hinge above the teardrop.
    curve,groups,radii = [],[],[]
    for t in np.linspace(0,1,45):
        curve.append((.7+3.9*cos(pi*t),0,5.48+4.92*sin(pi*t)-1.69*t**4))
        blend = min(1,max(0,(t-.37)/.32))
        groups.append({"Stalk":1-blend,"Lantern":blend})
        radii.append(.18+.34*(1-t)**6+.17*t**9)
    tube(curve,radii,7,groups,12)
    ball((-3.2,0,3.98),(.53,.53,.73),14,"Lantern")
    ball((-3.2,0,3.19),(.95,.95,1.13),15,"Lantern",24)
