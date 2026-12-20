"""Blender fish builder. Run directly for the original perch or via school.py."""
import sys
import bpy
import numpy as np
from math import cos, sin, tau, radians
from mathutils import Vector
from pathlib import Path

project = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(project / "Tools"))
from fish_species import species, pattern, rgb

key = globals().get("species_key","Perch")
spec = species[key] if key!="Perch" else None
scale = spec.cm/30 if spec else 1
out = project / "Saved" / key
art = project / "Art"
for folder in (out, art):
    folder.mkdir(parents=True, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = "METRIC"
scene.unit_settings.scale_length = .01
scene.render.fps = 30
scene.frame_start = 1
bpy.context.preferences.filepaths.save_version = 0

# Cross sections from lip to caudal peduncle. Use the same profile to fit
# the operculum, lateral line, fin bases, cheek and eye sockets to the skin.
profile = np.array(spec.body if spec else [
    (0,.30,.15,.00), (.32,.72,.52,.06), (1,1.08,1.01,.20),
    (2,1.43,1.58,.40), (3,1.72,2.14,.55), (4.6,2.02,2.85,.56),
    (6.2,2.22,3.55,.55), (8,2.33,3.98,.49), (10.5,2.29,4.14,.42),
    (13,2.08,3.96,.32), (15.5,1.77,3.39,.24), (18,1.39,2.63,.19),
    (20.6,1.01,1.71,.19), (22.5,.65,1.12,.20), (23.7,.49,1.02,.21),
    (24.5,.32,1.12,.21)])
length = profile[-1,0]


def section(x):
    return [float(np.interp(x, profile[:,0], col)) for col in profile.T[1:]]


def cheek(x, z, side, lift=.03):
    w, h, c = section(x)
    return (x, side*(w*max(0, 1-((z-c)/h)**2)**.5 + lift), z)


# A single atlas keeps the entire fish in one draw section. Body UVs use
# relative height for both flanks, with fins and detail swatches above.
palette = ["181624","392b21","efd789","fffad5","090e14","ef9522","fffef6",
           "c49348","65582d","775042","d49f5e","372524","b3a145","fff2b6"]
if spec:
    palette[2],palette[5],palette[10] = spec.rim,spec.iris,spec.rim
    palette[13] = spec.colors.split()[0]
    palette[12] = spec.colors.split()[3]
if key=="Angler":
    palette = "170f24 402237 ef9660 fff3cb 070a19 fdb45b fffef6 904352 75e6d3 a74754 c87158 2a1025 6f2940 e39b75 32889d b6fff3".split()
size = 1024
atlas = np.zeros((size,size,4), np.float32)
atlas[:,:,3] = 1
v,u = np.mgrid[0:size,0:size]/size
x = (u-.012)*length/.976
z = (v-.265)/.245
rng = np.random.default_rng(42)
grain = rng.normal(0,1,(size,size))


def ramp(t, colors):
    return np.stack([np.interp(t,np.linspace(0,1,len(colors)),col)
                     for col in np.array(colors).T],axis=-1)


def mix(a, b, weight):
    return a+(b-a)*np.clip(weight,0,1)[...,None]


def paint():
    if spec:
        body = pattern(key,spec,x,z,grain,ramp,mix)
    else:
        body = ramp(.5+.5*z, [(248,231,201),(255,237,177),(248,184,47),
                              (211,159,38),(161,149,47),(102,111,40),(44,65,41),(18,39,34)])
        body = mix(body, [181,150,86], (6.4-x)*.28)
        ripple = .03*np.sin(23*z+2*x)+.024*np.cos(61*z-x)+.007*grain
        for i, (pos, width, end) in enumerate([(6.5,.62,.06),(9.1,.98,-.38),
                (12.1,.88,-.24),(15,.91,-.44),(17.93,.75,-.33),(20.55,.64,-.39),(22.97,.41,-.38)]):
            edge = np.abs(x-pos+.33*z+.17*np.sin(z*4+i)+ripple)
            fade = (z-end)/(1-end)
            band = (width*(.36+.72*fade)-edge)*5+.55
            body = mix(body,[19,36,23],.89*np.clip(band,0,1)*np.clip(fade*5,0,1))
        # Imbricated scallops with a bright lower edge and a dim upper edge.
        row = z*13+.63*np.sin(x*.29)
        arc = (x*2.85+np.floor(row)*.5+1.23*((row%1)-.5)**2)%1
        relief = 14*np.exp(-((arc-.85)/.09)**2)-20*np.exp(-((arc-.07)/.13)**2)
        body += ((relief+grain*5)*np.clip(x-5,0,1)+grain*3)[...,None]
        line = z-.20-.095*np.sin(x*.21)
        body += (np.exp(-(line/.015)**2)*np.clip(x-6,0,1)*(20+20*np.cos(x*21)))[...,None]

    atlas[:,:,:3] = body
    for i, colors in enumerate([
        [(118,103,48),(178,166,82),(137,135,70),(74,77,49)],
        [(167,77,20),(248,121,19),(225,58,14),(125,30,14)],
        [(156,100,30),(245,173,46),(225,106,13),(123,74,25)]]):
        start = 544+i*128
        t = v[start:start+128]*8-start/128
        s = u[start:start+128]
        rays = (s*12)%1
        fin = ramp(t,rgb(spec.fins) if spec else colors)
        fin += (40*np.exp(-((rays-.16)/.09)**2)-43*np.exp(-((rays-.89)/.13)**2)
                +grain[start:start+128]*5+9*np.sin(t*35+s*5))[...,None]
        if key in ("Pike","Zander"):
            fleck = np.sin(s*78+t*3)+np.cos(t*23+s*5)
            fin = mix(fin,[30,33,25],np.clip((fleck-1.11)*1.3,0,.92))
        if not spec and i == 0:
            spot = ((s-.84)/.105)**2+((t-.72)/.28)**2
            fin = mix(fin,[21,27,19],np.clip(5-spot*4,0,1))
        atlas[start:start+128,:,:3] = fin
    for i, color in enumerate(palette):
        atlas[936:,i*64:(i+1)*64,:3] = list(bytes.fromhex(color))
    atlas[:,:,:3] = np.clip(atlas[:,:,:3]/255,0,1)
    image = bpy.data.images.new("T_"+key,size,size,alpha=False)
    image.pixels.foreach_set(atlas.ravel())
    image.filepath_raw = str(out/("T_"+key+".png"))
    image.file_format = "PNG"
    image.save()
    image.pack()
    mat = bpy.data.materials.new(key)
    mat.use_nodes = True
    tex = mat.node_tree.nodes.new("ShaderNodeTexImage")
    tex.location = (-460,340)
    tex.image = image
    shader = mat.node_tree.nodes.get("Principled BSDF")
    mat.node_tree.links.new(tex.outputs["Color"],shader.inputs["Base Color"])
    shader.inputs["Roughness"].default_value = .33
    return mat


material = paint()
rig = bpy.data.objects.new("Armature", bpy.data.armatures.new(key+"Rig"))
scene.collection.objects.link(rig)
bpy.context.view_layer.objects.active = rig
rig.select_set(True)
bpy.ops.object.mode_set(mode="EDIT")


def bone(name, base, parent=None):
    b = rig.data.edit_bones.new(name)
    b.head = Vector(base)*scale
    b.tail = (Vector(base)+Vector((1.5,0,0)))*scale
    if parent:
        b.parent = rig.data.edit_bones[parent]


spine = [0,5.5,9,12.5,16,19,21.8,24]
names = ["Lip","Neck","Back","Spine","Waist","Tail","Peduncle","Fan"]
if spec:
    _,_,gill,hinge,pelvis = spec.head
    if key=="Eel":
        names = ["Lip","Neck"]+["Spine%02d"%i for i in range(13)]+["Fan"]
    spine = [0]+list(np.linspace(gill-.28,length-.64,len(names)-1))

for i,(x,name) in enumerate(zip(spine,names)):
    bone(name,(x,0,0),names[i-1] if i else None)
if spec:
    def nearest(x):
        return names[max(i for i,d in enumerate(spine) if d<=x)]

    bone("Jaw",(hinge,0,-4.6 if key=="Angler" else -.25),"Lip")
    if key=="Angler":
        bone("Stalk",(4.6,0,5.6),"Lip")
        bone("Lantern",(.3,0,10.4),"Stalk")
    crest = spec.dorsal[0][0]
    bone("Crest",(crest,0,sum(section(crest)[1:])),nearest(crest))
    for side,tag in [(-1,"L"),(1,"R")]:
        bone("Gill"+tag,cheek(gill*.74,0,side),"Lip")
        bone("Fin"+tag,cheek(gill+.47,0,side),"Neck")
        if pelvis:
            w,h,c = section(pelvis)
            bone("Pelvic"+tag,(pelvis,side*.3*w,c-.84*h),nearest(pelvis))
        if key in ("Beluga","Catfish","Carp"):
            bone("Barbel"+tag,(1,side*section(1)[0],-.15),"Lip")
else:
    bone("Jaw",(2.5,0,.06),"Lip")
    bone("Crest",(8.3,0,4.2),"Back")
    for side,tag in [(-1,"L"),(1,"R")]:
        bone("Gill"+tag,(4.2,side*1.93,.5),"Lip")
        bone("Fin"+tag,(6.5,side*2.1,-.28),"Neck")
        bone("Pelvic"+tag,(7.3,side*.8,-2.8),"Neck")

bpy.ops.object.mode_set(mode="OBJECT")

verts, faces, coords, weights = [],[],[],[]


def skin(x):
    centers = [0]+[p+1.4 for p in spine[1:]]
    s = np.interp(x,centers,range(len(names)))
    k = int(s)
    if k==len(names)-1:
        return {names[k]:1}
    return {names[k]:1-s+k,names[k+1]:s-k}


def vertex(p, uv, group=None):
    verts.append(p)
    coords.append(((uv+.5)/16,.96) if isinstance(uv,int) else uv)
    weights.append({group:1} if isinstance(group,str) else group or skin(p[0]))
    return len(verts)-1


def join(a,b,loop=True):
    for i in range(len(a)) if loop else range(1,len(a)):
        faces.append((a[i-1],a[i],b[i],b[i-1]))


def ball(center, radii, color, group="Lip", slices=16):
    rings = 16 if slices>=24 else 8
    for j in range(rings+1):
        a = (j/rings-.5)*3.135
        row = []
        for i in range(slices):
            b = i*tau/slices
            offset = Vector((cos(a)*cos(b),cos(a)*sin(b),sin(a)))
            row.append(vertex(Vector(center)+offset*Vector(radii),color,group))
        if j:
            join(prev,row)
        else:
            faces.append(row[::-1])
        prev = row
    faces.append(row)


def cord(path,r,color,group):
    for j,p in enumerate(path):
        axis = (Vector(path[min(j+1,len(path)-1)])-Vector(path[max(0,j-1)])).normalized()
        a = axis.orthogonal().normalized()
        b = axis.cross(a)
        row = [vertex(Vector(p)+(a*cos(i*tau/6)+b*sin(i*tau/6))*r,color,group)
               for i in range(6)]
        if j:
            join(prev,row)
        prev = row


def build_perch():
    # Elliptical sections, with a split under the upper lip for jaw articulation.
    for j,x in enumerate(np.unique(np.r_[profile[:,0],np.linspace(0,length,54)])):
        w,h,c = section(x)
        row = []
        for i in range(32):
            a = tau*i/32
            z = c+h*sin(a)
            gap = max(0,1-x/2.63)*max(0,-sin(a))
            z += gap*(.32+x*.95)
            row.append(vertex((x,w*cos(a),z),(.012+.976*x/length,.265+.245*sin(a))))
        if j:
            join(prev,row)
        else:
            faces.append(row[::-1])
        prev = row
    faces.append(row)

    ball((1.36,0,-.37),(1.39,1.03,.39),9,"Jaw")
    ball((1.26,0,-.48),(1.33,1.02,.34),2,"Jaw")
    for side,tag in [(-1,"L"),(1,"R")]:
        # The iris, dark limbal ring, pupil and two corneal reflections are
        # nested curved surfaces, readable even with the catch at arm's length.
        for depth, radius, color in [(0,.787,8),(.09,.699,0),(.155,.602,5),
                                     (.21,.494,2),(.253,.397,4)]:
            ball(cheek(3.35,1.45,side,depth),(radius,.32,radius),color,slices=24)
        ball(cheek(3.22,1.62,side,.60),(.127,.095,.127),6,slices=10)
        ball(cheek(3.54,1.34,side,.54),(.054,.048,.054),3,slices=8)
        ball(cheek(1.43,.78,side),(.129,.058,.081),1,slices=8)
        # A thin, mobile gill cover and bronze rim.
        for k in range(8):
            t = k/7
            row = []
            for i in range(21):
                a = i/20
                x = 4.12+t*(.72+1.37*sin(a*3.14))
                z = -1.65+a*4.05-.35*t
                uv = (.012+.976*x/length,.265+.245*(z-section(x)[2])/section(x)[1])
                row.append(vertex(cheek(x,z,side,.09*sin(t*2.1)),uv,"Gill"+tag))
            if k:
                join(prev,row,False)
            prev = row
        edge = [verts[idx] for idx in row]
        cord(edge,.072,1,"Gill"+tag)
        cord([(x-.14,y,z) for x,y,z in edge],.049,2,"Gill"+tag)
        lip = [(.0,.13,-.06),(.47,.68,-.08),(1.22,1.02,-.16),(1.94,1.25,-.26),(2.66,1.48,-.4)]
        cord([(x,side*y,z) for x,y,z in lip],.085,11,"Lip")
        cord([(x,side*y,z+.1) for x,y,z in lip],.061,10,"Lip")
        cord([(x,side*y*.88,z-.22) for x,y,z in lip],.089,2,"Jaw")

def fin(base, tips, style, group=None, rays=12, uv_range=(0,1)):
    """Pleated membranes with raised rays and scalloped trailing edges."""
    def sample(points,t):
        return Vector([float(np.interp(t,np.linspace(0,1,len(col)),col))
                       for col in zip(*points)])
    for j in range(5):
        row = []
        t = j/4
        for i in range(4*rays+1):
            s = i/(4*rays)
            a,b = sample(base,s),sample(tips,s)
            scallop = .12 if style==0 and key in ("Perch","Zander") else .012 if key=="Eel" else .045
            p = a.lerp(b,t*(1-scallop*abs(sin(tau*i/8))*t*t))
            p.x += .17*sin(t*3.14)
            p.y += .045*cos(i*tau/4)*t
            g = group
            if group=="Crest":
                blend = t*(1-s)**2*.96
                g = {n:v*(1-blend) for n,v in skin(a.x).items()}
                g[group] = blend
            uv = (.007+.986*(uv_range[0]+s*(uv_range[1]-uv_range[0])),
                  (548+128*style+119*t)/size)
            row.append(vertex(p,uv,g or skin(a.x)))
        if j:
            join(prev,row,False)
        prev = row


def build_species():
    eye, radius, gill, hinge, pelvis = spec.head
    sturgeon = key=="Beluga"
    # The upper and lower jaws share a curved seam. Its width follows the
    # snout, including the broad head of the catfish and the narrow eel.
    def lip(x):
        return -.06-.35*(x/hinge)**2 if not sturgeon else section(x)[2]-section(x)[1]*.83

    def mouth_width(x):
        w,h,c = section(x)
        return w*max(.01,1-((lip(x)-c)/h)**2)**.5

    for j,d in enumerate(np.unique(np.r_[profile[:,0],np.linspace(0,length,78)])):
        w,h,c = section(d)
        row = []
        for i in range(32):
            a = tau*i/32
            z = c+h*sin(a)
            if d<hinge:
                z = max(z,lip(d)-.01)
            row.append(vertex((d,w*cos(a),z),(.012+.976*d/length,.265+.245*sin(a))))
        if j:
            join(prev,row)
        else:
            faces.append(row[::-1])
        prev = row
    faces.append(row)

    start = hinge*.55 if sturgeon else 0
    stations = np.linspace(start,hinge,20)
    for j,d in enumerate(stations):
        f = j/19
        w = mouth_width(d)*(.85+.13*f)
        thick = max(.13,min(.68,section(d)[1]*.63+.1))
        row = []
        for i in range(24):
            a = i*tau/24
            p = (d-.075*(1-f),w*cos(a),lip(d)-.04-thick/2+thick*.5*sin(a))
            row.append(vertex(p,9 if sin(a)>.28 else 13,"Jaw"))
        if j:
            join(prev,row)
        else:
            faces.append(row[::-1])
        prev = row
    faces.append(row)

    for side,tag in [(-1,"L"),(1,"R")]:
        seam = [(d,side*mouth_width(d),lip(d)) for d in stations]
        cord(seam,radius*.101,11,"Lip")
        cord([(x,y*.94,z-.105) for x,y,z in seam],radius*.138,2,"Jaw")
        if key in ("Pike","Zander"):
            for d in np.linspace(.64,hinge*.74,5):
                y = side*mouth_width(d)*.96
                # Short pointed teeth along the fixed upper jaw.
                base = [vertex((d+.065*cos(a),y+.065*sin(a),lip(d)),3,"Lip")
                        for a in np.arange(6)*tau/6]
                tip = vertex((d+.055,y,lip(d)-(.246 if d<1.6 else .14)),3,"Lip")
                for i in range(6):
                    faces.append((base[i-1],base[i],tip))
        _,eh,ec = section(eye)
        ez = ec+eh*(.44 if key!="Catfish" else .23)
        center = Vector(cheek(eye,ez,side,0))
        for lift,r,color in [(0,1.05,1),(.12,.96,0),(.21,.85,5),(.29,.64,2),(.36,.565,4)]:
            ball(center+Vector((0,side*lift*radius,0)),(r*radius,.38*radius,r*radius),color)
        for dx,dz,r in [(-.22,.25,.16),(.23,-.14,.074)]:
            ball(center+Vector((dx,side*.72,dz))*radius,(r*radius,)*3,6,slices=8)
        d = eye*.51
        ball(cheek(d,section(d)[2]+.38*section(d)[1],side),
             (radius*.2,.04,radius*.12),1,slices=8)

        for j in range(7):
            f = j/6
            row = []
            for a in np.linspace(-.77,.68,19):
                d = gill*(.73+f*(.27-.24*a*a))
                _,h,c = section(d)
                p = cheek(d,c+h*a,side,.025+.055*f)
                row.append(vertex(p,(.012+.976*d/length,.265+.245*a),"Gill"+tag))
            if j:
                join(prev,row,False)
            prev = row
        path = [verts[idx] for idx in row]
        cord(path,radius*.084,1,"Gill"+tag)
        cord([(d-.098,y,z) for d,y,z in path],radius*.057,2,"Gill"+tag)

        # Barbels are segmented at the base and taper to a fine free tip.
        if key in ("Carp","Catfish","Beluga"):
            curves = {
                "Carp":[(.69,1.64,.63,-1.7),(1.3,1.88,.3,-1.21)],
                "Catfish":[(.65,7.88,3.8,-1.87),(.46,3.89,1.27,-2.36),(.94,2.77,.44,-2.73)],
                "Beluga":[(1.67,.7,.27,-1.29),(1.89,1.05,.47,-1.16)]}
            for k,(d,reach,spread,drop) in enumerate(curves[key]):
                y = mouth_width(d)*(.94 if k==0 else .7)
                for j,t in enumerate(np.linspace(0,1,18)):
                    p = Vector((d+reach*t,side*(y+spread*sin(t*2.08)),lip(d)+drop*t-.32*sin(t*3.14)))
                    r = .11*(1-.89*t)
                    row = [vertex(p+Vector((0,r*cos(a),r*sin(a))),2 if k else 10,
                                  {"Lip":1-t,"Barbel"+tag:t}) for a in np.arange(7)*tau/7]
                    if j:
                        join(prev,row)
                    prev = row

        d = gill+.47
        w,h,c = section(d)
        span = 2 if key=="Eel" else 5.34 if sturgeon else 4.12
        z = c-h*.17
        fin([(d,side*w*.9,z),(d+.28,side*w*.93,z-.32*h)],
            [(d+span*.88,side*(w+1.55),z-.05*h),(d+span,side*(w+1.8),z-.35*h),
             (d+span*.89,side*(w+1.47),z-.62*h),(d+span*.46,side*(w+.68),z-.69*h)],
            2,"Fin"+tag,9)
        if pelvis:
            w,h,c = section(pelvis)
            z = c-.84*h
            fin([(pelvis,side*.31*w,z),(pelvis+1.1,side*.28*w,z+.1)],
                [(pelvis+1,side*w,z-1.74),(pelvis+2,side*w,z-1.95),
                 (pelvis+3.46,side*.96*w,z-1.58),(pelvis+2.55,side*.62*w,z-.52)],
                1,"Pelvic"+tag,8)


def build_fins():
    # Long dorsal and anal membranes stay attached throughout a body wave.
    for index,(first,last,outline) in enumerate(spec.dorsal+[spec.anal]):
        upper = index<len(spec.dorsal)
        base = []
        for d in np.linspace(first,last,23):
            _,h,c = section(d)
            base.append((d,0,c+(.87*h if upper else -.87*h)))
        fin(base,[(x,0,z) for x,z in outline],0 if upper else 1,
            "Crest" if index==0 and key!="Eel" else None,
            38 if key=="Eel" else max(9,int((last-first)*1.8)))
    if spec.tail:
        _,h,c = section(length-.78)
        fin([(length-.83,0,c+.88*h),(length-.9,0,c),(length-.86,0,c-.88*h)],
            [(x,0,z) for x,z in spec.tail],1,"Fan",16)

    if key=="Beluga":
        # Five rows of raised, swept diamond scutes, including the dorsal keel.
        for theta,count,end in [(1.57,11,17.55),(.12,24,22.72),(3.02,24,22.72),
                                (-.84,12,16.9),(3.98,12,16.9)]:
            for d in np.linspace(6.88,end,count):
                w,h,c = section(d)
                normal = Vector((0,cos(theta),sin(theta)))
                tangent = Vector((0,-sin(theta),cos(theta)))
                p = Vector((d,w*cos(theta),c+h*sin(theta)))
                sx = .49 if count==11 else .297
                base = [vertex(p+Vector((dx,0,0))+tangent*dz-normal*.11,12,skin(d))
                        for dx,dz in [(-sx,0),(0,.22),(sx,0),(0,-.22)]]
                tip = vertex(p+Vector((.12,0,0))+normal*(.36 if count==11 else .184),13,skin(d))
                for i in range(4):
                    faces.append((base[i-1],base[i],tip))

if spec:
    if key=="Angler":
        from angler import sculpt
        sculpt(vertex,join,faces,ball,fin,section,skin)
    else:
        build_species()
    build_fins()
else:
    build_perch()
    fin([(7,0,3.8),(10.2,0,4.27),(14.6,0,3.36)],
        [(7.6,0,5.9),(9.1,0,7.53),(11.4,0,7.18),(13.7,0,6.11),(15.26,0,3.9)],0,"Crest")
    fin([(14.9,0,3.44),(17,0,2.9),(19,0,2.12)],
        [(15.7,0,5.14),(16.7,0,5.33),(18.84,0,4.55),(20.1,0,2.82)],0,None,9,(0,.69))
    fin([(23.5,0,1.03),(23.43,0,.23),(23.54,0,-.63)],
        [(28.94,0,4.05),(29.68,0,3.67),(28.18,0,1.54),(27.66,0,.27),
         (28.2,0,-1.35),(29.57,0,-3.38),(28.83,0,-3.68)],1,"Fan",16)
    fin([(15.4,0,-2.8),(18.9,0,-1.86)],
        [(16.45,0,-4.74),(18.44,0,-4.39),(20.14,0,-2.42)],1,None,9)
    for side,tag in [(-1,"L"),(1,"R")]:
        fin([(6.44,side*2,-.01),(6.68,side*2,-1.12)],
            [(10.45,side*3.5,-.51),(10.67,side*3.61,-1.35),(10.29,side*3.36,-1.94),
             (8.18,side*2.75,-1.95)],2,"Fin"+tag)
        fin([(7.2,side*.75,-2.6),(8.64,side*.77,-2.6)],
            [(8.36,side*1.65,-4.93),(9.54,side*1.9,-5.17),(11.44,side*1.69,-4.97),
             (10.8,side*1.37,-3.87)],1,"Pelvic"+tag)


mesh = bpy.data.meshes.new(key if spec else "YellowPerch")
mesh.from_pydata([Vector(p)*scale for p in verts],[],faces)
mesh.update()
obj = bpy.data.objects.new(key if spec else "YellowPerch",mesh)
scene.collection.objects.link(obj)
obj.parent = rig
obj.modifiers.new("Spine and fins","ARMATURE").object = rig
mesh.materials.append(material)
if key=="Angler":
    glow = bpy.data.materials.new("Lantern")
    glow.use_nodes = True
    emission = glow.node_tree.nodes.new("ShaderNodeEmission")
    emission.inputs["Color"].default_value = (.22,1,.87,1)
    emission.inputs["Strength"].default_value = 3.2
    glow.node_tree.links.new(emission.outputs[0],glow.node_tree.nodes["Material Output"].inputs["Surface"])
    mesh.materials.append(glow)
uv = mesh.uv_layers.new(name="Skin")
for face in mesh.polygons:
    face.use_smooth = True
    if key=="Angler" and coords[face.vertices[0]]==(.96875,.96):
        face.material_index = 1
    for i in face.loop_indices:
        uv.data[i].uv = coords[mesh.loops[i].vertex_index]
for name in rig.data.bones.keys():
    group = obj.vertex_groups.new(name=name)
    for i,w in enumerate(weights):
        if w.get(name,0)>0:
            group.add([i],float(w[name]),"REPLACE")

obj.select_set(True)
rig.hide_render = True
rig.show_in_front = False
rig.data.display_type = "STICK"


def export(name, animated):
    bpy.ops.export_scene.fbx(filepath=str(out/(name+".fbx")),use_selection=True,
        object_types={"ARMATURE","MESH"} if not animated else {"ARMATURE"},
        add_leaf_bones=False, mesh_smooth_type="FACE", bake_anim=animated,
        bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,
        bake_anim_simplify_factor=0, apply_unit_scale=True)


export("SK_"+key,False)

# Author closed cycles at 30 Hz. The origin is the upper lip, so even the
# strongest tail beat cannot pull the mouth away from a fixed hook.
rig.animation_data_create()
for clip,frames,beats,amplitude in [
        ("Idle",90,2,2.1),("Swim",36,2,6.7),("Bite",24,1,5.6),
        ("Struggle",36,4,10.8),("Caught",48,4,8.5),("Flop",30,1,10)]:
    if spec:
        pace,strength,phase,gape = spec.motion
        if clip in ("Idle","Swim","Caught","Struggle"):
            frames = round(frames*pace)
        if clip!="Flop":
            amplitude *= strength
    scene.frame_end = frames+1
    action = bpy.data.actions.new(clip)
    action.use_fake_user = True
    rig.animation_data.action = action
    for frame in range(frames+1):
        t = tau*frame/frames
        wave = t*beats
        snap = (.5-.5*cos(t))**4
        effort = 1
        if clip=="Caught":
            effort = .2+.8*(.5+.5*cos(t))**2
        elif clip=="Struggle":
            effort = .77+.23*sin(t)
        rotations = {}
        for i,name in enumerate(names):
            if key=="Eel":
                curve = amplitude*effort*sin(wave-i*phase)*min(1,i*.38)
            else:
                curve = amplitude*effort*sin(wave-i*(phase if spec else .76))*[0,.21,.51,.78,.93,1,1.15,1.54][i]
            flex = 0
            if clip=="Flop":
                curve = amplitude*(snap+.23*sin(t*2)**2)*min(1,i*.75)*7/(len(names)-1)
                flex = 3*sin(t)*sin(i*.67)
            elif clip=="Caught":
                flex = 5.2*effort*sin(wave-i*.48)
            elif clip=="Bite":
                flex = -3.1*snap*sin(i*.8)
            rotations[name] = (flex,0,curve)
        rotations["Jaw"] = (1.4+1.4*sin(wave)+((gape if spec else 20) if clip=="Bite" else 3)*snap,0,0)
        rotations["Crest"] = (-12*(.5+.5*sin(wave)) if clip!="Swim" else -21,0,0)
        if key=="Angler":
            # The tip lags behind the arched stalk and dips toward the bait.
            swing = {"Idle":3,"Swim":5,"Bite":4,"Struggle":9,"Caught":7,"Flop":8}[clip]
            rotations["Stalk"] = (swing*sin(wave)+7*snap*(clip=="Bite"),0,swing*cos(wave))
            rotations["Lantern"] = (swing*1.6*sin(wave-.86),swing*cos(wave-.7),0)
        for sign,tag in [(-1,"L"),(1,"R")]:
            paddle = sin(wave+sign*.6)
            rotations["Fin"+tag] = (7*paddle,0,sign*(9+14*paddle))
            if not spec or pelvis:
                rotations["Pelvic"+tag] = (5*sin(wave+.7),0,sign*6*(1+paddle))
            if key in ("Catfish","Carp","Beluga"):
                rotations["Barbel"+tag] = (5*sin(wave+.5),0,sign*8*sin(wave-1))
            rotations["Gill"+tag] = (0,0,sign*(2+1.9*sin(wave+.8)+6*snap*(clip=="Bite")))
        for name,angles in rotations.items():
            joint = rig.pose.bones[name]
            joint.rotation_mode = "XYZ"
            joint.rotation_euler = tuple(map(radians,angles))
            joint.keyframe_insert(data_path="rotation_euler",frame=frame+1)
    if clip=="Bite":
        scene.frame_set(1+frames//2)
        jaw = rig.pose.bones["Jaw"]
        chin = jaw.matrix @ jaw.bone.matrix_local.inverted() @ Vector((0,0,-.37*scale))
        assert chin.z < (-.7*scale if spec else -1.1), "The lower jaw must open downwards at peak bite"
    scene.frame_set(1)
    export("A_"+key+"_"+clip,True)

rig.animation_data.action = bpy.data.actions["Idle"]
scene.frame_end = int(bpy.data.actions["Idle"].frame_range[1])
scene.frame_set(1)
rig.hide_set(True)
bpy.context.view_layer.objects.active = obj
for area in bpy.context.screen.areas:
    if area.type=="VIEW_3D":
        space = area.spaces.active
        space.shading.color_type = "TEXTURE"
        space.overlay.show_overlays = False
        space.region_3d.view_distance = 36*scale
        space.region_3d.view_location = (14*scale,0,scale)
        space.region_3d.view_rotation = (2**-.5,2**-.5,0,0)
        space.region_3d.view_perspective = "ORTHO"
bpy.ops.wm.save_as_mainfile(filepath=str(art/(key+".blend")))
