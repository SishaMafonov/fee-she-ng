"""Blender background renderer for the ten catalogue thumbnails."""
from pathlib import Path
from math import radians
import bpy
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 4
scene.cycles.max_bounces = 1
scene.cycles.use_denoising = True
scene.render.film_transparent = True
scene.render.resolution_x = 256
scene.render.resolution_y = 140
scene.render.resolution_percentage = 100
scene.view_settings.view_transform = "Standard"
scene.world = bpy.data.worlds.new("Sky")
bg = scene.world.node_tree.nodes["Background"]
bg.inputs["Color"].default_value = (.86,.91,1,1)
bg.inputs["Strength"].default_value = .83
bpy.ops.object.camera_add(location=(0,-136,0),rotation=(radians(90),0,0))
cam = scene.camera = bpy.context.object
cam.data.type = "ORTHO"
bpy.ops.object.light_add(type="SUN")
sun = bpy.context.object
sun.rotation_euler = Vector((.45,.8,-1)).to_track_quat("-Z","Y").to_euler()
sun.data.energy = 2.45
sun.data.angle = radians(24)
for source in sorted((root/"Art").glob("*.blend")):
    with bpy.data.libraries.load(str(source)) as (src,dst):
        dst.objects = src.objects
    for obj in dst.objects:
        scene.collection.objects.link(obj)
    fish = next(o for o in dst.objects if o.type=="MESH")
    scene.frame_set(1)
    bounds = [Vector(v) for v in fish.evaluated_get(bpy.context.evaluated_depsgraph_get()).bound_box]
    center = sum(bounds,Vector())/8
    cam.location = (center.x,-136,center.z)
    span = bounds[6]-bounds[0]
    cam.data.ortho_scale = max(abs(span.x),abs(span.z)*256/140)*1.06
    scene.render.filepath = str(root/"Saved"/"PackArt"/("Icon"+source.stem+".png"))
    bpy.ops.render.render(write_still=True)
    for obj in dst.objects:
        bpy.data.objects.remove(obj,do_unlink=True)
