"""Imports Phase 2 characters from ArtSource/Phase2/<Name> into /Game/Art/Phase2/<Name>. Each one is a full
replacement for its Phase 1 version (ArtSlots.cpp picks Phase 2 first) with its own skeleton (SKEL_<Name>),
clips (guests: A_Idle, A_Brisk; staff: see ArtSlots.cpp) and material instances. Safe to run again.
Run Tools/ImportArt.py and Tools/ImportCharacters.py first (M_Motel_Master and the shared Phase 1 textures).
Headless:
    UnrealEditor-Cmd.exe LastStopMotel.uproject -run=pythonscript -script="<full path>/Tools/ImportPhase2.py" -AllowCommandletRendering
Then open the OpeningShift map once and save it, so BP_RoadsideMotel rebuilds with the new character.
The result and any problems are written to Saved/Phase2Import.log.

Source layout per character (exported by the MPFB pipeline, same FBX conventions as Phase 1):
    SK_<Name>.fbx, anims/A_*.fbx, textures/<material>_<BaseColor|ORM|Normal_DX>.png, SLOTS.md, GAITS.md
Guests from the generator live one level down, in ArtSource/Phase2/Generated/<Id>, and go to
/Game/Art/Phase2/Generated/<Id>. They share the textures in Generated/_Shared/textures (imported once into
Generated/Shared/Textures); a texture of the character's own wins over a shared one. Only what is there is imported.
Slots whose material ends in _hair or _browlash are hair cards: they get M_Character_Masked (masked by the
base colour's alpha, two-sided).
"""
import json
import os
import unreal as ue

project = ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())
source = os.path.join(project, "ArtSource", "Phase2")
root = "/Game/Art/Phase2"
master_path = "/Game/Art/Phase0/Materials/M_Motel_Master"
masked_path = root + "/Materials/M_Character_Masked"
CARDS = ("_hair", "_browlash")
tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
mel = ue.MaterialEditingLibrary
problems, report = [], []

# Same importer and scale as Tools/ImportCharacters.py: the classic FBX importer with a 100x uniform scale on
# both meshes and clips (Interchange folds Blender's armature scale into meshes but not into clips).
ue.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
FBX_SCALE = 100.0
# What ArtSlots.cpp moves on a face.
FACE = {"Blink", "Smile", "BrowUp", "Jaw", "Wide", "Round", "LookL", "LookR", "LookU", "LookD"}


def task(path, folder, name, options=None):
    if assets.does_asset_exist(f"{folder}/{name}"):
        data = assets.load_asset(f"{folder}/{name}").get_editor_property("asset_import_data")
        if isinstance(data, (ue.FbxSkeletalMeshImportData, ue.FbxAnimSequenceImportData)):
            data.set_editor_property("import_uniform_scale", FBX_SCALE)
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


master = assets.load_asset(master_path) if assets.does_asset_exist(master_path) else None
if not master:
    problems.append("M_Motel_Master is missing: run Tools/ImportArt.py and Tools/ImportCharacters.py first")
elif not master.get_editor_property("used_with_skeletal_mesh"):
    problems.append("M_Motel_Master is not enabled for skeletal meshes: run Tools/ImportCharacters.py first")


def moves_faces(material):
    """Without this flag a face that moves is drawn in the grey default material outside the editor."""
    if material and not material.get_editor_property("used_with_morph_targets"):
        material.set_editor_property("used_with_morph_targets", True)
        mel.recompile_material(material)
        assets.save_loaded_asset(material)
        report.append(f"{material.get_name()} can be used on moving faces")


moves_faces(master)
if assets.does_asset_exist(masked_path):
    moves_faces(assets.load_asset(masked_path))


