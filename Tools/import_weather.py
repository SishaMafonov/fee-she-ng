"""Build the Winter Lake sky and single-draw, world-space snowfall in UE4.27."""
from pathlib import Path
import random
import struct
import unreal as u

assets = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
folder = "/Game/Winter"
root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "Winter"
root.mkdir(exist_ok=True, parents=True)


def props(obj, **settings):
    for k, v in settings.items():
        obj.set_editor_property(k, v)
    return obj


def material(name):
    path = folder + "/" + name
    if assets.does_asset_exist(path):
        return assets.load_asset(path), True
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    return props(mat, shading_model=u.MaterialShadingModel.MSM_UNLIT), False


def node(kind, x, y, **settings):
    if updating:
        return None
    return props(mel.create_material_expression(mat, getattr(u, "MaterialExpression"+kind), x, y), **settings)


def shader(output, y, code, **inputs):
    # The game class references these assets at startup. Update their shader
    # code in place rather than deleting expressions that UE4 has rooted.
    if updating:
        expr, = [e for e in u.ObjectIterator(u.MaterialExpressionCustom)
                 if e.get_outer() == mat and e.get_editor_property("description") == output]
        props(expr, code=code)
        return
    scalar = output == "OPACITY"
    expr = node("Custom", -350, y, code=code, description=output,
                output_type=getattr(u.CustomMaterialOutputType, "CMOT_FLOAT1" if scalar else "CMOT_FLOAT3"),
                inputs=[props(u.CustomInput(), input_name=k) for k in inputs])
    for key, src in inputs.items():
        assert mel.connect_material_expressions(src, "", expr, key), key
    if output == "WORLD_POSITION_OFFSET":
        u.LakeMeshLibrary.set_vertex_offset(mat, expr)
    else:
        assert mel.connect_material_property(expr, "", getattr(u.MaterialProperty, "MP_"+output))


mat, updating = material("M_WeatherSky")
shader("EMISSIVE_COLOR", 0, """
// Fade the warm horizon into a high, cool ceiling. Match the whiteout to the fog.
float altitude = saturate((0.5 - UV.y) * 3.14);
float3 haze = lerp(float3(0.34,0.48,0.68), float3(0.53,0.64,0.76), Storm);
float3 ceiling = lerp(haze, float3(0.19,0.27,0.38), smoothstep(0.14,0.98,altitude));
ceiling += (Morning.b - Morning.r) * 0.045;
ceiling = lerp(ceiling, haze, smoothstep(0.43,0.85,Storm));
return lerp(1.35 * Morning, ceiling, smoothstep(0.0,0.55,Storm));
""", Morning=node("TextureSample",-880,-220,texture=assets.load_asset(folder+"/T_Morning")),
       UV=node("TextureCoordinate",-880,120), Storm=node("ScalarParameter",-880,310,parameter_name="Storm"))
mel.recompile_material(mat)
assert assets.save_loaded_asset(mat,False)

mat, updating = material("M_Flurries")
props(mat, blend_mode=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True, enable_responsive_aa=True)
uv = node("TextureCoordinate",-970,-140)
shader("WORLD_POSITION_OFFSET", 160, """
// Each 2 cm quad stores a random centre and three independent random attributes.
// Wrap a moving field around the eye, keeping the snow fixed in world space as we walk.
float2 corner = UV * 2 - 1;
float3 centre = Pos - float3(corner,0);
float phase = Seed.r * 31 + Clock * (1.3 + Seed.g);
float3 drift = float3(Wind.xy, -Clock * (85 + 75*Seed.b));
drift += float3(13*sin(phase), 9*cos(phase), 6*sin(phase*1.3));
float3 rel = frac((centre + drift - Eye) / 1800 + 0.5) * 1800 - 900;
float d = length(rel);
float fade = smoothstep(55,145,d) * (1 - smoothstep(690,890,d));
fade *= smoothstep(0,0.05, 1.05 * Storm * Storm - Seed.g);
float radius = (0.48 + 1.15*Seed.r) * fade * lerp(0.54,1,smoothstep(120,390,d));
float3 ray = rel / max(1,d);
float3 velocity = float3(Wind.z * 0.32, Wind.z, -85 - 75*Seed.b);
float3 side = cross(ray, velocity);
float3 across = side / max(length(side),0.01);
float3 along = cross(across,ray);
float3 offset = radius * (corner.x * across + corner.y * along * (1 + length(side)*0.004));
return Eye + rel + offset - Pos;
""", UV=uv, Pos=node("WorldPosition",-970,45), Eye=node("CameraPositionWS",-970,220),
       Seed=node("VertexColor",-970,370), Wind=node("VectorParameter",-970,600,parameter_name="Wind"),
       Clock=node("Time",-970,825), Storm=node("ScalarParameter",-970,990,parameter_name="Storm"))
shader("OPACITY", -130, """
float2 v = UV * 2 - 1;
return 0.85 * (1 - smoothstep(0.05,1,dot(v,v)));
""", UV=uv)
if not updating:
    color = node("Constant3Vector",-350,-380,constant=u.LinearColor(1.9,2.1,2.35,1))
    assert mel.connect_material_property(color,"",u.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(mat)
assert assets.save_loaded_asset(mat,False)

if not assets.does_asset_exist(folder+"/Flurries"):
    rng = random.Random(217)
    count = 14000
    with (root/"Flurries.mesh").open("wb") as file:
        file.write(struct.pack("<ii",4*count,2*count))
        for i in range(count):
            x,y,z = [rng.uniform(-9,9) for j in range(3)]
            seed = [rng.randrange(256) for j in range(3)]
            for a,b in [(0,0),(1,0),(1,1),(0,1)]:
                file.write(struct.pack("<5f4B",x+.02*a-.01,y+.02*b-.01,z,a,b,*seed,255))
        for i in range(0,4*count,4):
            file.write(struct.pack("<8I",i,i+1,i+2,1,i,i+2,i+3,1))
    mesh = u.LakeMeshLibrary.build_lake_mesh("Flurries",mat,False)
    assert mesh and assets.save_loaded_asset(mesh,False)
