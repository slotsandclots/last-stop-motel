"""Imports the production art from ArtSource/Phase0 into /Game/Art/Phase0. Safe to run again: existing
assets are replaced. Run in the editor (Tools > Execute Python Script) or headless:
    UnrealEditor-Cmd.exe LastStopMotel.uproject -run=pythonscript -script="<full path>/Tools/ImportArt.py" -AllowCommandletRendering
(-AllowCommandletRendering is needed headless: without a renderer the master material cannot compile.)
Then open the OpeningShift map once and save it, so BP_RoadsideMotel rebuilds with the art.
"""
import json, os
import unreal as ue

project = ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())
source = os.path.join(project, "ArtSource", "Phase0")
root = "/Game/Art/Phase0"
tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
mel = ue.MaterialEditingLibrary
problems = []


def run(tasks):
    tools.import_asset_tasks(tasks)
    return [t for t in tasks]


def texture_task(path, folder):
    t = ue.AssetImportTask()
    t.filename = path
    t.destination_path = folder
    t.destination_name = "T_" + os.path.splitext(os.path.basename(path))[0]
    t.automated = True
    t.replace_existing = True
    t.save = True
    return t


# 1. Textures: base colour (sRGB), ORM (linear masks) and DirectX normals.
tex_dir = os.path.join(source, "textures")
names = sorted(f[:-len("_BaseColor.png")] for f in os.listdir(tex_dir) if f.endswith("_BaseColor.png"))
tasks = []
for n in names:
    for suffix in ("BaseColor", "ORM", "Normal_DX"):
        p = os.path.join(tex_dir, f"{n}_{suffix}.png")
        if os.path.exists(p):
            tasks.append(texture_task(p, root + "/Textures"))
run(tasks)


def texture(n, suffix):
    path = f"{root}/Textures/T_{n}_{suffix}"
    if not assets.does_asset_exist(path):
        return None
    tex = assets.load_asset(path)
    if suffix == "ORM":
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS)
    elif suffix == "Normal_DX":
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_NORMALMAP)
    assets.save_loaded_asset(tex)
    return tex


tex = {n: {s: texture(n, s) for s in ("BaseColor", "ORM", "Normal_DX")} for n in names}

# 2. One master material: BaseColor x Tint, ORM masks, normal map, and an emissive Glow for lamp shades
#    and bulbs. Gameplay sets Tint and Glow at runtime (ArtSlots.cpp).
master_path = root + "/Materials/M_Motel_Master"
fresh = not assets.does_asset_exist(master_path)
master = tools.create_asset("M_Motel_Master", root + "/Materials", ue.Material, ue.MaterialFactoryNew()) \
    if fresh else assets.load_asset(master_path)
first = tex[names[0]]


