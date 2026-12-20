"""Apply a slowly moving normal map to the exposed water and floating ice."""
import unreal as u

assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
folder = "/Game/Winter"
if not assets.does_asset_exist(folder+"/M_OpenWater"):
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_OpenWater", folder, u.Material, u.MaterialFactoryNew())
    def node(cls,x,y,**params):
        expr = mel.create_material_expression(mat,cls,x,y)
        for k,v in params.items():
            expr.set_editor_property(k,v)
        return expr

    color = node(u.MaterialExpressionVertexColor,-440,-160)
    roughness = node(u.MaterialExpressionConstant,-320,40,r=.17)
    uv = node(u.MaterialExpressionTextureCoordinate,-1050,250,u_tiling=.13,v_tiling=.28)
    drift = node(u.MaterialExpressionPanner,-790,250,speed_x=.018,speed_y=.034)
    ripples = node(u.MaterialExpressionTextureSample,-510,250,
                   texture=assets.load_asset(folder+"/T_Ice_N"),
                   sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    assert mel.connect_material_expressions(uv,"",drift,"Coordinate")
    assert mel.connect_material_expressions(drift,"",ripples,"UVs")
    assert mel.connect_material_property(color,"",u.MaterialProperty.MP_BASE_COLOR)
    assert mel.connect_material_property(roughness,"",u.MaterialProperty.MP_ROUGHNESS)
    assert mel.connect_material_property(ripples,"",u.MaterialProperty.MP_NORMAL)
    mel.recompile_material(mat)
    assert assets.save_loaded_asset(mat,False)
mesh = assets.load_asset(folder+"/OpenWater")
mesh.set_material(0,assets.load_asset(folder+"/M_OpenWater"))
assert assets.save_loaded_asset(mesh,False)
