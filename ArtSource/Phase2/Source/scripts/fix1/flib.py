"""Fix-pass helpers: anim loading, rooms, cameras (character artist, review fix 1)."""
import sys, math, os
sys.path.insert(0, '/home/claude/art/scripts'); sys.path.insert(0, '/home/claude/art/scripts/chars')
import bpy, mathutils
import numpy as np
P1 = '/home/claude/art/phase1'
OUT = P1 + '/review/fix1'
_acts = {}


def actions():
    if not _acts:
        with bpy.data.libraries.load(f'{P1}/anims/anims.blend', link=False) as (src, dst):
            dst.actions = [a for a in src.actions]
        for a in dst.actions:
            a.use_fake_user = True; _acts[a.name] = a
    return _acts


def set_action(arm, act, frame_offset=0):
    ad = arm.animation_data_create()
    tr = ad.nla_tracks.new()
    st = tr.strips.new(act.name, int(-frame_offset), act)
    try: st.action_slot = act.slots[0]
    except Exception as e: print('slot', e)
    st.extrapolation = 'HOLD'
    return st


def mat(name, hexc, rough=.7):
    import charkit as C
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name); m.use_nodes = True
    p = m.node_tree.nodes['Principled BSDF']; p.inputs['Base Color'].default_value = C.srgb(hexc)
    p.inputs['Roughness'].default_value = rough
    return m


def box(nm, lo, hi, m):
    me = bpy.data.meshes.new(nm)
    x0, y0, z0 = lo; x1, y1, z1 = hi
    V = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0), (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    F = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
    me.from_pydata(V, [], F); me.materials.append(m)
    o = bpy.data.objects.new(nm, me); bpy.context.scene.collection.objects.link(o); return o


def light(nm, kind, loc, power, color, size, target):
    ld = bpy.data.lights.new(nm, kind); ld.energy = power; ld.color = color
    if kind == 'AREA': ld.size = size
    o = bpy.data.objects.new(nm, ld); bpy.context.scene.collection.objects.link(o); o.location = loc
    d = mathutils.Vector(target) - mathutils.Vector(loc)
    o.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler(); return o


def camera(loc, target, lens=50, ortho=None, name='cam'):
    cd = bpy.data.cameras.new(name); cd.lens = lens; cd.sensor_width = 36
    if ortho: cd.type = 'ORTHO'; cd.ortho_scale = ortho
    o = bpy.data.objects.new(name, cd); bpy.context.scene.collection.objects.link(o); o.location = loc
    d = mathutils.Vector(target) - mathutils.Vector(loc)
    o.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler(); bpy.context.scene.camera = o; return o


def world(col, strength):
    w = bpy.data.worlds.new('w'); w.use_nodes = True
    bg = w.node_tree.nodes['Background']; bg.inputs[0].default_value = (*col, 1); bg.inputs[1].default_value = strength
    bpy.context.scene.world = w


def render_setup(res, samples=32):
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = samples
    sc.cycles.use_denoising = True; sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.resolution_percentage = 100
    sc.render.threads_mode = 'FIXED'; sc.render.threads = 4
    sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'None'
    sc.cycles.max_bounces = 6; sc.render.fps = 30
    sc.render.image_settings.file_format = 'PNG'


def render(path):
    bpy.context.scene.render.filepath = path; bpy.ops.render.render(write_still=True)


def counter_room():
    """Player's view room (same as the reviewer's counter.py): counter top 1.075 m, warm ceiling light."""
    box('floor', (-4, -4, -.05), (4, 4, 0), mat('rv_floor', '7A5A44', .75))
    box('wall', (-1.3, -4, 0), (-1.25, 4, 3), mat('rv_wall', 'D9AE90', .9))
    box('ceil', (-4, -4, 2.9), (4, 4, 3.0), mat('rv_ceil', 'E8D6C4', .9))
    box('counter', (.45, -1.5, .0), (1.05, 1.5, 1.075), mat('rv_counter', '2E8F7C', .45))
    box('sidewall', (-4, 2.2, 0), (4, 2.25, 3), mat('rv_wall2', 'C99A78', .9))
    light('ceil1', 'AREA', (.6, .2, 2.85), 260, (1, .80, .60), 1.2, (.6, .2, 0))
    light('ceil2', 'AREA', (-.6, -.6, 2.85), 120, (1, .80, .60), 1.0, (-.6, -.6, 0))
    light('fill', 'AREA', (2.6, .8, 1.9), 120, (1, .88, .74), 2.0, (0, 0, 1.5))
    world((1, .84, .70), .25)


def interior(wall_x=None, wall_y=None):
    box('floor', (-12, -12, -.05), (12, 12, 0), mat('rv_floor', '8A6A52', .75))
    if wall_x is not None: box('wallx', (wall_x - .05, -12, 0), (wall_x, 12, 4), mat('rv_wall', 'D9AE90', .9))
    if wall_y is not None: box('wally', (-12, wall_y, 0), (12, wall_y + .05, 4), mat('rv_wall', 'D9AE90', .9))
    world((1, .85, .72), .45)
