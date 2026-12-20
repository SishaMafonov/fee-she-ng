"""UE 4.27 fish importer. Defaults to perch for the original authoring command."""
from pathlib import Path
import unreal as u

key = globals().get("species_key","Perch")
folder = "/Game/Fish/"+key
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / key
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
mel = u.MaterialEditingLibrary


def props(obj, **settings):
    for k,v in settings.items():
        obj.set_editor_property(k,v)
    return obj


def load(filename, options=None):
    task = props(u.AssetImportTask(),filename=str(root/filename),destination_path=folder,
                 automated=True,save=True,replace_existing=True,replace_existing_settings=True)
    if options:
        props(task,options=options)
    tools.import_asset_tasks([task])
    paths = task.get_editor_property("imported_object_paths")
    assert paths, filename
    u.log(key+" import: "+str(paths))
    return assets.load_asset(paths[0])


def fbx(skeleton=None):
    kind = u.FBXImportType.FBXIT_ANIMATION if skeleton else u.FBXImportType.FBXIT_SKELETAL_MESH
    opts = props(u.FbxImportUI(),automated_import_should_detect_type=False,
                 mesh_type_to_import=kind,original_import_type=kind,import_as_skeletal=True,
                 import_mesh=not skeleton,import_animations=bool(skeleton),import_materials=False,
                 import_textures=False,create_physics_asset=False)
    if skeleton:
        props(opts,skeleton=skeleton)
        props(opts.get_editor_property("anim_sequence_import_data"),use_default_sample_rate=True,
              import_bone_tracks=True)
    else:
        normals = next(attr for attr in dir(u.FBXNormalImportMethod) if attr.endswith("IMPORT_NORMALS"))
        props(opts.get_editor_property("skeletal_mesh_import_data"),
              normal_import_method=getattr(u.FBXNormalImportMethod,normals))
    return opts


fish = load("SK_"+key+".fbx",fbx())
assert isinstance(fish,u.SkeletalMesh)
skeleton = fish.get_editor_property("skeleton")
assert skeleton and assets.save_loaded_asset(skeleton,False)
for clip in ("Idle","Swim","Bite","Struggle","Caught","Flop"):
    seq = load("A_"+key+"_"+clip+".fbx",fbx(skeleton))
    assert isinstance(seq,u.AnimSequence) and seq.get_editor_property("sequence_length")>.7,clip

texture = load("T_"+key+".png")


def node(cls,x,y,**settings):
    return props(mel.create_material_expression(mat,cls,x,y),**settings)


def output(expression,pin):
    assert mel.connect_material_property(expression,"",getattr(u.MaterialProperty,"MP_"+pin))


def save(mat):
    mel.layout_material_expressions(mat)
    mel.recompile_material(mat)
    assert assets.save_loaded_asset(mat,False)


# Keep existing material graphs on reimport, including any artist edits.
if assets.does_asset_exist(folder+"/M_"+key):
    mat = assets.load_asset(folder+"/M_"+key)
else:
    mat = tools.create_asset("M_"+key,folder,u.Material,u.MaterialFactoryNew())
    props(mat,two_sided=True,used_with_skeletal_mesh=True)
    tex = node(u.MaterialExpressionTextureSample,-510,0,texture=texture)
    output(tex,"BASE_COLOR")
    output(node(u.MaterialExpressionConstant,-320,220,r=.35),"ROUGHNESS")
    fill = node(u.MaterialExpressionMultiply,-250,-200,const_b=.32)
    assert mel.connect_material_expressions(tex,"",fill,"A")
    output(fill,"EMISSIVE_COLOR")
    save(mat)
materials = list(fish.get_editor_property("materials"))
assert len(materials)==(2 if key=="Angler" else 1)
props(materials[0],material_interface=mat)
if key=="Angler":
    if assets.does_asset_exist(folder+"/M_Lantern"):
        lantern = assets.load_asset(folder+"/M_Lantern")
    else:
        lantern = tools.create_asset("M_Lantern",folder,u.Material,u.MaterialFactoryNew())
        props(lantern,used_with_skeletal_mesh=True,shading_model=u.MaterialShadingModel.MSM_UNLIT)
        color = mel.create_material_expression(lantern,u.MaterialExpressionConstant3Vector,-300,0)
        props(color,constant=u.LinearColor(1.7,8.,6.4,1))
        assert mel.connect_material_property(color,"",u.MaterialProperty.MP_EMISSIVE_COLOR)
        save(lantern)
    props(materials[1],material_interface=lantern)
props(fish,materials=materials)
assert fish.get_editor_property("materials")[0].get_editor_property("material_interface")==mat
assert assets.save_loaded_asset(fish,False)

# Leave the lake and broken ice unchanged. Only the small bore gets a
# translucent surface over a dark backing, so the bait and fish are visible.
if key=="Perch" and not assets.does_asset_exist(folder+"/M_BoreSurface"):
    mat = tools.create_asset("M_BoreSurface",folder,u.Material,u.MaterialFactoryNew())
    props(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,shading_model=u.MaterialShadingModel.MSM_UNLIT)
    output(node(u.MaterialExpressionConstant3Vector,-300,0,constant=u.LinearColor(.017,.095,.135,1)),"EMISSIVE_COLOR")
    output(node(u.MaterialExpressionConstant,-300,200,r=.31),"OPACITY")
    save(mat)
u.log(key+" pack ready")