if fresh:
    def param(cls, name, x, y):
        e = mel.create_material_expression(master, cls, x, y)
        e.set_editor_property("parameter_name", name)
        return e


    bc = param(ue.MaterialExpressionTextureSampleParameter2D, "BaseColorTex", -900, -300)
    bc.set_editor_property("texture", first["BaseColor"])
    orm = param(ue.MaterialExpressionTextureSampleParameter2D, "ORMTex", -900, 0)
    orm.set_editor_property("texture", first["ORM"])
    orm.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    nrm = param(ue.MaterialExpressionTextureSampleParameter2D, "NormalTex", -900, 300)
    nrm.set_editor_property("texture", first["Normal_DX"])
    nrm.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    tint = param(ue.MaterialExpressionVectorParameter, "Tint", -900, -500)
    tint.set_editor_property("default_value", ue.LinearColor(1, 1, 1, 1))
    glow = param(ue.MaterialExpressionScalarParameter, "Glow", -600, -600)
    strength = param(ue.MaterialExpressionScalarParameter, "GlowStrength", -600, -700)
    strength.set_editor_property("default_value", 6.0)
    colour = mel.create_material_expression(master, ue.MaterialExpressionMultiply, -500, -350)
    mel.connect_material_expressions(bc, "RGB", colour, "A")
    mel.connect_material_expressions(tint, "", colour, "B")
    power = mel.create_material_expression(master, ue.MaterialExpressionMultiply, -350, -650)
    mel.connect_material_expressions(glow, "", power, "A")
    mel.connect_material_expressions(strength, "", power, "B")
    emissive = mel.create_material_expression(master, ue.MaterialExpressionMultiply, -200, -500)
    mel.connect_material_expressions(colour, "", emissive, "A")
    mel.connect_material_expressions(power, "", emissive, "B")
    mel.connect_material_property(colour, "", ue.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(emissive, "", ue.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(orm, "R", ue.MaterialProperty.MP_AMBIENT_OCCLUSION)
    mel.connect_material_property(orm, "G", ue.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(orm, "B", ue.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(nrm, "RGB", ue.MaterialProperty.MP_NORMAL)
    mel.recompile_material(master)
    assets.save_loaded_asset(master)

# 3. One instance per library material.
instances = {}
for n in names:
    path = f"{root}/Materials/MI_{n}"
    mi = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        f"MI_{n}", root + "/Materials", ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, master)
    for p, s in (("BaseColorTex", "BaseColor"), ("ORMTex", "ORM"), ("NormalTex", "Normal_DX")):
        if tex[n][s]:
            mel.set_material_instance_texture_parameter_value(mi, p, tex[n][s])
    if n == "bulb_frosted":
        mel.set_material_instance_scalar_parameter_value(mi, "Glow", 1.0)
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi)
    instances[n] = mi

# 4. Meshes: one per slot, pivot at the placeholder pivot, no collision (the placeholders keep it).
spec = json.load(open(os.path.join(source, "spec", "fit_boxes.json")))["slots"]
tasks = []
for slot in sorted(spec):
    fbx = os.path.join(source, "props", slot, f"SM_{slot}.fbx")
    if not os.path.exists(fbx):
        problems.append(f"{slot}: no FBX")
        continue
    ui = ue.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    data = ui.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("generate_lightmap_u_vs", True)
    t = ue.AssetImportTask()
    t.filename = fbx
    t.destination_path = root + "/Meshes"
    t.destination_name = f"SM_{slot}"
    t.automated = True
    t.replace_existing = True
    t.save = True
    t.options = ui
    tasks.append(t)
run(tasks)

# 5. Assign the library materials by slot name and check each mesh against its placeholder box.
report = []
for slot, s in sorted(spec.items()):
    path = f"{root}/Meshes/SM_{slot}"
    if not assets.does_asset_exist(path):
        problems.append(f"{slot}: import failed")
        continue
    mesh = assets.load_asset(path)
    mats = list(mesh.get_editor_property("static_materials"))
    for i, m in enumerate(mats):
        name = str(m.get_editor_property("material_slot_name"))
        if name in instances:
            mesh.set_material(i, instances[name])
        else:
            problems.append(f"{slot}: no material for slot {name}")
    assets.save_loaded_asset(mesh)
    pv = s["pivot"]
    lo = [min(b["center"][i] - b["size"][i] / 2 for b in s["parts"]) - pv[i] for i in range(3)]
    hi = [max(b["center"][i] + b["size"][i] / 2 for b in s["parts"]) - pv[i] for i in range(3)]
    box = mesh.get_bounding_box()
    mn = [box.min.x, box.min.y, box.min.z]
    mx = [box.max.x, box.max.y, box.max.z]
    over = max(max(lo[i] - mn[i], mx[i] - hi[i]) for i in range(3))
    flipped = max(max(lo[i] - (-mx[i] if i == 1 else mn[i]), (-mn[i] if i == 1 else mx[i]) - hi[i]) for i in range(3))
    size = max(mx[i] - mn[i] for i in range(3)) / max(1e-3, max(hi[i] - lo[i] for i in range(3)))
    line = f"{slot}: overflow {over:.1f} cm, size ratio {size:.2f}"
    if over > 6:
        problems.append(line + (f" (fits when mirrored in Y: {flipped:.1f} cm)" if flipped <= 6 else ""))
    report.append(line)

log = os.path.join(project, "Saved", "ArtImport.log")
verdict = "ART IMPORT " + ("OK" if not problems else f"FINISHED WITH {len(problems)} PROBLEMS, see {log}")
with open(log, "w") as f:
    f.write("\n".join(report + ["", "PROBLEMS:"] + problems + ["", verdict, ""]))
for line in report:
    ue.log(line)
for p in problems:
    ue.log_warning(p)
ue.log(verdict)
