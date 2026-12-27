"""Import original transparent equipment artwork as UI textures in UE4."""
from pathlib import Path
import unreal as u

source = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "PackArt"
special = ("CornBait","MinnowBait","ShrimpBait","AnchovyBait")
bait = ("Bait","BaitEmpty") + special
items = ("Panel","Cooler","Rod","RodDetail","Drill","DrillDetail","Tile","Outline") + bait
args = u.SystemLibrary.get_command_line()
for name in special if "-SpecialBait" in args else bait if "-BaitOnly" in args else items:
    task = u.AssetImportTask()
    for key,value in dict(filename=str(source/(name+".png")),destination_path="/Game/Backpack",
                          automated=True,replace_existing=True,save=False).items():
        task.set_editor_property(key,value)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = u.EditorAssetLibrary.load_asset("/Game/Backpack/"+name)
    tex.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("lod_group",u.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("mip_gen_settings",u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("never_stream",True)
    assert u.EditorAssetLibrary.save_loaded_asset(tex,False)
