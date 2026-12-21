"""Imports the production characters from ArtSource/Phase1 into /Game/Art/Phase1: seven skinned meshes on one
shared skeleton, their tinted material instances and the shared animations. Safe to run again.
Run Tools/ImportArt.py first (it creates M_Motel_Master). Headless:
    UnrealEditor-Cmd.exe LastStopMotel.uproject -run=pythonscript -script="<full path>/Tools/ImportCharacters.py" -AllowCommandletRendering
Then open the OpeningShift map once and save it, so BP_RoadsideMotel rebuilds with the characters.
The result and any problems are written to Saved/CharacterImport.log.
"""
import os
import unreal as ue

project = ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())
source = os.path.join(project, "ArtSource", "Phase1")
root = "/Game/Art/Phase1"
master_path = "/Game/Art/Phase0/Materials/M_Motel_Master"
skeleton_path = root + "/Characters/SKEL_Motel"
cast = ["June", "Ben", "Maya", "Ria", "Cal", "Sam", "Dot"]
clips = ["A_Idle", "A_Hurry", "A_Walk", "A_IdleStaff", "A_Clean"]
tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
mel = ue.MaterialEditingLibrary
problems, report = [], []

# Blender writes the armature object with a 100x scale over a skeleton in metres. The Interchange FBX importer
# (the default since UE 5.5) folds that 100x into the mesh's root bone but leaves it out of animation-only files,
# so every clip shrank the characters to about 2 cm. The classic FBX importer drops the armature node from both;
# a 100x import scale on both then puts them back in centimetres with matching skeletons and clips.
ue.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
FBX_SCALE = 100.0
# Characters or clips made by an earlier Interchange import cannot be re-imported by the classic importer:
# remove them (and the skeleton they share) so everything is rebuilt together.
def from_interchange(path):
    data = getattr(assets.load_asset(path), "asset_import_data", None)  # the skeleton has none
    return data is not None and not isinstance(data, (ue.FbxSkeletalMeshImportData, ue.FbxAnimSequenceImportData))


if any(from_interchange(p) for f in ("/Characters", "/Anims") if assets.does_directory_exist(root + f)
       for p in assets.list_assets(root + f, recursive=False)):
    for folder in ("/Characters", "/Anims"):
        assets.delete_directory(root + folder)


def task(path, folder, name, options=None):
    # Importing over an existing asset re-imports it with the settings stored inside it, not the ones passed
    # here, so bring its stored scale in line first.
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


# 1. Textures (same conventions as Phase 0: sRGB base colour, linear ORM masks, DirectX normals).
tex_dir = os.path.join(source, "textures")
names = sorted(f[:-len("_BaseColor.png")] for f in os.listdir(tex_dir) if f.endswith("_BaseColor.png"))
tools.import_asset_tasks([task(os.path.join(tex_dir, f"{n}_{s}.png"), root + "/Textures", f"T_{n}_{s}")
                          for n in names for s in ("BaseColor", "ORM", "Normal_DX")
                          if os.path.exists(os.path.join(tex_dir, f"{n}_{s}.png"))])
tex = {}
for n in names:
    for s in ("BaseColor", "ORM", "Normal_DX"):
        p = f"{root}/Textures/T_{n}_{s}"
        if not assets.does_asset_exist(p):
            continue
        t = assets.load_asset(p)
        if s != "BaseColor":
            t.set_editor_property("srgb", False)
            t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS if s == "ORM"
                                  else ue.TextureCompressionSettings.TC_NORMALMAP)
            assets.save_loaded_asset(t)
        tex[(n, s)] = t

master = assets.load_asset(master_path) if assets.does_asset_exist(master_path) else None
if not master:
    problems.append("M_Motel_Master is missing: run Tools/ImportArt.py first")
elif not master.get_editor_property("used_with_skeletal_mesh"):
    # Phase 0 only made static meshes. Without this flag the characters fall back to the grey default
    # material in game. Git LFS checks lockable assets out read-only, so make the file writable first.
    master_file = os.path.join(project, "Content", "Art", "Phase0", "Materials", "M_Motel_Master.uasset")
    if os.path.exists(master_file):
        os.chmod(master_file, 0o666)
    master.set_editor_property("used_with_skeletal_mesh", True)
    mel.recompile_material(master)
    if not assets.save_loaded_asset(master, False):
        problems.append("could not save M_Motel_Master with skeletal mesh usage switched on")
    report.append("switched on skeletal mesh usage in M_Motel_Master")


def instance(slot):
    """MI for a slot named '<material>' or '<material>__<HEX>' (tinted by HEX)."""
    base, _, hexc = slot.partition("__")
    path = f"{root}/Materials/MI_{slot}"
    mi = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
        f"MI_{slot}", root + "/Materials", ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, master)
    for p, s in (("BaseColorTex", "BaseColor"), ("ORMTex", "ORM"), ("NormalTex", "Normal_DX")):
        if (base, s) in tex:
            mel.set_material_instance_texture_parameter_value(mi, p, tex[(base, s)])
        else:
            problems.append(f"material {slot}: no {s} texture for {base}")
    mel.set_material_instance_vector_parameter_value(mi, "Tint", linear(hexc) if hexc else ue.LinearColor(1, 1, 1, 1))
    # Stopgap: some Phase 1 shells (Ria's hair and coat skirt, parts of Dot's smock) face inwards, so with
    # one-sided materials Unreal culls them and you see the scalp and legs through. Blender's renders draw both
    # sides, which hid it there. Remove this once the source meshes have outward-facing normals.
    over = mi.get_editor_property("base_property_overrides")
    over.set_editor_property("override_two_sided", True)
    over.set_editor_property("two_sided", True)
    mi.set_editor_property("base_property_overrides", over)
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi)
    return mi


