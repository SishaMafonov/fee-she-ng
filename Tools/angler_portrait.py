"""Render the saved anglerfish from a front three-quarter angle."""
import bpy
from pathlib import Path
from mathutils import Vector

root = Path(__file__).resolve().parents[1]
bpy.ops.wm.open_mainfile(filepath=str(root/"Art/Angler.blend"))
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 8
scene.cycles.max_bounces = 3
scene.cycles.use_denoising = True
scene.render.resolution_x = 1120
scene.render.resolution_y = 760
scene.render.resolution_percentage = 100
scene.render.filepath = str(root/"Saved/AnglerPortrait.png")
scene.world = bpy.data.worlds.new("Abyss")
scene.world.node_tree.nodes["Background"].inputs["Color"].default_value = (.009,.033,.062,1)
scene.view_settings.view_transform = "AgX"
scene.view_settings.look = "AgX - Medium High Contrast"
target = Vector((10,0,.7))
bpy.ops.object.camera_add(location=(-48,-54,5))
camera = scene.camera = bpy.context.object
camera.rotation_euler = (target-camera.location).to_track_quat("-Z","Y").to_euler()
camera.data.lens = 78

for location,energy,radius,color in [
        ((-9,-22,27),39500,19,(1,.79,.63)),((19,10,19),39000,15,(.24,.75,1)),
        ((7,-22,-12),12500,16,(.63,.65,1)),((-3.9,-1,3.8),1150,2,(.22,1,.87))]:
    bpy.ops.object.light_add(type="POINT",location=location)
    light = bpy.context.object.data
    light.energy,light.shadow_soft_size,light.color = energy,radius,color

tree = scene.compositing_node_group = bpy.data.node_groups.new("Lantern glow","CompositorNodeTree")
tree.interface.new_socket(name="Image",in_out="OUTPUT",socket_type="NodeSocketColor")
source = tree.nodes.new("CompositorNodeRLayers")
fog = tree.nodes.new("CompositorNodeGlare")
fog.inputs["Type"].default_value = "Fog Glow"
fog.inputs["Threshold"].default_value = .7
fog.inputs["Strength"].default_value = 1.65
output = tree.nodes.new("NodeGroupOutput")
tree.links.new(source.outputs["Image"],fog.inputs["Image"])
tree.links.new(fog.outputs["Image"],output.inputs[0])
bpy.ops.render.render(write_still=True)
