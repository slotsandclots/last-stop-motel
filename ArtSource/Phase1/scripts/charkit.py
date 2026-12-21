"""Shared helpers for the Phase 1 character team (guests + Dot). Import from Blender (bpy) scripts:
    import sys; sys.path.insert(0, '/home/claude/art/scripts'); import charkit as C
Units: Blender metres. Axis map (same as Phase 0): Blender (x, y, z) = Unreal (X, -Y, Z) / 100.
Characters stand at the origin, feet on z=0, FACING BLENDER +X (= Unreal +X, the game's walking direction).
Their left is Blender +Y (bones *_l), their right is Blender -Y (bones *_r).
"""
import bpy, json, os, math
import mathutils
ROOT = '/home/claude/art/phase1'
TEX = ROOT + '/textures'
CH = ROOT + '/characters'
ANIM = ROOT + '/anims'
for d in (TEX, CH, ANIM): os.makedirs(d, exist_ok=True)

# ---------------------------------------------------------------- skeleton (shared by all 7 characters)
# name: (parent, head xyz, tail xyz). Rest pose: arms hang 30 deg out from vertical (relaxed A-pose).
# Every character uses exactly this skeleton and rest pose so one Unreal Skeleton + one set of anims fits all.
SKELETON = [
 ('root',       None,         (0, 0, 0),          (0, .25, 0)),
 ('pelvis',     'root',       (0, 0, .98),        (0, 0, 1.06)),
 ('spine_01',   'pelvis',     (0, 0, 1.06),       (0, 0, 1.18)),
 ('spine_02',   'spine_01',   (0, 0, 1.18),       (-.005, 0, 1.30)),
 ('spine_03',   'spine_02',   (-.005, 0, 1.30),   (-.01, 0, 1.45)),
 ('neck',       'spine_03',   (-.01, 0, 1.45),    (.005, 0, 1.55)),
 ('head',       'neck',       (.005, 0, 1.55),    (.005, 0, 1.76)),
 ('clavicle_l', 'spine_03',   (.01, .03, 1.42),   (-.01, .17, 1.43)),
 ('upperarm_l', 'clavicle_l', (-.01, .18, 1.43),  (-.02, .325, 1.18)),
 ('lowerarm_l', 'upperarm_l', (-.02, .325, 1.18), (.01, .45, .955)),
 ('hand_l',     'lowerarm_l', (.01, .45, .955),   (.025, .495, .87)),
 ('clavicle_r', 'spine_03',   (.01, -.03, 1.42),  (-.01, -.17, 1.43)),
 ('upperarm_r', 'clavicle_r', (-.01, -.18, 1.43), (-.02, -.325, 1.18)),
 ('lowerarm_r', 'upperarm_r', (-.02, -.325, 1.18), (.01, -.45, .955)),
 ('hand_r',     'lowerarm_r', (.01, -.45, .955),  (.025, -.495, .87)),
 ('thigh_l',    'pelvis',     (0, .10, .94),      (.01, .10, .51)),
 ('calf_l',     'thigh_l',    (.01, .10, .51),    (-.01, .10, .09)),
 ('foot_l',     'calf_l',     (-.01, .10, .09),   (.11, .10, .025)),
 ('ball_l',     'foot_l',     (.11, .10, .025),   (.19, .10, .025)),
 ('thigh_r',    'pelvis',     (0, -.10, .94),     (.01, -.10, .51)),
 ('calf_r',     'thigh_r',    (.01, -.10, .51),   (-.01, -.10, .09)),
 ('foot_r',     'calf_r',     (-.01, -.10, .09),  (.11, -.10, .025)),
 ('ball_r',     'foot_r',     (.11, -.10, .025),  (.19, -.10, .025)),
 # Prop bones: carried things (suitcase, Dot's caddy) are skinned 100% to these so anims can steady them.
 ('prop_r',     'hand_r',     (.02, -.47, .90),   (.02, -.47, .80)),
]
BONES = [b[0] for b in SKELETON]


