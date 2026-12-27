"""Validate all saved fish actions, then render the identification guide in Blender."""
from pathlib import Path
from math import radians
import bpy
import numpy as np
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 4
scene.cycles.max_bounces = 1
scene.cycles.use_denoising = True
scene.render.resolution_x = 1536
scene.render.resolution_y = 1520
scene.render.resolution_percentage = 100
scene.render.filepath = str(root/"Saved"/"FishGuide.png")
scene.view_settings.view_transform = "Standard"
scene.world = bpy.data.worlds.new("Lake")
scene.world.color = (.023,.066,.094)
scene.world.use_nodes = True
world = scene.world.node_tree
ambient = world.nodes.get("Background")
ambient.inputs["Color"].default_value = (.86,.91,1,1)
ambient.inputs["Strength"].default_value = .79

def solid(name,color):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    tree = mat.node_tree
    light = tree.nodes.new("ShaderNodeEmission")
    light.inputs["Color"].default_value = (*color,1)
    tree.links.new(light.outputs[0],tree.nodes.get("Material Output").inputs["Surface"])
    return mat


milk = solid("Ice",(.89,.97,1))
mint = solid("Mint",(.22,.82,.73))
gold = solid("Gold",(1,.52,.11))
night = solid("Night",(.009,.034,.054))
rule = solid("Divider",(.06,.17,.21))


def panel(x,z,w,h,mat):
    bpy.ops.mesh.primitive_plane_add(size=2,location=(x,20 if mat==night else 19,z),rotation=(radians(90),0,0))
    plane = bpy.context.object
    plane.scale = (w/2,h/2,1)
    plane.data.materials.append(mat)
    plane.visible_shadow = False
    plane.visible_diffuse = False


def caption(text,x,z,size,mat,align="CENTER"):
    data = bpy.data.curves.new("Label","FONT")
    data.body = text
    data.align_x = align
    data.align_y = "CENTER"
    data.size = size
    data.materials.append(mat)
    obj = bpy.data.objects.new(text,data)
    scene.collection.objects.link(obj)
    obj.location = (x,-10,z)
    obj.rotation_euler.x = radians(90)
    obj.visible_shadow = False
    obj.visible_diffuse = False


panel(0,0,180,180,night)
caption("WINTER LAKE", -54,37,4.35,milk,"LEFT")
caption("F I E L D   G U I D E     /     0 1   -   1 0",54,37,1.67,mint,"RIGHT")
for z in (32.7,8.4,-15.6,-40.2):
    panel(0,z,108,.075,rule)
for x in (-18.5,18.5):
    panel(x,-3.3,.065,67,rule)

entries = [("Perch","Yellow perch"),("Crucian","Crucian carp"),("Bream","Bream"),
           ("Carp","Carp"),("Pike","Pike"),("Zander","Zander"),
           ("Eel","Eel"),("Catfish","Catfish"),("Beluga","Beluga sturgeon"),
           ("Angler","Anglerfish")]
for n,(key,label) in enumerate(entries):
    with bpy.data.libraries.load(str(root/"Art"/(key+".blend")),link=False) as (src,dst):
        dst.objects = src.objects
        names = list(src.actions)
        dst.actions = names[:]
    for obj in dst.objects:
        scene.collection.objects.link(obj)
    rig = next(o for o in dst.objects if o.type=="ARMATURE")
    fish = next(o for o in dst.objects if o.type=="MESH")
    assert fish.parent == rig and len(rig.data.bones)>=16
    assert any(node.type=="TEX_IMAGE" and node.image.packed_file for node in fish.active_material.node_tree.nodes)
    clips = dict(zip(names,dst.actions))
    assert set(clips)=={"Idle","Swim","Bite","Struggle","Caught","Flop"}
    for clip,action in clips.items():
        rig.animation_data.action = action
        rig.animation_data.action_slot = action.slots[0]
        poses = []
        first,last = map(int,action.frame_range)
        for t in (first,first+5,(first+last)//2,last):
            scene.frame_set(t)
            poses.append(np.array([list(b.matrix.to_translation()) for b in rig.pose.bones]))
            assert rig.pose.bones["Lip"].head.length < .001
        assert np.allclose(poses[0],poses[-1],atol=.0002), (key,clip,"seam")
        assert np.max(np.abs(poses[0]-poses[1:3]))>.02, (key,clip,"frozen")
        if key=="Angler":
            lantern = rig.data.bones.find("Lantern")
            assert lantern>=0 and len(fish.data.materials)==2
            assert np.linalg.norm(poses[0][lantern]-poses[1][lantern])>.01, (key,clip,"stiff lure")
    rig.animation_data.action = clips["Idle"]
    rig.animation_data.action_slot = clips["Idle"].slots[0]
    scene.frame_set(1)
    width = max(v.co.x for v in fish.data.vertices)-min(v.co.x for v in fish.data.vertices)
    if key=="Angler":
        rig.location = (-38,0,-55.4)
        rig.rotation_euler.z = radians(24)
        rig.scale = (1.22,)*3
        caption("R A R E   C A T C H",8,-47.6,1.68,gold,"LEFT")
        caption(label,8,-53,5,milk,"LEFT")
        caption("%d cm    /    Takes anchovies"%round(width),8,-58.1,2.1,mint,"LEFT")
        caption("Look for the glowing lure.",8,-63,1.95,milk,"LEFT")
    else:
        x,z = ((n%3)-1)*37,23-(n//3)*24
        zoom = 28/width
        rig.location = (x-13.95,0,z-(1.4 if key=="Bream" else .62))
        rig.scale = (zoom,)*3
        caption(label,x,z-8.52,2.38,milk)
        caption("%d cm"%round(width),x,z-11.18,1.67,gold if key=="Beluga" else mint)
    print("Verified",key,len(fish.data.loop_triangles),"triangles,",len(clips),"looping clips")

bpy.ops.object.camera_add(location=(0,-136,-14.8),rotation=(radians(90),0,0))
scene.camera = bpy.context.object
scene.camera.data.type = "ORTHO"
scene.camera.data.ortho_scale = 114
bpy.ops.object.light_add(type="SUN",location=(-12,-70,70))
sun = bpy.context.object
sun.rotation_euler = Vector((.45,.8,-1)).to_track_quat("-Z","Y").to_euler()
sun.data.energy = 2.45
sun.data.angle = radians(24)
bpy.ops.render.render(write_still=True)