def masked_master(sample):
    """M_Character_Masked: like M_Motel_Master without Glow, masked by BaseColorTex alpha, two-sided."""
    if assets.does_asset_exist(masked_path):
        return assets.load_asset(masked_path)
    m = tools.create_asset("M_Character_Masked", root + "/Materials", ue.Material, ue.MaterialFactoryNew())
    m.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("opacity_mask_clip_value", 0.33)
    m.set_editor_property("used_with_skeletal_mesh", True)
    m.set_editor_property("used_with_morph_targets", True)
    # Dithered fades the card edges with TAA instead of a hard cut, which reads closer to real hair.
    m.set_editor_property("dither_opacity_mask", True)

    def param(cls, name, x, y):
        e = mel.create_material_expression(m, cls, x, y)
        e.set_editor_property("parameter_name", name)
        return e

    bc = param(ue.MaterialExpressionTextureSampleParameter2D, "BaseColorTex", -900, -300)
    bc.set_editor_property("texture", sample["BaseColor"])
    orm = param(ue.MaterialExpressionTextureSampleParameter2D, "ORMTex", -900, 0)
    orm.set_editor_property("texture", sample["ORM"])
    orm.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_MASKS)
    nrm = param(ue.MaterialExpressionTextureSampleParameter2D, "NormalTex", -900, 300)
    nrm.set_editor_property("texture", sample["Normal_DX"])
    nrm.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    tint = param(ue.MaterialExpressionVectorParameter, "Tint", -900, -500)
    tint.set_editor_property("default_value", ue.LinearColor(1, 1, 1, 1))
    colour = mel.create_material_expression(m, ue.MaterialExpressionMultiply, -500, -350)
    mel.connect_material_expressions(bc, "RGB", colour, "A")
    mel.connect_material_expressions(tint, "", colour, "B")
    mel.connect_material_property(colour, "", ue.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(bc, "A", ue.MaterialProperty.MP_OPACITY_MASK)
    mel.connect_material_property(orm, "R", ue.MaterialProperty.MP_AMBIENT_OCCLUSION)
    mel.connect_material_property(orm, "G", ue.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(orm, "B", ue.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(nrm, "RGB", ue.MaterialProperty.MP_NORMAL)
    # Full shine turns dark hair a dusty grey in the low sun.
    shine = param(ue.MaterialExpressionScalarParameter, "Specular", -500, 150)
    shine.set_editor_property("default_value", 0.12)
    mel.connect_material_property(shine, "", ue.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(m)
    assets.save_loaded_asset(m)
    report.append("created M_Character_Masked")
    return m


def import_textures(folder, dest):
    if not os.path.isdir(folder):
        return {}
    names = sorted(f[:-len("_BaseColor.png")] for f in os.listdir(folder) if f.endswith("_BaseColor.png"))
    tools.import_asset_tasks([task(os.path.join(folder, f"{n}_{s}.png"), dest, f"T_{n}_{s}")
                              for n in names for s in ("BaseColor", "ORM", "Normal_DX")
                              if os.path.exists(os.path.join(folder, f"{n}_{s}.png"))])
    tex = {}
    for n in names:
        for s in ("BaseColor", "ORM", "Normal_DX"):
            p = f"{dest}/T_{n}_{s}"
            if not assets.does_asset_exist(p):
                problems.append(f"texture T_{n}_{s} did not import")
                continue
            t = assets.load_asset(p)
            if s != "BaseColor":
                t.set_editor_property("srgb", False)
                t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS if s == "ORM"
                                      else ue.TextureCompressionSettings.TC_NORMALMAP)
                assets.save_loaded_asset(t)
            tex[(n, s)] = t
    return tex


def instance(slot, tex, dest):
    base, _, hexc = slot.partition("__")
    cards = base.endswith(CARDS)
    if cards:
        parent = masked_master({s: tex.get((base, s)) for s in ("BaseColor", "ORM", "Normal_DX")})
    else:
        parent = master
    path = f"{dest}/MI_{slot}"
    mi = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        f"MI_{slot}", dest, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, parent)
    for p, s in (("BaseColorTex", "BaseColor"), ("ORMTex", "ORM"), ("NormalTex", "Normal_DX")):
        if (base, s) in tex:
            mel.set_material_instance_texture_parameter_value(mi, p, tex[(base, s)])
        else:
            problems.append(f"material {slot}: no {s} texture for {base}")
    mel.set_material_instance_vector_parameter_value(mi, "Tint", linear(hexc) if hexc else ue.LinearColor(1, 1, 1, 1))
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi)
    return mi


def import_character(name, src, dest, shared):
    skeleton_path = f"{dest}/SKEL_{name}"
    fbx = os.path.join(src, f"SK_{name}.fbx")
    if not os.path.exists(fbx):
        problems.append(f"{name}: no FBX at {fbx}")
        return
    tex = {**shared, **import_textures(os.path.join(src, "textures"), dest + "/Textures")}
    skeleton = assets.load_asset(skeleton_path) if assets.does_asset_exist(skeleton_path) else None

    ui = ue.FbxImportUI()
    ui.set_editor_property("automated_import_should_detect_type", False)
    ui.set_editor_property("mesh_type_to_import", ue.FBXImportType.FBXIT_SKELETAL_MESH)
    ui.set_editor_property("original_import_type", ue.FBXImportType.FBXIT_SKELETAL_MESH)
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("create_physics_asset", False)
    if skeleton:
        ui.set_editor_property("skeleton", skeleton)
    data = ui.get_editor_property("skeletal_mesh_import_data")
    data.set_editor_property("import_morph_targets", True)      # the moving face (face.py)
    data.set_editor_property("use_t0_as_ref_pose", False)
    data.set_editor_property("import_uniform_scale", FBX_SCALE)
    tools.import_asset_tasks([task(fbx, dest, f"SK_{name}", ui)])
    path = f"{dest}/SK_{name}"
    if not assets.does_asset_exist(path):
        problems.append(f"{name}: mesh import failed")
        return
    mesh = assets.load_asset(path)
    # Importing over an old mesh keeps its old material slots, so new colours would silently be lost.
    look = os.path.join(src, "look.json")
    if os.path.exists(look):
        with open(look, encoding="utf-8") as f:
            wanted = set(json.load(f).get("slots", []))
        missing = wanted - {str(m.get_editor_property("material_slot_name")) for m in mesh.get_editor_property("materials")}
        if missing:
            problems.append(f"{name}: old materials kept, so {sorted(missing)} are missing: delete {dest} and import again")
    if not skeleton:
        made_path = mesh.get_editor_property("skeleton").get_path_name().split(".")[0]
        if made_path != skeleton_path:
            assets.rename_asset(made_path, skeleton_path)
        skeleton = assets.load_asset(skeleton_path)
    if master:
        mats = list(mesh.get_editor_property("materials"))
        for m in mats:
            m.set_editor_property("material_interface",
                                  instance(str(m.get_editor_property("material_slot_name")), tex, dest + "/Materials"))
        mesh.set_editor_property("materials", mats)
    assets.save_loaded_asset(mesh)
    faces = {str(m) for m in mesh.get_all_morph_target_names()}
    if faces and not FACE <= faces:
        problems.append(f"{name}: the face is missing {sorted(FACE - faces)}")
    report.append(f"{name}: {len(faces)} face shapes")
    b = mesh.get_imported_bounds()
    low, high = b.origin.z - b.box_extent.z, b.origin.z + b.box_extent.z
    line = f"{name}: {len(mesh.get_editor_property('materials'))} materials, feet {low:.1f} cm, top {high:.1f} cm"
    if abs(low) > 5 or not 140 < high < 200:
        problems.append(line + " (expected feet ~0 and top 140-200 cm)")
    report.append(line)

    try:
        pose = ue.AnimPoseExtensions.get_reference_pose(skeleton)
        ball = ue.AnimPoseExtensions.get_bone_pose(pose, "ball_l", ue.AnimPoseSpaces.WORLD).translation
        hand = ue.AnimPoseExtensions.get_bone_pose(pose, "hand_r", ue.AnimPoseSpaces.WORLD).translation
        report.append(f"{name}: left toe at ({ball.x:.1f}, {ball.y:.1f}, {ball.z:.1f}), right hand at "
                      f"({hand.x:.1f}, {hand.y:.1f}, {hand.z:.1f})")
        if abs(hand.x) > abs(hand.y):
            problems.append(f"{name} faces sideways (right hand on the X axis)")
        elif ball.x < 0:
            problems.append(f"{name} faces -X")
        elif hand.y < 0:
            problems.append(f"{name}: skeleton is mirrored left/right (right hand at -Y)")
    except Exception as e:
        report.append(f"{name}: facing check skipped: {e}")

    anim_dir = os.path.join(src, "anims")
    for f in sorted(os.listdir(anim_dir)) if os.path.isdir(anim_dir) else []:
        if not f.endswith(".fbx"):
            continue
        clip = f[:-4]
        ui = ue.FbxImportUI()
        ui.set_editor_property("automated_import_should_detect_type", False)
        ui.set_editor_property("mesh_type_to_import", ue.FBXImportType.FBXIT_ANIMATION)
        ui.set_editor_property("original_import_type", ue.FBXImportType.FBXIT_ANIMATION)
        ui.set_editor_property("import_mesh", False)
        ui.set_editor_property("import_as_skeletal", True)
        ui.set_editor_property("import_animations", True)
        ui.set_editor_property("import_materials", False)
        ui.set_editor_property("import_textures", False)
        ui.set_editor_property("skeleton", skeleton)
        data = ui.get_editor_property("anim_sequence_import_data")
        data.set_editor_property("animation_length", ue.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
        data.set_editor_property("remove_redundant_keys", False)
        data.set_editor_property("import_uniform_scale", FBX_SCALE)
        tools.import_asset_tasks([task(os.path.join(anim_dir, f), dest + "/Anims", clip, ui)])
        path = f"{dest}/Anims/{clip}"
        if not assets.does_asset_exist(path):
            for found in assets.list_assets(dest + "/Anims", recursive=False):
                short = found.split("/")[-1].split(".")[0]
                if short.startswith(clip + "_"):
                    assets.rename_asset(found.split(".")[0], path)
                    break
        if not assets.does_asset_exist(path):
            problems.append(f"{name} {clip}: import failed")
            continue
        anim = assets.load_asset(path)
        length = anim.get_play_length()
        try:
            pose = ue.AnimPoseExtensions.get_anim_pose_at_time(anim, 0.0, ue.AnimPoseEvaluationOptions())
            head = ue.AnimPoseExtensions.get_bone_pose(pose, "head", ue.AnimPoseSpaces.WORLD).translation.z
            report.append(f"{name} {clip}: {length:.3f} s, head at {head:.1f} cm")
            if not 110 < head < 175:
                problems.append(f"{name} {clip}: head at {head:.1f} cm (expected 110-175): clip and mesh scales disagree")
        except Exception as e:
            report.append(f"{name} {clip}: {length:.3f} s (pose check skipped: {e})")
        if length <= 0:
            problems.append(f"{name} {clip}: empty animation")


def characters(folder):
    """Folders that hold a character: those with a matching SK_<Name>.fbx."""
    return sorted(d for d in os.listdir(folder) if os.path.exists(os.path.join(folder, d, f"SK_{d}.fbx"))) \
        if os.path.isdir(folder) else []


generated = os.path.join(source, "Generated")
cast, guests = characters(source), characters(generated)
if not cast and not guests:
    problems.append(f"nothing to import in {source}")
for name in cast:
    import_character(name, os.path.join(source, name), f"{root}/{name}", {})
if guests:
    shared = import_textures(os.path.join(generated, "_Shared", "textures"), root + "/Generated/Shared/Textures")
    for name in guests:
        import_character(name, os.path.join(generated, name), f"{root}/Generated/{name}", shared)

log = os.path.join(project, "Saved", "Phase2Import.log")
verdict = "PHASE 2 IMPORT " + ("OK" if not problems else f"FINISHED WITH {len(problems)} PROBLEMS")
with open(log, "w") as f:
    f.write("\n".join(report + ["", "PROBLEMS:"] + problems + ["", verdict, ""]))
for line in report:
    ue.log(line)
for p in problems:
    ue.log_warning(p)
ue.log(verdict)
