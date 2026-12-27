"""Import the first-person fishing rig and tackle into UE 4.27."""
import unreal as u

assets = u.EditorAssetLibrary
paint = assets.load_asset("/Game/Winter/M_Paint")
for name in ("AnglerRod","AnglerSpool","RightMitten","LeftMitten","FishingLine","FishingFloat","BaitedHook","Perch",
             "CornHook","MinnowHook","ShrimpHook","AnchovyHook"):
    if not assets.does_asset_exist("/Game/Winter/"+name):
        mesh = u.LakeMeshLibrary.build_lake_mesh(name,paint,False)
        assert mesh and assets.save_loaded_asset(mesh,False),name
