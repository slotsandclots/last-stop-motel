"""Imports the outdoor art from ArtSource/Phase3 into /Game/Art/Phase3. Safe to run again: assets are replaced.
Headless:
    UnrealEditor-Cmd.exe LastStopMotel.uproject -run=pythonscript -script="<full path>/Tools/ImportExterior.py" -AllowCommandletRendering
Then open the OpeningShift map once and save it, so BP_RoadsideMotel rebuilds with the art.
The result and any problems are written to Saved/ExteriorImport.log.

Every surface is laid on by world position (three flat projections blended by the way a face points), so boxes and
models need no UVs and the pattern keeps its real size. Texture pairs, from ArtSource/Phase3/textures:
    <surface>_D.png   colour detail with a linear mean of 0.4; the material multiplies it by Tint / 0.4
    <surface>_NR.png  R,G = slope of the surface (0.5 is flat), B = roughness
Mesh slots are named <surface>__<HEX>, or <surface>__<HEX>__glow for lit parts. The game makes its own tinted
copies of MI_<surface> for the plain boxes (AMotelSite::Surface).
"""
import json
import os
import unreal as ue

project = ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())
source = os.path.join(project, "ArtSource", "Phase3")
root = "/Game/Art/Phase3"
tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
mel = ue.MaterialEditingLibrary
problems, report = [], []
ue.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
FBX_SCALE = 100.0
surfaces = json.load(open(os.path.join(source, "textures", "surfaces.json")))
models = json.load(open(os.path.join(source, "models.json")))