def build_armature(name='Armature'):
    """Creates the shared skeleton. The object MUST stay named 'Armature': Unreal's FBX importer then drops the
    object node instead of adding it as an extra root bone, so 'root' is the skeleton root."""
    if name in bpy.data.objects: return bpy.data.objects[name]
    arm = bpy.data.armatures.new(name); ob = bpy.data.objects.new(name, arm)
    bpy.context.scene.collection.objects.link(ob)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.object.mode_set(mode='EDIT')
    for n, parent, h, t in SKELETON:
        b = arm.edit_bones.new(n); b.head = h; b.tail = t; b.roll = 0
        if parent:
            b.parent = arm.edit_bones[parent]
            b.use_connect = False
    bpy.ops.object.mode_set(mode='OBJECT')
    for b in arm.bones: b.use_deform = b.name != 'root'
    arm.display_type = 'STICK'
    return ob


# ---------------------------------------------------------------- materials
# Character library. Tintable materials have a near-neutral texture; a slot named '<material>__<HEX>' is tinted
# by that sRGB colour (Unreal: MI_<material>__<HEX> with Tint = HEX). Non-tintable ones are used as-is.
# name: (preview hex, roughness, metallic, tintable)
CHAR_MATERIALS = {
 'skin':          ('C98B62', .55, 0, True),   # soft, slightly mottled; tint = person's skin tone
 'hair':          ('3A2A24', .5, 0, True),    # strand-direction streaks along V; tint = hair colour
 'fabric_twill':  ('B0B0B0', .85, 0, True),   # jackets, smock, coats
 'fabric_knit':   ('B0B0B0', .9, 0, True),    # sweaters, scarf, headscarf
 'fabric_cotton': ('E8E2D6', .85, 0, True),   # shirts, apron, collars
 'denim':         ('3E5066', .8, 0, True),    # trousers (tint near 354455 / 303C4D)
 'leather':       ('5A3A2C', .55, 0, True),   # shoes, belts, suitcase, camera strap
 'rubber_sole':   ('C9A37A', .8, 0, True),
 'plastic_char':  ('3D2D2B', .35, 0, True),   # glasses frames, buttons, caddy tub
 'metal_trim':    ('C9A24A', .3, 1, True),    # earrings, buckles, suitcase latches
 'eye':           ('FFFFFF', .15, 0, False),  # unique 0-1 texture: sclera, iris, pupil, catchlight
 'lens':          ('BFD7DA', .05, 0, False),
 # Added by the character artist (Phase 1): untinted 0-1 palette atlas = eye cells (sclera/iris/pupil/catchlight)
 # + 64 px colour swatches for small parts (soles, frames, metal, trims). Roughness/metal come from its ORM.
 # Needed to stay within 6 material slots per character. Layout: scripts/chars/palette.py.
 'char_atlas':    ('FFFFFF', .5, 0, False),
}


def srgb(h):
    c = [int(h[i:i+2], 16) / 255 for i in (0, 2, 4)]
    return [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c] + [1]


def cmat(name):
    """Material for slot name 'base' or 'base__HEX'. Uses TEX/<base>_BaseColor.png etc. when present."""
    if name in bpy.data.materials: return bpy.data.materials[name]
    base, _, tint = name.partition('__')
    hexc, rough, metal, tintable = CHAR_MATERIALS[base]
    assert not tint or tintable, f'{base} is not tintable'
    m = bpy.data.materials.new(name); m.use_nodes = True
    nt = m.node_tree; p = nt.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = srgb(tint or hexc)
    p.inputs['Roughness'].default_value = rough; p.inputs['Metallic'].default_value = metal
    if base == 'skin':
        p.inputs['Subsurface Weight'].default_value = .15; p.inputs['Subsurface Radius'].default_value = (.01, .004, .002)
    bc = f'{TEX}/{base}_BaseColor.png'
    if os.path.exists(bc):
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(bc, check_existing=True)
        if tint:
            mix = nt.nodes.new('ShaderNodeMix'); mix.data_type = 'RGBA'; mix.blend_type = 'MULTIPLY'
            mix.inputs['Factor'].default_value = 1; mix.inputs[7].default_value = srgb(tint)
            nt.links.new(t.outputs['Color'], mix.inputs[6]); nt.links.new(mix.outputs[2], p.inputs['Base Color'])
        else:
            nt.links.new(t.outputs['Color'], p.inputs['Base Color'])
        orm = f'{TEX}/{base}_ORM.png'
        if os.path.exists(orm):
            o = nt.nodes.new('ShaderNodeTexImage'); o.image = bpy.data.images.load(orm, check_existing=True)
            o.image.colorspace_settings.name = 'Non-Color'
            s = nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(o.outputs['Color'], s.inputs[0])
            nt.links.new(s.outputs[1], p.inputs['Roughness']); nt.links.new(s.outputs[2], p.inputs['Metallic'])
        nrm = f'{TEX}/{base}_Normal.png'
        if os.path.exists(nrm):
            n = nt.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(nrm, check_existing=True)
            n.image.colorspace_settings.name = 'Non-Color'
            nm = nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(n.outputs['Color'], nm.inputs['Color'])
            nt.links.new(nm.outputs['Normal'], p.inputs['Normal'])
    return m


