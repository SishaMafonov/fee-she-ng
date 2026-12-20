"""Import the shop meshes and Blender thumbnails with the UE4.27 commandlet."""
from pathlib import Path
import unreal as u

assets = u.EditorAssetLibrary
for name in ("TackleShop","ShopLights","ShopKeeper","ShopPortrait","ShopSign","AnglerRod2","AnglerSpool2"):
    if assets.does_asset_exist("/Game/Winter/"+name):
        continue
    mat = assets.load_asset("/Game/Winter/M_"+("Glow" if name=="ShopLights" else "Paint"))
    mesh = u.LakeMeshLibrary.build_lake_mesh(name,mat,False)
    assert mesh and assets.save_loaded_asset(mesh,False),name

folder = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/"PackArt"
for file in sorted(folder.glob("Icon*.png"))+[folder/"Rod2.png",folder/"RodDetail2.png"]:
    if assets.does_asset_exist("/Game/Backpack/"+file.stem):
        continue
    task = u.AssetImportTask()
    for key,value in dict(filename=str(file),destination_path="/Game/Backpack",
                          automated=True,replace_existing=True,save=False).items():
        task.set_editor_property(key,value)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = assets.load_asset("/Game/Backpack/"+file.stem)
    tex.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("lod_group",u.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("mip_gen_settings",u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("never_stream",True)
    assert assets.save_loaded_asset(tex,False)
u.log("Shop pack ready")