def linear(hexc):
    c = [int(hexc[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    c = [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c]
    return ue.LinearColor(c[0], c[1], c[2], 1)


def task(path, folder, name, options=None):
    if assets.does_asset_exist(f"{folder}/{name}"):
        # A reimport keeps the settings stored with the asset.
        data = assets.load_asset(f"{folder}/{name}").get_editor_property("asset_import_data")
        if isinstance(data, ue.FbxStaticMeshImportData):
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


# 1. Textures.
tools.import_asset_tasks([task(os.path.join(source, "textures", f"{n}_{s}.png"), root + "/Textures", f"T_{n}_{s}")
                          for n in surfaces for s in ("D", "NR")])
tex = {}
for n in surfaces:
    for s in ("D", "NR"):
        path = f"{root}/Textures/T_{n}_{s}"
        if not assets.does_asset_exist(path):
            problems.append(f"texture {n}_{s} did not import")
            continue
        t = assets.load_asset(path)
        if s == "NR":
            t.set_editor_property("srgb", False)
            t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS)
        assets.save_loaded_asset(t)
        tex[n, s] = t

# 2. The master material. Rebuilt from nothing each time, so a change here always arrives.
path = root + "/Materials/M_Motel_World"
master = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(
    "M_Motel_World", root + "/Materials", ue.Material, ue.MaterialFactoryNew())
mel.delete_all_material_expressions(master)
spot = [0]


def node(cls, *inputs, **props):
    """A new expression with its first inputs wired to (node, output name) pairs or nodes; names go by position."""
    spot[0] += 1
    e = mel.create_material_expression(master, cls, -2600 + (spot[0] % 12) * 200, (spot[0] // 12) * 220)
    for k, v in props.items():
        e.set_editor_property(k, v)
    names = PINS.get(cls, ("",))
    for pin, src in zip(names, inputs):
        n, out = src if isinstance(src, tuple) else (src, "")
        if not mel.connect_material_expressions(n, out, e, pin):
            problems.append(f"material: {cls.__name__}.{pin or 'input'} did not connect")
    return e


AB = ("A", "B")
PINS = {ue.MaterialExpressionMultiply: AB, ue.MaterialExpressionAdd: AB, ue.MaterialExpressionDivide: AB,
        ue.MaterialExpressionSubtract: AB, ue.MaterialExpressionAppendVector: AB,
        ue.MaterialExpressionLinearInterpolate: ("A", "B", "Alpha"), ue.MaterialExpressionPower: ("Base", "Exp"),
        ue.MaterialExpressionTextureSampleParameter2D: ("UVs",)}


def mul(a, b): return node(ue.MaterialExpressionMultiply, a, b)
def add(a, b): return node(ue.MaterialExpressionAdd, a, b)
def const(v): return node(ue.MaterialExpressionConstant, r=v)
def scalar(name, v): return node(ue.MaterialExpressionScalarParameter, parameter_name=name, default_value=v)


def mask(src, channels):
    return node(ue.MaterialExpressionComponentMask, src, r="r" in channels, g="g" in channels, b="b" in channels, a=False)


def sample(kind, uv):
    first = tex["asphalt", kind]
    st = ue.MaterialSamplerType.SAMPLERTYPE_COLOR if kind == "D" else ue.MaterialSamplerType.SAMPLERTYPE_MASKS
    return node(ue.MaterialExpressionTextureSampleParameter2D, uv, parameter_name=kind + "Tex", texture=first, sampler_type=st)


world = node(ue.MaterialExpressionWorldPosition)
# "Local" 1 lays the pattern on by the mesh's own position, for parts that move, such as the doors.
own = node(ue.MaterialExpressionTransformPosition, world, transform_source_type=ue.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
           transform_type=ue.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
where = node(ue.MaterialExpressionDivide, node(ue.MaterialExpressionLinearInterpolate, world, own, scalar("Local", 0)), scalar("TileSize", 300))
face = node(ue.MaterialExpressionVertexNormalWS)
# How much each projection counts: sharp, so a pattern only blends round a corner.
sharp = node(ue.MaterialExpressionPower, node(ue.MaterialExpressionAbs, face), const(6))
total = add(add(mask(sharp, "r"), mask(sharp, "g")), mask(sharp, "b"))
weight = node(ue.MaterialExpressionDivide, sharp, total)
# Seen along X the pattern lies in (Y, Z), along Y in (X, Z), and from above in (X, Y). A texture's row 0 is v = 1.
flip = node(ue.MaterialExpressionConstant2Vector, r=1, g=-1)
planes = {"r": mul(mask(where, "gb"), flip), "g": mul(mask(where, "rb"), flip), "b": mul(mask(where, "rg"), flip)}
colour = rough = slope = None
zero = const(0)
for axis, uv in planes.items():
    w = mask(weight, axis)
    d, nr = sample("D", uv), sample("NR", uv)
    c, r = mul((d, "RGB"), w), mul((nr, "B"), w)
    tilt = mul(node(ue.MaterialExpressionSubtract, mask((nr, "RGB"), "rg"), const(.5)), mul(w, const(2)))
    u, v = mask(tilt, "r"), mask(tilt, "g")
    parts = {"r": (zero, u, v), "g": (u, zero, v), "b": (u, v, zero)}[axis]
    bend = node(ue.MaterialExpressionAppendVector, node(ue.MaterialExpressionAppendVector, parts[0], parts[1]), parts[2])
    colour, rough, slope = (c, r, bend) if colour is None else (add(colour, c), add(rough, r), add(slope, bend))
# Large, slow variation from the same texture, so open ground doesn't show its repeat.
wide = sample("D", mul(planes["b"], const(.137)))
broad = node(ue.MaterialExpressionLinearInterpolate, const(1), mul((wide, "RGB"), const(2.5)), scalar("Broad", 0))
tint = node(ue.MaterialExpressionVectorParameter, parameter_name="Tint", default_value=ue.LinearColor(1, 1, 1, 1))
base = mul(mul(mul(colour, const(2.5)), broad), mask(tint, "rgb"))
normal = node(ue.MaterialExpressionNormalize, add(face, mul(slope, scalar("Relief", 1))))
P = ue.MaterialProperty
for src, prop in ((base, P.MP_BASE_COLOR), (rough, P.MP_ROUGHNESS), (normal, P.MP_NORMAL),
                  (scalar("Metal", 0), P.MP_METALLIC), (mul(base, scalar("Glow", 0)), P.MP_EMISSIVE_COLOR)):
    if not mel.connect_material_property(src, "", prop):
        problems.append(f"material: {prop} did not connect")
master.set_editor_property("tangent_space_normal", False)
mel.recompile_material(master)
assets.save_loaded_asset(master)


# 3. One instance per surface, and one per surface and colour used on a mesh.
# Lit parts are small bulbs. The drinks machine's window is a whole panel, which would wash out its signs at that strength.
PANELS = {"FFE3B8": .8}


def instance(name, surface, tint_hex=None, glow=False):
    p = f"{root}/Materials/MI_{name}"
    mi = assets.load_asset(p) if assets.does_asset_exist(p) else tools.create_asset(
        f"MI_{name}", root + "/Materials", ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    s = surfaces[surface]
    mel.set_material_instance_parent(mi, master)
    for kind in ("D", "NR"):
        mel.set_material_instance_texture_parameter_value(mi, kind + "Tex", tex[surface, kind])
    for k, v in (("TileSize", s["tile"]), ("Broad", .8 if s["macro"] else 0), ("Metal", s["metallic"]), ("Glow", PANELS.get(tint_hex, 4) if glow else 0)):
        mel.set_material_instance_scalar_parameter_value(mi, k, v)
    if tint_hex:
        mel.set_material_instance_vector_parameter_value(mi, "Tint", linear(tint_hex))
    mel.update_material_instance(mi)
    assets.save_loaded_asset(mi)
    return mi


for n in surfaces:
    instance(n, n)
slots = {}
for m in models.values():
    for s in m["slots"]:
        if s not in slots:
            part = s.split("__")
            slots[s] = instance(s, part[0], "1D8283" if part[1] == "Door" else part[1], "glow" in part)

# 4. Meshes: pivot at the placeholder's pivot, no collision (the placeholders keep it).
jobs = []
for n in models:
    ui = ue.FbxImportUI()
    for k, v in (("import_mesh", True), ("import_as_skeletal", False), ("import_materials", False), ("import_textures", False), ("import_animations", False)):
        ui.set_editor_property(k, v)
    data = ui.get_editor_property("static_mesh_import_data")
    # Blender writes these files in metres, and the classic importer needs telling (as in ImportPhase2.py).
    data.set_editor_property("import_uniform_scale", FBX_SCALE)
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("generate_lightmap_u_vs", False)
    data.set_editor_property("normal_import_method", ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    jobs.append(task(os.path.join(source, "props", n, f"SM_{n}.fbx"), root + "/Meshes", f"SM_{n}", ui))
tools.import_asset_tasks(jobs)
for n, m in models.items():
    p = f"{root}/Meshes/SM_{n}"
    if not assets.does_asset_exist(p):
        problems.append(f"{n}: import failed")
        continue
    mesh = assets.load_asset(p)
    for i, s in enumerate(mesh.get_editor_property("static_materials")):
        name = str(s.get_editor_property("material_slot_name"))
        if name in slots:
            mesh.set_material(i, slots[name])
        else:
            problems.append(f"{n}: no material for slot {name}")
    assets.save_loaded_asset(mesh)
    box = mesh.get_bounding_box()
    got = [box.min.x, box.min.y, box.min.z, box.max.x, box.max.y, box.max.z]
    off = max(abs(a - b) for a, b in zip(got, m["min"] + m["max"]))
    report.append(f"{n}: {m['tris']} triangles, bounds off by {off:.1f} cm")
    if off > 1:
        problems.append(f"{n}: bounds {[round(x, 1) for x in got]}, expected {m['min'] + m['max']}")

log = os.path.join(project, "Saved", "ExteriorImport.log")
verdict = "EXTERIOR IMPORT " + ("OK" if not problems else f"FINISHED WITH {len(problems)} PROBLEMS, see {log}")
with open(log, "w") as f:
    f.write("\n".join(report + ["", "PROBLEMS:"] + problems + ["", verdict, ""]))
for p in problems:
    ue.log_warning(p)
ue.log(verdict)
