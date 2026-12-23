"""Reviewer helpers (independent of the artists' ckit)."""
import sys, math, os
sys.path.insert(0, '/home/claude/art/scripts')
import bpy, mathutils
import charkit as C
P1 = '/home/claude/art/phase1'
OUT = P1 + '/review/fix1'
os.makedirs(OUT, exist_ok=True)
NAMES = ['June', 'Ben', 'Maya', 'Ria', 'Cal', 'Sam', 'Dot']
GUESTS = NAMES[:6]

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True); _mats.clear(); _acts.clear()

def import_char(name, loc=(0, 0, 0), suffix=''):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=f'{P1}/characters/{name}/SK_{name}.fbx', ignore_leaf_bones=False,
                             automatic_bone_orientation=False, primary_bone_axis='Y', secondary_bone_axis='X',
                             use_anim=False)
    new = [o for o in bpy.data.objects if o not in before]
    arm = [o for o in new if o.type == 'ARMATURE'][0]
    meshes = [o for o in new if o.type == 'MESH']
    arm.name = f'ARM_{name}{suffix}'
    for o in meshes:
        for sl in o.material_slots:
            if sl.material: sl.material = make_mat(sl.material.name.split('.')[0].removeprefix('IMP_'))
    arm.location = loc
    return arm, meshes

_mats = {}
def make_mat(base):
    """Rebuild a slot material from its name with charkit.cmat (like Unreal would build MI_<slot>)."""
    if base in _mats: return _mats[base]
    for m in list(bpy.data.materials):
        if m.name.split('.')[0] == base and m not in _mats.values(): m.name = 'IMP_' + m.name
    m = C.cmat(base); _mats[base] = m
    return m

_acts = {}
def actions():
    if not _acts:
        with bpy.data.libraries.load(f'{P1}/anims/anims.blend', link=False) as (src, dst):
            dst.actions = [a for a in src.actions]
        for a in dst.actions: a.use_fake_user = True; _acts[a.name] = a
    return _acts

def set_action(arm, act, frame_offset=0):
    """Plays act on arm; at scene frame f the arm shows action frame f+frame_offset (via NLA)."""
    ad = arm.animation_data_create()
    tr = ad.nla_tracks.new()
    st = tr.strips.new(act.name, int(-frame_offset), act)
    try:
        st.action_slot = act.slots[0]
    except Exception as e: print('slot', e)
    st.extrapolation = 'HOLD'
    return st

def mat(name, hexc, rough=.7):
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m.use_nodes = True
    p = m.node_tree.nodes['Principled BSDF']; p.inputs['Base Color'].default_value = C.srgb(hexc); p.inputs['Roughness'].default_value = rough
    return m

def box(nm, lo, hi, m):
    bpy.ops.mesh.primitive_cube_add(size=1); o = bpy.context.object; o.name = nm
    o.scale = [(h - l) for l, h in zip(lo, hi)]; o.location = [(h + l) / 2 for l, h in zip(lo, hi)]
    o.data.materials.append(m); return o

def light(nm, kind, loc, power, color, size, target):
    ld = bpy.data.lights.new(nm, kind); ld.energy = power; ld.color = color
    if kind == 'AREA': ld.size = size
    o = bpy.data.objects.new(nm, ld); bpy.context.scene.collection.objects.link(o); o.location = loc
    d = mathutils.Vector(target) - mathutils.Vector(loc)
    o.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler(); return o

def camera(loc, target, lens=50, ortho=None):
    cd = bpy.data.cameras.new('cam'); cd.lens = lens
    if ortho: cd.type = 'ORTHO'; cd.ortho_scale = ortho
    o = bpy.data.objects.new('cam', cd); bpy.context.scene.collection.objects.link(o); o.location = loc
    d = mathutils.Vector(target) - mathutils.Vector(loc)
    o.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler(); bpy.context.scene.camera = o; return o

def world(col, strength):
    w = bpy.data.worlds.new('w'); w.use_nodes = True
    bg = w.node_tree.nodes['Background']; bg.inputs[0].default_value = (*col, 1); bg.inputs[1].default_value = strength
    bpy.context.scene.world = w

def render_setup(res, samples=32):
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = samples
    sc.cycles.use_denoising = True; sc.render.resolution_x, sc.render.resolution_y = res; sc.render.resolution_percentage = 100
    sc.render.threads_mode = 'FIXED'; sc.render.threads = 4
    sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'None'
    sc.cycles.max_bounces = 6; sc.render.fps = 30

def render(path):
    bpy.context.scene.render.filepath = path; bpy.ops.render.render(write_still=True)

def clone(arm, meshes, suffix):
    a2 = arm.copy(); a2.name = arm.name + suffix; bpy.context.scene.collection.objects.link(a2)
    a2.animation_data_clear()
    ms = []
    for o in meshes:
        o2 = o.copy(); o2.name = o.name + suffix; bpy.context.scene.collection.objects.link(o2)
        o2.parent = a2
        for m in o2.modifiers:
            if m.type == 'ARMATURE': m.object = a2
        ms.append(o2)
    return a2, ms

def interior(floor=True, wall_x=None, wall_y=None):
    if floor: box('floor', (-12, -12, -.05), (12, 12, 0), mat('rv_floor', '8A6A52', .75))
    if wall_x is not None: box('wallx', (wall_x - .05, -12, 0), (wall_x, 12, 4), mat('rv_wall', 'D9AE90', .9))
    if wall_y is not None: box('wally', (-12, wall_y, 0), (12, wall_y + .05, 4), mat('rv_wall', 'D9AE90', .9))
    world((1, .85, .72), .45)