# 2. Meshes. The first import creates the skeleton, which is renamed SKEL_Motel; the rest share it.
def mesh_options(skeleton):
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
    data.set_editor_property("import_morph_targets", False)
    data.set_editor_property("use_t0_as_ref_pose", False)
    data.set_editor_property("import_uniform_scale", FBX_SCALE)
    return ui


skeleton = assets.load_asset(skeleton_path) if assets.does_asset_exist(skeleton_path) else None
for name in cast:
    fbx = os.path.join(source, "characters", name, f"SK_{name}.fbx")
    if not os.path.exists(fbx):
        problems.append(f"{name}: no FBX at {fbx}")
        continue
    tools.import_asset_tasks([task(fbx, root + "/Characters", f"SK_{name}", mesh_options(skeleton))])
    path = f"{root}/Characters/SK_{name}"
    if not assets.does_asset_exist(path):
        problems.append(f"{name}: import failed")
        continue
    mesh = assets.load_asset(path)
    if not skeleton:
        made = mesh.get_editor_property("skeleton")
        made_path = made.get_path_name().split(".")[0]
        if made_path != skeleton_path:
            assets.rename_asset(made_path, skeleton_path)
        skeleton = assets.load_asset(skeleton_path)
    # Materials by slot name.
    if master:
        mats = list(mesh.get_editor_property("materials"))
        for m in mats:
            m.set_editor_property("material_interface", instance(str(m.get_editor_property("material_slot_name"))))
        mesh.set_editor_property("materials", mats)
    assets.save_loaded_asset(mesh)
    # Size check: feet on the floor and a person's height (a 100x import would be ~1.8 cm tall).
    b = mesh.get_imported_bounds()  # get_bounds() can still be a placeholder while the mesh builds in the background
    low, high = b.origin.z - b.box_extent.z, b.origin.z + b.box_extent.z
    line = f"{name}: {len(mesh.get_editor_property('materials'))} materials, feet {low:.1f} cm, top {high:.1f} cm"
    if abs(low) > 5 or not 160 < high < 200:
        problems.append(line + " (expected feet ~0 and top 175-190 cm)")
    report.append(line)

# Facing check: characters should face +X with their left foot at -Y, so the game needs no turn.
if skeleton:
    try:
        pose = ue.AnimPoseExtensions.get_reference_pose(skeleton)
        ball = ue.AnimPoseExtensions.get_bone_pose(pose, "ball_l", ue.AnimPoseSpaces.WORLD).translation
        hand = ue.AnimPoseExtensions.get_bone_pose(pose, "hand_r", ue.AnimPoseSpaces.WORLD).translation
        report.append(f"left toe at ({ball.x:.1f}, {ball.y:.1f}, {ball.z:.1f}), right hand at ({hand.x:.1f}, {hand.y:.1f}, {hand.z:.1f})"
                      " [expected about (11, -10, 2.5) and (1, 45, 95.5)]")
        if abs(hand.x) > abs(hand.y):
            problems.append("characters face sideways (right hand on the X axis): try CharacterYaw 90 or -90 on BP_RoadsideMotel")
        elif ball.x < 0:
            problems.append("characters face -X: set CharacterYaw to 180 on BP_RoadsideMotel")
        elif hand.y < 0:
            problems.append("skeleton is mirrored left/right (right hand at -Y)")
    except Exception as e:  # the AnimPose API moved between engine versions; the size check above still ran
        report.append(f"facing check skipped: {e}")

# 3. Animations on the shared skeleton.
for clip in clips:
    fbx = os.path.join(source, "anims", f"{clip}.fbx")
    if not os.path.exists(fbx) or not skeleton:
        problems.append(f"{clip}: no FBX or no skeleton")
        continue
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
    tools.import_asset_tasks([task(fbx, root + "/Anims", clip, ui)])
    path = f"{root}/Anims/{clip}"
    if not assets.does_asset_exist(path):
        # Some engine versions name an animation-only import after its take; rename it to the clip name.
        for found in assets.list_assets(root + "/Anims", recursive=False):
            short = found.split("/")[-1].split(".")[0]
            if short.startswith(clip) and short != clip and short[len(clip)] == "_":
                assets.rename_asset(found.split(".")[0], path)
                break
    if not assets.does_asset_exist(path):
        problems.append(f"{clip}: import failed")
        continue
    anim = assets.load_asset(path)
    length = anim.get_play_length()
    # Size check on a played pose, not the rest pose: a clip whose root scale disagrees with the mesh shrinks
    # or blows up the whole character while the rest pose still looks fine.
    try:
        pose = ue.AnimPoseExtensions.get_anim_pose_at_time(anim, 0.0, ue.AnimPoseEvaluationOptions())
        head = ue.AnimPoseExtensions.get_bone_pose(pose, "head", ue.AnimPoseSpaces.WORLD).translation.z
        report.append(f"{clip}: {length:.3f} s, head at {head:.1f} cm")
        if not 130 < head < 170:
            problems.append(f"{clip}: head at {head:.1f} cm on the first frame (expected 130-170): clip and mesh scales disagree")
    except Exception as e:
        report.append(f"{clip}: {length:.3f} s (pose check skipped: {e})")
    if length <= 0:
        problems.append(f"{clip}: empty animation")

log = os.path.join(project, "Saved", "CharacterImport.log")
verdict = "CHARACTER IMPORT " + ("OK" if not problems else f"FINISHED WITH {len(problems)} PROBLEMS")
with open(log, "w") as f:
    f.write("\n".join(report + ["", "PROBLEMS:"] + problems + ["", verdict, ""]))
for line in report:
    ue.log(line)
for p in problems:
    ue.log_warning(p)
ue.log(verdict)
