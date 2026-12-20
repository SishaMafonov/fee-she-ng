"""Run after PackArt.cjs and firework_art.py, via UE4.27's Python commandlet."""
from pathlib import Path
import unreal as u

assets = u.EditorAssetLibrary
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))
if not assets.does_asset_exist("/Game/Winter/Starburst"):
    mesh = u.LakeMeshLibrary.build_lake_mesh("Starburst",assets.load_asset("/Game/Winter/M_Paint"),False)
    assert mesh and assets.save_loaded_asset(mesh,False)
for name in ("StarFizz","StarRise","StarBloom","Firework","Spark"):
    texture = name in ("Firework","Spark")
    folder = "/Game/Backpack" if texture else "/Game/Winter"
    file = root/"PackArt"/(name+".png") if texture else root/"Winter"/(name+".wav")
    task = u.AssetImportTask()
    for key,value in dict(filename=str(file),destination_path=folder,
                          automated=True,replace_existing=True,save=False).items():
        task.set_editor_property(key,value)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset = assets.load_asset(folder+"/"+name)
    assert asset,name
    if texture:
        asset.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_EDITOR_ICON)
        asset.set_editor_property("lod_group",u.TextureGroup.TEXTUREGROUP_UI)
        asset.set_editor_property("mip_gen_settings",u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        asset.set_editor_property("never_stream",True)
    assert assets.save_loaded_asset(asset,False)
