"""Build the winter forest LODs in UE 4.27, preserving the original LOD0."""
import unreal as u

# (projected screen size, fraction of LOD0 triangles). The outer forest
# starts with a simpler mesh, so keep more of its silhouette at each step.
SPRUCE = [(1, 1), (.38, .52), (.18, .24), (.085, .105)]
OUTER = [(1, 1), (.23, .62), (.105, .34), (.055, .20)]
ROCK = [(1, 1), (.11, .58), (.043, .28)]


def reduce_mesh(name, levels):
    mesh = u.EditorAssetLibrary.load_asset("/Game/Winter/" + name)
    options = u.EditorScriptingMeshReductionOptions()
    options.set_editor_property("auto_compute_lod_screen_size", False)
    settings = []
    for threshold, ratio in levels:
        entry = u.EditorScriptingMeshReductionSettings()
        entry.set_editor_property("screen_size", threshold)
        entry.set_editor_property("percent_triangles", ratio)
        settings.append(entry)
    options.set_editor_property("reduction_settings", settings)
    lib = u.EditorStaticMeshLibrary
    if lib.set_lods(mesh, options) != len(levels):
        raise RuntimeError("Cannot build LODs for " + name)
    sizes = lib.get_lod_screen_sizes(mesh)
    if len(sizes) != len(levels) or any(abs(s[0]-v)>.001 for s,v in zip(levels,sizes)):
        raise RuntimeError("Unexpected LOD sizes on " + name + str(sizes))
    if not u.EditorAssetLibrary.save_loaded_asset(mesh, False):
        raise RuntimeError("Cannot save " + name)
    u.log("LOD sizes for {}: {}".format(name, list(sizes)))


for i in range(5):
    reduce_mesh("Spruce" + str(i), OUTER if i == 4 else SPRUCE)
for i in range(4):
    reduce_mesh("Stone" + str(i), ROCK)

paint = u.EditorAssetLibrary.load_asset("/Game/Winter/M_Paint")
if not paint.get_editor_property("dithered_lod_transition"):
    paint.set_editor_property("dithered_lod_transition", True)
    u.MaterialEditingLibrary.recompile_material(paint)
    if not u.EditorAssetLibrary.save_loaded_asset(paint, False):
        raise RuntimeError("Cannot save M_Paint")
u.log("Winter forest LODs built")