# ---------------------------------------------------------------- export
FBX_COMMON = dict(apply_scale_options='FBX_SCALE_ALL', axis_forward='-Z', axis_up='Y', add_leaf_bones=False,
                  primary_bone_axis='Y', secondary_bone_axis='X', use_armature_deform_only=True,
                  armature_nodetype='NULL', path_mode='STRIP', use_tspace=True, mesh_smooth_type='FACE')


def export_character(name, meshes, arm):
    """SK_<name>.fbx (mesh + skeleton, no animation) and <name>.blend into characters/<name>/.
    meshes: list of mesh objects parented to arm with an Armature modifier, every vertex weighted (max 4 influences)."""
    d = f'{CH}/{name}'; os.makedirs(d, exist_ok=True)
    bpy.ops.object.select_all(action='DESELECT')
    for o in meshes + [arm]: o.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(filepath=f'{d}/SK_{name}.fbx', use_selection=True, object_types={'ARMATURE', 'MESH'},
                             use_mesh_modifiers=True, bake_anim=False, **FBX_COMMON)
    bpy.ops.wm.save_as_mainfile(filepath=f'{d}/{name}.blend')


def export_anim(arm, action, name):
    """anims/A_<name>.fbx: skeleton + one baked action, no mesh. Loops: last frame == first frame pose,
    and the frame range is [start, end) for playback (Unreal plays the full range; we key end = start pose)."""
    arm.animation_data_create(); arm.animation_data.action = action
    sc = bpy.context.scene
    sc.frame_start, sc.frame_end = int(action.frame_range[0]), int(action.frame_range[1])
    bpy.ops.object.select_all(action='DESELECT'); arm.select_set(True); bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(filepath=f'{ANIM}/A_{name}.fbx', use_selection=True, object_types={'ARMATURE'},
                             bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False,
                             bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True,
                             bake_anim_simplify_factor=0.0, **FBX_COMMON)


def check_rig(meshes, arm, max_infl=4):
    """Prints problems: unweighted verts, >max_infl influences, non-skeleton vertex groups. Returns list."""
    probs = []
    for o in meshes:
        names = {g.index: g.name for g in o.vertex_groups}
        bad = [n for n in names.values() if n not in BONES]
        if bad: probs.append(f'{o.name}: groups not in skeleton {bad}')
        unw = over = 0
        for v in o.data.vertices:
            ws = [g for g in v.groups if g.weight > 1e-4 and names.get(g.group) in BONES]
            if not ws: unw += 1
            if len(ws) > max_infl: over += 1
        if unw: probs.append(f'{o.name}: {unw} unweighted verts')
        if over: probs.append(f'{o.name}: {over} verts with >{max_infl} influences')
        if not any(m.type == 'ARMATURE' and m.object == arm for m in o.modifiers): probs.append(f'{o.name}: no Armature modifier')
    print('check_rig:', probs or 'OK')
    return probs


def limit_weights(o, n=4):
    """Keeps the n strongest skeleton influences per vertex and normalizes them (Unreal-friendly skinning)."""
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.object.vertex_group_clean(group_select_mode='ALL', limit=.001)
    bpy.ops.object.vertex_group_limit_total(group_select_mode='ALL', limit=n)
    bpy.ops.object.vertex_group_normalize_all(group_select_mode='ALL', lock_active=False)
