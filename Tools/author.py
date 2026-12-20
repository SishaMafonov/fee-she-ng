"""Run with the UE4.27 PythonScript commandlet on a fresh Content directory."""
import unreal as u
import json
import runpy
from pathlib import Path

root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "Winter"
layout = json.loads((root / "layout.json").read_text())
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
level = u.EditorLevelLibrary
mel = u.MaterialEditingLibrary
folder = "/Game/Winter"
V, R = u.Vector, u.Rotator


def props(obj, **values):
    for k,v in values.items():
        obj.set_editor_property(k,v)
    return obj


def texture(name):
    task = props(u.AssetImportTask(), filename=str(root/(name+".png")), automated=True,
                 destination_path=folder, replace_existing=True, save=False)
    tools.import_asset_tasks([task])
    tex = assets.load_asset(folder+"/"+name)
    if name.endswith("_N"):
        props(tex,compression_settings=u.TextureCompressionSettings.TC_NORMALMAP,srgb=False)
    assets.save_loaded_asset(tex,False)
    return tex


def material(name):
    mat = tools.create_asset("M_"+name,folder,u.Material,u.MaterialFactoryNew())
    def node(kind,x,y,**settings):
        return props(mel.create_material_expression(mat,getattr(u,"MaterialExpression"+kind),x,y),**settings)
    def wire(src,dst,key="",pin=""):
        assert mel.connect_material_expressions(src,pin,dst,key)
    def output(src,key,pin=""):
        assert mel.connect_material_property(src,pin,getattr(u.MaterialProperty,"MP_"+key))
    def const(x,y,n):
        return node("Constant",x,y,r=n)
    def multiply(left,right,x,y):
        m = node("Multiply",x,y)
        wire(left,m,"A")
        wire(right,m,"B")
        return m
    def sample(tex,y,normal=False):
        src = node("TextureSample",-870,y,texture=texture(tex),
                   sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        if name!="Sky":
            scale = {"Ice":1/18,"Paint":.55,"Snow":.17}[name]
            uv = node("TextureCoordinate",-1150,y,u_tiling=scale,v_tiling=scale)
            wire(uv,src,"UVs")
        return src

    base = node("VertexColor",-550,-180)
    if name in ("Sky","Glow"):
        props(mat,shading_model=u.MaterialShadingModel.MSM_UNLIT)
        if name=="Sky":
            base = sample("T_Morning",0)
        output(multiply(base,const(-490,280,1.35 if name=="Sky" else 5),-210,0),"EMISSIVE_COLOR")
    else:
        if name=="Ice":
            add = node("Add",-260,-150)
            wire(base,add,"A")
            wire(sample("T_Frost",80),add,"B")
            output(add,"BASE_COLOR")
            output(base,"ROUGHNESS","A")
            output(sample("T_Ice_N",470,True),"NORMAL")
        else:
            if name=="Snow":
                base = multiply(base,sample("T_Powder",110),-210,-40)
                output(sample("T_Powder_N",480,True),"NORMAL")
            output(base,"BASE_COLOR")
            output(const(-180,210,.82),"ROUGHNESS")
    mel.recompile_material(mat)
    assert assets.save_loaded_asset(mat,False)
    return mat


map_path = "/Game/Maps/WinterLake"
if (root.parents[1] / "Content/Maps/WinterLake.umap").exists():
    raise RuntimeError("WinterLake already exists. Generate in a clean copy of the project.")

mats = {}
meshes = {}
for name,(mat,collision) in layout["assets"].items():
    if assets.does_asset_exist(folder+"/"+name):
        meshes[name] = assets.load_asset(folder+"/"+name)
        continue
    if mat not in mats:
        path = folder+"/M_"+mat
        mats[mat] = assets.load_asset(path) if assets.does_asset_exist(path) else material(mat)
    mesh = u.LakeMeshLibrary.build_lake_mesh(name,mats[mat],collision)
    assert mesh and assets.save_loaded_asset(mesh,False),name
    meshes[name] = mesh

runpy.run_path(str(root.parents[1] / "Tools/water.py"))
runpy.run_path(str(root.parents[1] / "Tools/import_drill.py"))
runpy.run_path(str(root.parents[1] / "Tools/import_rod.py"))
if meshes["Spruce0"].get_num_lods() == 1:
    runpy.run_path(str(root.parents[1] / "Tools/lods.py"))

sounds = {}
for name in ("IceCrack","Splash"):
    if not assets.does_asset_exist(folder+"/"+name):
        task = props(u.AssetImportTask(),filename=str(root/(name+".wav")),automated=True,
                     destination_path=folder,save=True)
        tools.import_asset_tasks([task])
    sounds[name] = assets.load_asset(folder+"/"+name)
    assert sounds[name], name
assert level.new_level(map_path)
world = level.get_editor_world()
u.log("Authoring lake actors")


def spawn(cls,label,pos,rotation=R()):
    actor = u.LakeMeshLibrary.place_lake_actor(world,cls,V(*(c*100 for c in pos)),rotation)
    actor.set_actor_label(label)
    return actor


def static(label,mesh,pos,yaw=0,scale=1,solid=True):
    actor = spawn(u.StaticMeshActor,label,pos,R(yaw=yaw))
    comp = actor.static_mesh_component
    comp.set_editor_property("static_mesh",mesh)
    if not solid:
        comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    if label in ("Dome","Windows","Reeds") or label.startswith("Ridgeline") or (
            label.startswith("Spruce") and max(abs(pos[0]),abs(pos[1]))>144):
        comp.set_cast_shadow(False)
    actor.set_actor_scale3d(V(scale,scale,scale))
    return actor


for i,(name,x,y,z,yaw,size) in enumerate(layout["actors"]):
    if name.startswith("IcePlate"):
        actor = spawn(u.ThinIce,name,(x,y,z))
        for field,part in (("surface",name),("water","OpenWater"),("hairline","Hairline"),
                           ("fracture","SplittingIce")):
            actor.get_editor_property(field).set_editor_property("static_mesh",meshes[part])
        props(actor,crack_sound=sounds["IceCrack"],splash_sound=sounds["Splash"])
        actor.set_folder_path("Thin ice")
        continue
    actor = static(name,meshes[name],(x,y,z),yaw,size,layout["assets"][name][1])
    if name.startswith(("Spruce","Reeds","Stone")):
        actor.set_folder_path("Forest/"+name)
    if i%500==0:
        u.log("Winter world: {} placed".format(i))

cube = assets.load_asset("/Engine/BasicShapes/Cube")
for side in [-1,1]:
    for x,y in [(125.5*side,0),(0,125.5*side)]:
        wall = static("World boundary",cube,(x,y,15))
        wall.set_actor_scale3d(V(1,252,60) if x else V(252,1,60))
        wall.set_actor_hidden_in_game(True)
        wall.static_mesh_component.set_visibility(False)
        wall.static_mesh_component.set_cast_shadow(False)

start = layout["start"]
spawn(u.PlayerStart,"Start on the bank",start,R(pitch=-6))
sun = spawn(u.DirectionalLight,"Morning sunlight",(0,0,45),R(pitch=-16,yaw=-156.5))
light = sun.get_component_by_class(u.DirectionalLightComponent)
light.set_mobility(u.ComponentMobility.MOVABLE)
light.set_intensity(3.65)
light.set_light_color(u.LinearColor(1,.74,.54,1))
props(light,dynamic_shadow_distance_movable_light=18000,dynamic_shadow_cascades=4)

sky = spawn(u.SkyLight,"Cold skylight",(0,0,40)).get_component_by_class(u.SkyLightComponent)
sky.set_mobility(u.ComponentMobility.MOVABLE)
sky.set_intensity(.70)
props(sky,sky_distance_threshold=100000)
fog = spawn(u.ExponentialHeightFog,"Lake mist",(0,0,0)).get_component_by_class(u.ExponentialHeightFogComponent)
props(fog,fog_density=.013,fog_height_falloff=.12,start_distance=2100,
      fog_inscattering_color=u.LinearColor(.34,.48,.68,1),fog_cutoff_distance=120000)
assert level.save_current_level()
u.log("WINTER LAKE SAVED")
