"""Imports the opening cinematic's pickup and owner from ArtSource/Opening into /Game/Art/Opening. Safe to run again.
Without these the cinematic still plays, with the pickup and owner built from plain shapes (Opening.cpp).
Run Tools/ImportArt.py and Tools/ImportCharacters.py first (they make M_Motel_Master and enable it for characters).
Headless:
    UnrealEditor-Cmd.exe LastStopMotel.uproject -run=pythonscript -script="<full path>/Tools/ImportOpening.py" -AllowCommandletRendering
The result and any problems are written to Saved/OpeningImport.log.

Source layout: SM_<Part>.fbx, SK_Owner.fbx, anims/A_*.fbx, textures/<material>_<BaseColor|ORM|Normal_DX>.png.
A material slot named <material>__<RRGGBB> is that material tinted; hair and lashes are masked cards.
"""
import os
import unreal as ue

project = ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())
source = os.path.join(project, "ArtSource", "Opening")
root = "/Game/Art/Opening"
master_path = "/Game/Art/Phase0/Materials/M_Motel_Master"
masked_path = "/Game/Art/Phase2/Materials/M_Character_Masked"
CARDS = ("_hair", "_browlash")
# Part: expected size in centimetres (x, y, z).
PARTS = {"PickupBody": (522, 208, 174), "PickupDoor": (121, 46, 127), "PickupWheel": (74, 25, 74),
         "PickupCargo": (226, 108, 158), "Cactus": (37, 49, 97),
         "PlankA": (107, 99, 106), "PlankB": (107, 99, 106)}
CLIPS = {"A_Drive": 10.4, "A_Arrive": 22.4, "A_Hammer": .433, "A_Ladder": .433, "A_Pull": .867, "A_Pry": .867,
         "A_Cheer": 5.7}
tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
mel = ue.MaterialEditingLibrary
problems, report = [], []

# The classic FBX importer with a 100x scale for everything, as in Tools/ImportPhase2.py.
ue.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")


def task(path, folder, name, options=None):
    t = ue.AssetImportTask()
    t.filename = path
    t.destination_path = folder
    t.destination_name = name
    t.automated = True
    t.replace_existing = True
    t.save = True
    if options:
        t.options = options
    return t


def linear(hexc):
    c = [int(hexc[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    c = [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c]
    return ue.LinearColor(c[0], c[1], c[2], 1)


# 1. Textures.
folder = os.path.join(source, "textures")
files = sorted(f[:-4] for f in os.listdir(folder) if f.endswith(".png"))
tools.import_asset_tasks([task(os.path.join(folder, f + ".png"), root + "/Textures", "T_" + f) for f in files])
tex = {}
for f in files:
    path = f"{root}/Textures/T_{f}"
    if not assets.does_asset_exist(path):
        problems.append(f"texture {f} did not import")
        continue
    t = assets.load_asset(path)
    if not f.endswith("_BaseColor"):
        t.set_editor_property("srgb", False)
        t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS if f.endswith("_ORM")
                              else ue.TextureCompressionSettings.TC_NORMALMAP)
        assets.save_loaded_asset(t)
    tex[f] = t

# 2. Materials, one instance a slot.
master = assets.load_asset(master_path) if assets.does_asset_exist(master_path) else None
masked = assets.load_asset(masked_path) if assets.does_asset_exist(masked_path) else None
if not master:
    problems.append("M_Motel_Master is missing: run Tools/ImportArt.py first")
if not masked:
    problems.append("M_Character_Masked is missing: run Tools/ImportPhase2.py first")
made = {}


def instance(slot):
    if slot in made:
        return made[slot]
    base, _, hexc = slot.partition("__")
    path = f"{root}/Materials/MI_{slot}"
    mi = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        f"MI_{slot}", root + "/Materials", ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, masked if base.endswith(CARDS) else master)
    for p, s in (("BaseColorTex", "BaseColor"), ("ORMTex", "ORM"), ("NormalTex", "Normal_DX")):
        if f"{base}_{s}" in tex:
            mel.set_material_instance_texture_parameter_value(mi, p, tex[f"{base}_{s}"])
        else:
            problems.append(f"material {slot}: no {s} texture")
    mel.set_material_instance_vector_parameter_value(mi, "Tint", linear(hexc) if hexc else ue.LinearColor(1, 1, 1, 1))
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi)
    made[slot] = mi
    return mi


# The sign's bulbs: lit from inside, warm rather than white.
def bulb_material():
    path = f"{root}/Materials/M_Opening_Bulb"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    m = tools.create_asset("M_Opening_Bulb", root + "/Materials", ue.Material, ue.MaterialFactoryNew())
    m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
    glow = mel.create_material_expression(m, ue.MaterialExpressionConstant3Vector, -300, 0)
    glow.set_editor_property("constant", ue.LinearColor(2.0, 0.55, 0.09, 1.0))
    if not mel.connect_material_property(glow, "", ue.MaterialProperty.MP_EMISSIVE_COLOR):
        problems.append("bulb: the glow did not connect")
    mel.recompile_material(m)
    assets.save_loaded_asset(m)


