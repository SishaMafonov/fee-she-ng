"""Import equipment and add the runtime bore mask to the lake material."""
from pathlib import Path
import unreal as u

folder = "/Game/Winter"
assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "Winter"


def import_file(name, extension):
    path = folder+"/"+name
    if not assets.does_asset_exist(path):
        task = u.AssetImportTask()
        for key,value in dict(filename=str(root/(name+extension)),destination_path=folder,
                              automated=True,save=True).items():
            task.set_editor_property(key,value)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    obj = assets.load_asset(path)
    assert obj,name
    return obj


for name in ("HandAuger","IceChips","BoreWall","BoreWater"):
    if not assets.does_asset_exist(folder+"/"+name):
        material = "M_OpenWater" if name=="BoreWater" else "M_Paint"
        mesh = u.LakeMeshLibrary.build_lake_mesh(name,assets.load_asset(folder+"/"+material),False)
        assert mesh and assets.save_loaded_asset(mesh,False),name
import_file("AugerCut",".wav")
blank = import_file("EmptyBores",".png")
blank.set_editor_property("srgb",False)
blank.set_editor_property("filter",u.TextureFilter.TF_NEAREST)
blank.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP)
assert assets.save_loaded_asset(blank,False)

mat = assets.load_asset(folder+"/M_Ice")
def node(kind,x,y,**kwargs):
    expr = mel.create_material_expression(mat,getattr(u,"MaterialExpression"+kind),x,y)
    for k,v in kwargs.items():
        expr.set_editor_property(k,v)
    return expr


def unary(kind,source,x,y,pin="",**kwargs):
    expr = node(kind,x,y,**kwargs)
    assert mel.connect_material_expressions(source,"",expr,pin)
    return expr


if mat.get_editor_property("blend_mode") != u.BlendMode.BLEND_MASKED:
    # Each nearest-filtered texel covers 50 cm. Two bytes locate the exact
    # centre relative to this cell. A black texel is always outside the cut.
    pos = node("WorldPosition",-2180,1100)
    xy = unary("ComponentMask",pos,-1940,1100,r=True,g=True)
    cell = unary("Multiply",xy,-1740,1100,"A",const_b=.02)
    # Sample texel centres explicitly to avoid seam lines on cell boundaries.
    index = unary("Floor",cell,-1690,860)
    uv = unary("Multiply",index,-1520,970,"A",const_b=1/512)
    uv = unary("Add",uv,-1320,970,"A",const_b=.5+.5/512)
    data = unary("TextureSampleParameter2D",uv,-1110,970,"UVs",texture=blank,
                 parameter_name="BoreMap",sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    target = unary("ComponentMask",data,-740,970,r=True,g=True)
    frac = unary("Frac",cell,-1470,1410)
    point = unary("Multiply",frac,-1240,1410,"A",const_b=.5)
    point = unary("Add",point,-1000,1410,"A",const_b=.25)
    distance = unary("Distance",point,-460,1180,"A")
    assert mel.connect_material_expressions(target,"",distance,"B")
    mat.set_editor_property("blend_mode",u.BlendMode.BLEND_MASKED)
    mat.set_editor_property("opacity_mask_clip_value",.14)
    assert mel.connect_material_property(distance,"",u.MaterialProperty.MP_OPACITY_MASK)
    mel.recompile_material(mat)
    assert assets.save_loaded_asset(mat,False)
u.log("Drill assets ready")
