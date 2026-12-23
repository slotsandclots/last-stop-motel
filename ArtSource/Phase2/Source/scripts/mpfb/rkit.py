"""Render kit: lobby environment, lights and cameras matching phase1 counter/full framing (character at origin facing +X)."""
import bpy
from mathutils import Vector


def srgb(h):
    h = h.lstrip('#'); c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple((x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4) for x in c) + (1.0,)


def render_setup(res=(640, 800), samples=48, exposure=-0.35):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    try: sc.cycles.denoiser = 'OPENIMAGEDENOISE'
    except Exception: pass
    sc.cycles.max_bounces = 8; sc.cycles.diffuse_bounces = 3; sc.cycles.glossy_bounces = 2
    sc.cycles.transparent_max_bounces = 16
    sc.render.threads_mode = 'FIXED'; sc.render.threads = 4
    sc.render.resolution_x, sc.render.resolution_y = res; sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = 'AgX'
    for look in ('AgX - Medium High Contrast', 'AgX - Base Contrast', 'None'):
        try: sc.view_settings.look = look; break
        except Exception: pass
    sc.view_settings.exposure = exposure
    sc.render.film_transparent = False
    sc.render.image_settings.file_format = 'PNG'


def look_at(obj, target):
    d = Vector(target) - obj.location
    obj.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()


def camera(name, loc, target, lens=50):
    cd = bpy.data.cameras.new(name); cd.lens = lens; cd.sensor_width = 36
    o = bpy.data.objects.new(name, cd); bpy.context.scene.collection.objects.link(o)
    o.location = loc; look_at(o, target); bpy.context.scene.camera = o
    return o


def light(name, kind, loc, power, color=(1, .85, .7), size=.5, target=None):
    ld = bpy.data.lights.new(name, kind); ld.energy = power; ld.color = color
    if kind == 'AREA': ld.size = size; ld.shape = 'DISK'
    if kind in ('POINT', 'SPOT'): ld.shadow_soft_size = size
    o = bpy.data.objects.new(name, ld); bpy.context.scene.collection.objects.link(o)
    o.location = loc
    if target is not None: look_at(o, target)
    return o


def lk_mat(name, hexc, rough=.8):
    if name in bpy.data.materials: return bpy.data.materials[name]
    m = bpy.data.materials.new(name); m.use_nodes = True
    p = m.node_tree.nodes['Principled BSDF']; p.inputs['Base Color'].default_value = srgb(hexc)
    p.inputs['Roughness'].default_value = rough
    return m


def world(color=(1, .9, .8), strength=.3):
    w = bpy.data.worlds.get('W') or bpy.data.worlds.new('W'); bpy.context.scene.world = w
    w.use_nodes = True; bg = w.node_tree.nodes['Background']
    bg.inputs['Color'].default_value = (*color, 1); bg.inputs['Strength'].default_value = strength


def lobby_lights(center=(0, 0, 1.4), key_side=1):
    cx, cy, cz = center
    light('key', 'AREA', (cx + 1.8, cy + 1.2 * key_side, 3.1), 170, (1, .82, .64), 1.6, (cx, cy, cz))
    light('fill', 'AREA', (cx + 2.4, cy - 1.0 * key_side, 1.6), 150, (1, .88, .76), 2.0, (cx, cy, cz))
    light('rim', 'AREA', (cx - 1.4, cy - .9 * key_side, 2.3), 140, (1, .84, .66), 1.0, (cx, cy, cz + .2))
    light('ceil', 'AREA', (cx + .6, cy, 3.0), 60, (1, .82, .62), 2.5, (cx + .6, cy, 0))
    world((1, .84, .7), .35)


def box(nm, lo, hi, mat):
    me = bpy.data.meshes.new(nm)
    import bmesh
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(nm, me); bpy.context.scene.collection.objects.link(o)
    o.scale = [(h_ - l_) for l_, h_ in zip(lo, hi)]; o.location = [(h_ + l_) / 2 for l_, h_ in zip(lo, hi)]
    o.data.materials.append(mat); return o


def env_lobby(counter=True):
    box('floor', (-3, -3, -.02), (3, 3, 0), lk_mat('lk_floor', '7A5A44', .7))
    box('wall', (-1.6, -3, 0), (-1.55, 3, 3), lk_mat('lk_wall', 'D8A98A', .9))
    box('wall2', (-3, 2.2, 0), (3, 2.25, 3), lk_mat('lk_wall2', 'C99476', .9))
    wb = box('wall_back', (2.0, -3, 0), (2.05, 3, 3), lk_mat('lk_wall', 'D8A98A', .9)); wb.hide_render = True
    # counter: player stands at x=1.5; counter top between, top at 1.075 m
    box('counter', (.38, -1.4, 0), (.78, 1.4, 1.035), lk_mat('lk_counterbody', '2F7F86', .6))
    box('countertop', (.34, -1.45, 1.035), (.80, 1.45, 1.075), lk_mat('lk_countertop', '3FA08A', .35))
    for n in ('counter', 'countertop'): bpy.data.objects[n].hide_render = not counter
    lobby_lights((0, 0, 1.4))


def render(path):
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)


def counter_view(path, res=(640, 800), samples=48):
    """Phase-1 identical framing: eye height 1.65, 1.5-1.6 m in front, 48-50 mm."""
    for n in ('counter', 'countertop'): bpy.data.objects[n].hide_render = False
    bpy.data.objects['wall_back'].hide_render = True; bpy.data.objects['wall'].hide_render = False
    render_setup(res, samples)
    camera('cam_counter', (1.6, 0, 1.65), (0, 0, 1.42), 48)
    render(path)


def full_views(path_front, path_back, res=(480, 800), samples=40):
    for n in ('counter', 'countertop'): bpy.data.objects[n].hide_render = True
    if 'ceiling' not in bpy.data.objects:
        box('ceiling', (-3, -3, 3.25), (3, 3, 3.3), lk_mat('lk_ceil', 'E3C2A6', .9))
    render_setup(res, samples)
    bpy.data.objects['wall_back'].hide_render = True; bpy.data.objects['wall'].hide_render = False
    camera('cf_front', (3.0, 1.75, 1.05), (0, 0, .9), 45); render(path_front)
    bpy.data.objects['wall_back'].hide_render = False; bpy.data.objects['wall'].hide_render = True
    camera('cf_back', (-3.0, -1.75, 1.05), (0, 0, .9), 45); render(path_back)
    bpy.data.objects['wall'].hide_render = False