# The dust: a soft, uneven, see-through puff that takes the scene's light. Opening.cpp sets Tint, Alpha and Spin.
def dust_material():
    path = f"{root}/Materials/M_Opening_Dust"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    m = tools.create_asset("M_Opening_Dust", root + "/Materials", ue.Material, ue.MaterialFactoryNew())
    m.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("translucency_lighting_mode",
                          ue.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    m.set_editor_property("two_sided", True)
    tint = mel.create_material_expression(m, ue.MaterialExpressionVectorParameter, -600, -200)
    tint.set_editor_property("parameter_name", "Tint")
    alpha = mel.create_material_expression(m, ue.MaterialExpressionScalarParameter, -900, 200)
    alpha.set_editor_property("parameter_name", "Alpha")
    spin = mel.create_material_expression(m, ue.MaterialExpressionScalarParameter, -900, 300)
    spin.set_editor_property("parameter_name", "Spin")
    uv = mel.create_material_expression(m, ue.MaterialExpressionTextureCoordinate, -900, 100)
    puff = mel.create_material_expression(m, ue.MaterialExpressionCustom, -500, 150)
    puff.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT1)
    inputs = []
    for name in ("UV", "Alpha", "Spin"):
        i = ue.CustomInput()
        i.set_editor_property("input_name", name)
        inputs.append(i)
    puff.set_editor_property("inputs", inputs)
    puff.set_editor_property("code", """float a = Spin * 6.2832;
float2 p = (UV - 0.5) * 2;
p = float2(p.x * cos(a) - p.y * sin(a), p.x * sin(a) + p.y * cos(a));
float n = 0.5 + 0.22 * sin(p.x * 5.1 + 1.7 * sin(p.y * 4.3 + a)) + 0.18 * sin(p.y * 8.7 + 2.1 * sin(p.x * 6.9)) + 0.1 * sin((p.x + p.y) * 15.1);
float edge = saturate(1 - length(p) * (1.02 + 0.3 * (0.5 - n)));
return saturate(edge * edge * (0.75 + 0.9 * n)) * Alpha;""")
    for source_node, name in ((uv, "UV"), (alpha, "Alpha"), (spin, "Spin")):
        if not mel.connect_material_expressions(source_node, "", puff, name):
            problems.append(f"dust: {name} did not connect")
    mel.connect_material_property(tint, "", ue.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(puff, "", ue.MaterialProperty.MP_OPACITY)
    mel.recompile_material(m)
    assets.save_loaded_asset(m)


try:
    dust_material()
    bulb_material()
except Exception as e:
    problems.append(f"dust material: {e}")

# 3. The pickup's parts.
for part, size in PARTS.items():
    ui = ue.FbxImportUI()
    ui.set_editor_property("automated_import_should_detect_type", False)
    ui.set_editor_property("mesh_type_to_import", ue.FBXImportType.FBXIT_STATIC_MESH)
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    data = ui.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("generate_lightmap_u_vs", False)
    data.set_editor_property("import_uniform_scale", 100.0)
    tools.import_asset_tasks([task(os.path.join(source, f"SM_{part}.fbx"), root, f"SM_{part}", ui)])
    path = f"{root}/SM_{part}"
    if not assets.does_asset_exist(path):
        problems.append(f"{part}: import failed")
        continue
    mesh = assets.load_asset(path)
    if master:
        for i, m in enumerate(list(mesh.get_editor_property("static_materials"))):
            mesh.set_material(i, instance(str(m.get_editor_property("material_slot_name"))))
    assets.save_loaded_asset(mesh)
    box = mesh.get_bounding_box()
    got = (box.max.x - box.min.x, box.max.y - box.min.y, box.max.z - box.min.z)
    line = f"{part}: {got[0]:.0f} x {got[1]:.0f} x {got[2]:.0f} cm, y from {box.min.y:.0f} to {box.max.y:.0f}"
    report.append(line)
    if any(abs(a - b) > 4 for a, b in zip(got, size)):
        problems.append(f"{line} (expected {size})")
    # The driver's door hangs from its hinge towards the back, which is -X.
    if part == "PickupDoor" and box.max.x > 20:
        problems.append("PickupDoor faces the wrong way")

# 4. The owner and their clips.
skeleton_path = f"{root}/SKEL_Owner"
skeleton = assets.load_asset(skeleton_path) if assets.does_asset_exist(skeleton_path) else None
ui = ue.FbxImportUI()
for name, value in (("automated_import_should_detect_type", False),
                    ("mesh_type_to_import", ue.FBXImportType.FBXIT_SKELETAL_MESH),
                    ("original_import_type", ue.FBXImportType.FBXIT_SKELETAL_MESH), ("import_mesh", True),
                    ("import_as_skeletal", True), ("import_animations", False), ("import_materials", False),
                    ("import_textures", False), ("create_physics_asset", False)):
    ui.set_editor_property(name, value)
if skeleton:
    ui.set_editor_property("skeleton", skeleton)
data = ui.get_editor_property("skeletal_mesh_import_data")
data.set_editor_property("import_morph_targets", False)
data.set_editor_property("use_t0_as_ref_pose", False)
data.set_editor_property("import_uniform_scale", 100.0)
tools.import_asset_tasks([task(os.path.join(source, "SK_Owner.fbx"), root, "SK_Owner", ui)])
if not assets.does_asset_exist(root + "/SK_Owner"):
    problems.append("Owner: mesh import failed")
else:
    mesh = assets.load_asset(root + "/SK_Owner")
    if not skeleton:
        made_path = mesh.get_editor_property("skeleton").get_path_name().split(".")[0]
        if made_path != skeleton_path:
            assets.rename_asset(made_path, skeleton_path)
        skeleton = assets.load_asset(skeleton_path)
    if master:
        mats = list(mesh.get_editor_property("materials"))
        for m in mats:
            m.set_editor_property("material_interface", instance(str(m.get_editor_property("material_slot_name"))))
        mesh.set_editor_property("materials", mats)
    assets.save_loaded_asset(mesh)
    b = mesh.get_imported_bounds()
    low, high = b.origin.z - b.box_extent.z, b.origin.z + b.box_extent.z
    line = f"Owner: {len(mesh.get_editor_property('materials'))} materials, {low:.0f} to {high:.0f} cm tall"
    report.append(line)
    if abs(low) > 5 or not 165 < high < 185:
        problems.append(line + " (expected about 0 to 173)")
    for clip, seconds in CLIPS.items():
        ui = ue.FbxImportUI()
        for name, value in (("automated_import_should_detect_type", False),
                            ("mesh_type_to_import", ue.FBXImportType.FBXIT_ANIMATION),
                            ("original_import_type", ue.FBXImportType.FBXIT_ANIMATION), ("import_mesh", False),
                            ("import_as_skeletal", True), ("import_animations", True), ("import_materials", False),
                            ("import_textures", False), ("skeleton", skeleton)):
            ui.set_editor_property(name, value)
        data = ui.get_editor_property("anim_sequence_import_data")
        data.set_editor_property("animation_length", ue.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
        data.set_editor_property("remove_redundant_keys", False)
        data.set_editor_property("import_uniform_scale", 100.0)
        tools.import_asset_tasks([task(os.path.join(source, "anims", clip + ".fbx"), root + "/Anims", clip, ui)])
        path = f"{root}/Anims/{clip}"
        if not assets.does_asset_exist(path):
            for found in assets.list_assets(root + "/Anims", recursive=False):
                if found.split("/")[-1].split(".")[0].startswith(clip + "_"):
                    assets.rename_asset(found.split(".")[0], path)
                    break
        if not assets.does_asset_exist(path):
            problems.append(f"{clip}: import failed")
            continue
        anim = assets.load_asset(path)
        line = f"{clip}: {anim.get_play_length():.2f} s"
        if abs(anim.get_play_length() - seconds) > .05:
            problems.append(f"{line} (expected {seconds})")
        try:
            pose = ue.AnimPoseExtensions.get_anim_pose_at_time(anim, 0.0, ue.AnimPoseEvaluationOptions())
            hip = ue.AnimPoseExtensions.get_bone_pose(pose, "pelvis", ue.AnimPoseSpaces.WORLD).translation
            line += f", hips start at ({hip.x:.0f}, {hip.y:.0f}, {hip.z:.0f})"
            # In the driver's seat of the parked pickup, in the set's own centimetres.
            if clip == "A_Arrive" and (abs(hip.x + 1020) > 15 or abs(hip.y - 48) > 15 or abs(hip.z - 92) > 15):
                problems.append(line + " (expected about -1020, 48, 92)")
        except Exception as e:
            line += f" (pose check skipped: {e})"
        report.append(line)

log = os.path.join(project, "Saved", "OpeningImport.log")
verdict = "OPENING IMPORT " + ("OK" if not problems else f"FINISHED WITH {len(problems)} PROBLEMS")
with open(log, "w") as f:
    f.write("\n".join(report + ["", "PROBLEMS:"] + problems + ["", verdict, ""]))
for line in report:
    ue.log(line)
for p in problems:
    ue.log_warning(p)
ue.log(verdict)
