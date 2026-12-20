"""Last Stop Motel - lighting look-dev scene (Phase 0).

Builds simple shells of Room 101 and the front desk / lobby in Blender, adds the lights from
phase0/lighting/lights.json (converted from Unreal), a golden-hour sun and named cameras, and
imports whatever props the other artists have exported.

Run headless:
    /home/claude/bvenv/bin/python -I /home/claude/art/scripts/lighting/lookdev.py [--cam cam_room_doorway]
        [--preset golden|night] [--out PATH] [--samples 40] [--res 960 540] [--save]

Unit mapping (checked against Cycles):
  * Unreal point/spot intensity in candela  -> Blender point power W = 4*pi*cd
  * Unreal directional intensity in lux     -> Blender sun strength (W/m^2) = lux
  * Unreal manual exposure EV100            -> Blender film exposure = -(EV100 + log2(1.2))
  * Unreal emissive (nits)                  -> Blender emission strength = nits
Axis map: Blender (x, y, z) = Unreal (X, -Y, Z) / 100.
"""
import bpy, bmesh, json, math, os, sys
from mathutils import Vector
sys.path.insert(0, '/home/claude/art/scripts')
import artkit as K

LIGHT_JSON = K.ROOT + '/lighting/lights.json'
PROPS = K.ROOT + '/props'

ROOM_SLOTS = [s for s in K.SPEC if s.startswith('Room_') and s != 'Room_Cloth']
DESK_SLOTS = [s for s in K.SPEC if s.startswith('Lobby_')]
# Variants that never show at the same time as their partner; skip the dirty one in look-dev.
SKIP_BY_DEFAULT = {'Room_Bed_Laundry', 'Room_Tray', 'Room_TrashLiner'}


# ---------------------------------------------------------------- helpers
def _lk_mat(name, hexc, rough=.8, emit=None, strength=0.0):
    """Look-dev-only stand-in material (wall paint etc.), prefixed lk_ so nobody ships it."""
    if name in bpy.data.materials: return bpy.data.materials[name]
    m = bpy.data.materials.new(name); m.use_nodes = True
    p = m.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = K.srgb(hexc); p.inputs['Roughness'].default_value = rough
    if emit:
        p.inputs['Emission Color'].default_value = K.srgb(emit); p.inputs['Emission Strength'].default_value = strength
    return m


def _mat(name):
    return K.mat(name) if name in K.MATERIALS else bpy.data.materials[name]


def box_ue(name, lo, hi, material, coll=None):
    """Axis-aligned box from Unreal-cm corners lo..hi, world-scale box UVs (1 UV = 1 m)."""
    a = Vector(K.ue_to_bl(lo)); b = Vector(K.ue_to_bl(hi))
    mn = Vector((min(a.x, b.x), min(a.y, b.y), min(a.z, b.z))); mx = Vector((max(a.x, b.x), max(a.y, b.y), max(a.z, b.z)))
    me = bpy.data.meshes.new(name); bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector(((mn.x + mx.x) / 2 + v.co.x * (mx.x - mn.x), (mn.y + mx.y) / 2 + v.co.y * (mx.y - mn.y),
                       (mn.z + mx.z) / 2 + v.co.z * (mx.z - mn.z)))
    uv = bm.loops.layers.uv.new('UVMap')
    for f in bm.faces:
        n = f.normal; ax = max(range(3), key=lambda i: abs(n[i]))
        for l in f.loops:
            c = l.vert.co
            l[uv].uv = (c.y, c.z) if ax == 0 else (c.x, c.z) if ax == 1 else (c.x, c.y)
    bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me); (coll or bpy.context.scene.collection).objects.link(o)
    o.data.materials.append(_mat(material))
    return o


def wall_with_holes(name, axis_x, t0, t1, span, holes, z0, z1, material, coll):
    """Wall in the plane X = const (Unreal) from X t0..t1, along Y span=(y0,y1), Z z0..z1, with rectangular
    holes [(y0, y1, zb, zt), ...]. Built from strips, so openings are real (light gets through)."""
    y0, y1 = span; cuts = sorted(holes)
    ys = sorted({y0, y1, *[h[0] for h in cuts], *[h[1] for h in cuts]})
    k = 0
    for a, b in zip(ys, ys[1:]):
        hs = [h for h in cuts if h[0] <= a and h[1] >= b]
        if not hs:
            box_ue(f'{name}_{k}', (t0, a, z0), (t1, b, z1), material, coll); k += 1; continue
        zb, zt = hs[0][2], hs[0][3]
        if zb > z0: box_ue(f'{name}_{k}', (t0, a, z0), (t1, b, zb), material, coll); k += 1
        if zt < z1: box_ue(f'{name}_{k}', (t0, a, zt), (t1, b, z1), material, coll); k += 1


def _coll(name):
    c = bpy.data.collections.get(name) or bpy.data.collections.new(name)
    if c.name not in bpy.context.scene.collection.children: bpy.context.scene.collection.children.link(c)
    return c


def kelvin_rgb(k):
    """Blackbody approximation (Tanner Helland), returns linear RGB normalised to max 1."""
    t = k / 100.0
    r = 255 if t <= 66 else 329.698727446 * ((t - 60) ** -0.1332047592)
    g = 99.4708025861 * math.log(t) - 161.1195681661 if t <= 66 else 288.1221695283 * ((t - 60) ** -0.0755148492)
    b = 255 if t >= 66 else (0 if t <= 19 else 138.5177312231 * math.log(t - 10) - 305.0447927307)
    c = [min(255, max(0, x)) / 255 for x in (r, g, b)]
    lin = [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c]
    m = max(lin); return [x / m for x in lin]


def light_rgb(L):
    if 'rgb' in L and L['rgb']:
        lin = K.srgb('%02X%02X%02X' % tuple(L['rgb']))[:3]; m = max(lin); return [x / m for x in lin]
    return kelvin_rgb(L['color_temp_k'])


def look_at(obj, target):
    d = Vector(target) - obj.location
    obj.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()


def ue_dir(pitch, yaw):
    """Unreal rotator (pitch, yaw) forward vector, in Blender axes."""
    p, y = math.radians(pitch), math.radians(yaw)
    return Vector((math.cos(p) * math.cos(y), -math.cos(p) * math.sin(y), math.sin(p)))


# ---------------------------------------------------------------- scene setup
def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.unit_settings.system = 'METRIC'
    return sc


def setup_render(sc, res=(960, 540), samples=40, ev100=4.0, threads=3, white_balance_k=6500):
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = samples
    sc.cycles.use_denoising = True; sc.cycles.use_adaptive_sampling = True
    sc.cycles.max_bounces = 6; sc.cycles.diffuse_bounces = 3; sc.cycles.glossy_bounces = 2
    sc.cycles.transparent_max_bounces = 4; sc.cycles.caustics_reflective = False; sc.cycles.caustics_refractive = False
    sc.cycles.sample_clamp_indirect = 6.0
    sc.render.threads_mode = 'FIXED'; sc.render.threads = threads
    sc.render.resolution_x, sc.render.resolution_y = res; sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = 'AgX'
    for look in ('AgX - Medium High Contrast', 'AgX - Base Contrast', 'None'):
        try: sc.view_settings.look = look; break
        except TypeError: pass
    sc.view_settings.exposure = -(ev100 + math.log2(1.2))
    # Same meaning as the UE post-process White Balance 'Temp': light of this temperature renders neutral.
    sc.view_settings.use_white_balance = white_balance_k != 6500
    sc.view_settings.white_balance_temperature = white_balance_k; sc.view_settings.white_balance_tint = 0.0
    sc.render.image_settings.file_format = 'PNG'


def setup_world(sc, preset='golden', sky_lux=None):
    """Simple gradient sky standing in for SkyAtmosphere + SkyLight. sky_lux = horizontal irradiance from the sky."""
    w = bpy.data.worlds.get('lk_world') or bpy.data.worlds.new('lk_world'); sc.world = w; w.use_nodes = True
    nt = w.node_tree; nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputWorld'); bg = nt.nodes.new('ShaderNodeBackground')
    geo = nt.nodes.new('ShaderNodeTexCoord'); sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    nt.links.new(geo.outputs['Generated'], sep.inputs[0]); nt.links.new(sep.outputs['Z'], ramp.inputs['Fac'])
    els = ramp.color_ramp.elements
    if preset == 'night':
        cols = [(0.0, '1A1712'), (0.5, '0E2A3A'), (0.6, '0B2236'), (1.0, '061420')]
        sky_lux = 0.6 if sky_lux is None else sky_lux
    else:
        cols = [(0.0, '6B5440'), (0.5, 'F2B27A'), (0.56, 'D9B7A0'), (1.0, '6F95B8')]
        sky_lux = 22.0 if sky_lux is None else sky_lux
    els[0].position, els[0].color = cols[0][0], K.srgb(cols[0][1]); els[1].position, els[1].color = cols[-1][0], K.srgb(cols[-1][1])
    for p, c in cols[1:-1]:
        e = els.new(p); e.color = K.srgb(c)
    nt.links.new(ramp.outputs['Color'], bg.inputs['Color'])
    # A uniform sky of radiance R gives horizontal irradiance pi*R; colours above average ~0.5 -> scale.
    bg.inputs['Strength'].default_value = sky_lux / math.pi / 0.45
    nt.links.new(bg.outputs[0], out.inputs[0])


def add_sun(sc, pitch, yaw, lux, rgb, angle_deg=1.0, name='LK_Sun'):
    o = bpy.data.objects.get(name)
    if not o:
        o = bpy.data.objects.new(name, bpy.data.lights.new(name, 'SUN')); _coll('Lights').objects.link(o)
    o.data.energy = lux; o.data.color = rgb[:3]; o.data.angle = math.radians(angle_deg)
    o.rotation_euler = ue_dir(pitch, yaw).to_track_quat('-Z', 'Y').to_euler()
    return o


def load_lights():
    return json.load(open(LIGHT_JSON))


def add_lights(group, preset='golden', quality='high'):
    """Create Blender lights for every entry of lights.json whose 'group' matches and that is on in this preset."""
    data = load_lights(); made = []
    for L in data['lights']:
        if L.get('group') != group or L['type'] == 'directional': continue
        on = L.get('on', {}).get(preset, True)
        if not on: continue
        cd = L.get('intensity_by_preset', {}).get(preset, L['intensity'])
        if quality == 'low': cd *= L.get('low_scale', 1.0)
        kind = {'spot': 'SPOT', 'rect': 'AREA'}.get(L['type'], 'POINT')
        o = bpy.data.objects.new(L['name'], bpy.data.lights.new(L['name'], kind)); _coll('Lights').objects.link(o)
        o.location = K.ue_to_bl(L['ue_location'])
        o.data.color = light_rgb(L)
        if kind == 'AREA':  # UE rect light, candela along its normal -> Blender area power W = pi*cd (Lambertian)
            o.data.shape = 'RECTANGLE'; o.data.size = L['source_width'] / 100; o.data.size_y = L['source_height'] / 100
            o.data.energy = math.pi * cd; look_at(o, K.ue_to_bl(L['aim']))
            # Blender's rectangle X axis follows the light's local X; align width with UE Y (the window run)
            o.rotation_mode = 'XYZ'
        else:
            o.data.energy = 4 * math.pi * cd
            o.data.shadow_soft_size = L['source_radius'] / 100
        o.data.use_shadow = bool(L['shadows'] != 'off') if quality == 'high' else (L['shadows'] == 'all')
        if L.get('specular', 1.0) == 0:
            o.data.specular_factor = 0.0
            o.visible_glossy = False  # Cycles ignores specular_factor; matches UE Specular Scale 0 (review P3-18)
        if kind == 'SPOT':
            o.data.spot_size = math.radians(L.get('outer_cone_deg', 45) * 2); o.data.spot_blend = .6
            look_at(o, K.ue_to_bl(L['aim']))
        made.append(o)
    return made


def add_emissive_card(name, lo, hi, hexc, nits, coll):
    m = _lk_mat('lk_emit_' + name, hexc, .5, emit=hexc, strength=nits)
    return box_ue(name, lo, hi, m.name, coll)


def add_camera(name, eye_ue, target_ue, hfov_deg=90.0):
    cam = bpy.data.objects.get(name)
    if not cam:
        cam = bpy.data.objects.new(name, bpy.data.cameras.new(name)); _coll('Cameras').objects.link(cam)
    cam.data.sensor_fit = 'HORIZONTAL'; cam.data.sensor_width = 36
    cam.data.lens = 18 / math.tan(math.radians(hfov_deg) / 2)
    cam.data.clip_start = .05; cam.data.clip_end = 200
    cam.location = K.ue_to_bl(eye_ue); look_at(cam, K.ue_to_bl(target_ue))
    return cam


# ---------------------------------------------------------------- Room 101
def build_room101(preset='golden', quality='high'):
    """Room 101 shell, matching MotelSite.cpp: front wall X -10..10 with the door (Y 39..161, Z 0..226) and a
    window opening behind the exterior frame (Y 215..405, Z 93..211); cross walls at Y 0 / 460 (14 cm);
    back wall X 496..512; ceiling at Z 285. Interior is roughly X 10..496, Y 7..453."""
    c = _coll('Room101')
    paint = _lk_mat('lk_wall_paint_cream', 'F3DDB6', .85).name
    paint_front = _lk_mat('lk_wall_paint_sand', 'EBC8A0', .85).name
    accent = _lk_mat('lk_wall_paint_teal', '2F5D6E', .8).name  # was 366466, read olive under 2850 K
    ceiling = _lk_mat('lk_ceiling_popcorn', 'F6EEDD', .95).name
    trim = _lk_mat('lk_trim_cream', 'FFEECE', .5).name
    box_ue('R101_Floor', (-10, -7, -10), (512, 467, 0), 'carpet_motel', c)
    box_ue('R101_Ceiling', (-10, -7, 285), (512, 467, 300), ceiling, c)
    # Review P1-1: the window stays CLOSED (no opening in the front wall; the TV and clipboard keep their layout
    # positions). Daylight comes from closed, softly glowing blinds + the L_R101_WindowBlinds rect light.
    wall_with_holes('R101_Front', 0, -10, 10, (7, 453), [(39, 161, 0, 226)], 0, 285, paint_front, c)
    box_ue('R101_Side0', (-10, -7, 0), (512, 7, 285), paint, c)
    box_ue('R101_Side1', (-10, 453, 0), (512, 467, 285), paint, c)
    box_ue('R101_Back', (496, 7, 0), (512, 453, 285), accent, c)
    # Baseboards and window/door trim (cream), plus the closed teal door.
    for y0, y1 in ((7, 453),):
        box_ue('R101_Base_Back', (493, y0, 0), (496, y1, 10), trim, c)
        box_ue('R101_Base_S0', (10, 7, 0), (496, 10, 10), trim, c)
        box_ue('R101_Base_S1', (10, 450, 0), (496, 453, 10), trim, c)
    box_ue('R101_WinSill', (10, 210, 88), (16, 410, 93), trim, c)
    box_ue('R101_WinHead', (10, 210, 211), (14, 410, 216), trim, c)
    for y in (210, 405):
        box_ue(f'R101_WinJamb{y}', (10, y, 93), (14, y + 5, 211), trim, c)
    box_ue('R101_Door', (-4, 39, 0), (4, 161, 220), 'paint_door_teal', c)
    box_ue('R101_DoorKnob', (4, 145, 100), (9, 151, 106), 'metal_brass', c)
    build_blinds(preset, c)
    # Exterior: walkway slab, canopy (casts the top-of-window shadow), parking lot ground.
    ext = _coll('Exterior')
    box_ue('EXT_Walkway', (-230, -900, -8), (0, 1400, 0), _lk_mat('lk_concrete', 'CAB9A5', .9).name, ext)
    box_ue('EXT_Lot', (-3000, -3000, -20), (-230, 3000, -12), _lk_mat('lk_asphalt', '525660', .9).name, ext)
    box_ue('EXT_Canopy', (-230, -900, 262), (-10, 1400, 276), _lk_mat('lk_canopy', 'FFF0D0', .7).name, ext)
    box_ue('EXT_Ground', (-9000, -9000, -60), (9000, 9000, -20), _lk_mat('lk_desert', 'C39869', .95).name, ext)
    for y in (0, 460):
        box_ue(f'EXT_Post{y}', (-197, y - 7, -8), (-183, y + 7, 262), _lk_mat('lk_post', '20565C', .5).name, ext)
    # Porch sconce body (emissive at night) where the game has it (X -18, Y 184, Z 178).
    nits = 30 if preset == 'night' else 2
    add_emissive_card('R101_SconceGlass', (-25, 177, 165), (-12, 191, 194), 'FFF0BB', nits, ext)
    add_lights('room101', preset, quality)
    add_camera('cam_room_doorway', (60, 100, 165), (480, 330, 100))
    add_camera('cam_bed', (175, 105, 150), (420, 317, 75))
    add_camera('cam_vanity', (330, 95, 165), (488, 68, 150))
    return c


def build_blinds(preset, coll):
    """Closed horizontal blinds inside the Room 101 window frame (Y 215..405, Z 93..211), lit from outside.
    Look-dev stand-in for the shipping blinds card: cream slats with an emissive glow (blinds_nits in lights.json),
    3 mm dark gaps between them, a head rail and a wand."""
    P = load_lights()['presets'][preset]; nits = P.get('blinds_nits', 0)
    glow = _lk_mat('lk_blinds_slat_' + preset, 'F4E7CF', .7, emit='FFF1DA' if preset != 'night' else 'FFC98A', strength=nits).name
    gap = _lk_mat('lk_blinds_gap_' + preset, '6B5A48', .8, emit='FFE2B8', strength=nits * .25).name
    box_ue('R101_BlindsBack', (10, 215, 93), (10.6, 405, 211), gap, coll)
    z = 94.0
    while z < 209:
        box_ue(f'R101_Slat{int(z)}', (10.6, 216, z), (12.2, 404, z + 2.2), glow, coll); z += 2.5
    box_ue('R101_BlindsRail', (10, 214, 207), (13.5, 406, 211), _lk_mat('lk_trim_cream', 'FFEECE', .5).name, coll)
    box_ue('R101_BlindsWand', (12.5, 398, 150), (13.5, 399, 207), _lk_mat('lk_trim_cream', 'FFEECE', .5).name, coll)


# ---------------------------------------------------------------- Front desk / lobby
def build_desk(preset='golden', quality='high'):
    """Lobby shell from Office(): Y -820..0, front wall X -8..8 with windows (Y -760..-540, -230..-50, Z 92..218)
    and the open entrance (Y -490..-270, Z 0..230); back wall X 513; ceiling Z 286. Desk counter proxy if missing."""
    c = _coll('Lobby')
    plaster_in = _lk_mat('lk_plaster_warm', 'EFD9BC', .9).name
    floor = _lk_mat('lk_floor_tile', '7A4A3A', .55).name
    ceiling = _lk_mat('lk_ceiling_popcorn', 'F6EEDD', .95).name
    box_ue('LB_Floor', (-10, -827, -10), (522, 0, 0), floor, c)
    box_ue('LB_Rug', (-89 / 2 + 0, -470, 0), (44, -290, 1), _lk_mat('lk_rug_teal', '266369', .95).name, c)
    box_ue('LB_Ceiling', (-10, -827, 286), (522, 0, 300), ceiling, c)
    # Exterior face in stucco, interior face in warm plaster (two thin skins).
    holes = [(-760, -540, 92, 218), (-490, -270, 0, 230), (-230, -50, 92, 218)]
    wall_with_holes('LB_FrontOut', 0, -8, -1, (-820, -6), holes, 0, 286, 'stucco_terracotta', c)
    wall_with_holes('LB_FrontIn', 0, -1, 8, (-820, -6), holes, 0, 286, plaster_in, c)
    box_ue('LB_End', (-10, -834, 0), (522, -820, 286), plaster_in, c)
    box_ue('LB_Back', (505, -820, 0), (522, -7, 286), plaster_in, c)
    box_ue('LB_RoomWall', (-10, -7, 0), (522, 7, 286), plaster_in, c)
    # Key board / sign on the back wall behind the desk (teal panel) for the staff-camera background.
    box_ue('LB_KeyBoardPanel', (497, -460, 93), (505, -230, 213), 'laminate_teal', c)
    # Reception sign over the entrance (outside), emissive at night.
    nits = 25 if preset == 'night' else 0.0
    add_emissive_card('LB_ReceptionSign', (-36, -553, 211), (-16, -207, 263), 'A83829', nits, _coll('Exterior'))
    # Waiting corner sofa proxy (teal) so the lobby fill has something to land on.
    box_ue('LB_Sofa', (435, -760, 0), (505, -560, 44), _lk_mat('lk_sofa', '2F6E73', .8).name, c)
    box_ue('LB_SofaBack', (488, -760, 37), (506, -560, 87), _lk_mat('lk_sofa', '2F6E73', .8).name, c)
    add_lights('lobby', preset, quality); add_lights('exterior', preset, quality)
    add_camera('cam_desk_guest', (120, -317, 165), (400, -317, 140))
    add_camera('cam_desk_staff', (330, -300, 165), (90, -317, 140))
    return c


# ---------------------------------------------------------------- props
def _remap_materials(objs):
    for o in objs:
        for s in getattr(o, 'material_slots', []):
            if not s.material: continue
            base = s.material.name.split('.')[0]
            if base in K.MATERIALS and s.material.name != base:
                s.material = K.mat(base)
            elif base in K.MATERIALS:
                s.material = K.mat(base)


def _proxy(slot, coll):
    """Fit-box stand-in (clay) for a slot with no exported prop yet."""
    m = _lk_mat('lk_proxy_clay', 'B8AE9C', .8).name
    for i, b in enumerate(K.SPEC[slot]['parts']):
        lo = [b['center'][k] - b['size'][k] / 2 for k in range(3)]; hi = [b['center'][k] + b['size'][k] / 2 for k in range(3)]
        box_ue(f'PROXY_{slot}_{i}', lo, hi, m, coll)


def place_props(slots, proxies=True):
    """Import props/<slot>/SM_<slot>.fbx (or append the objects of <slot>.blend) at the slot pivot.
    Missing slots get a clay fit-box proxy when proxies=True. Returns {slot: 'fbx'|'blend'|'proxy'|'missing'}."""
    coll = _coll('Props'); res = {}
    for n in K.MATERIALS: K.mat(n)  # create library materials first so imported copies get .001 and are remapped
    for slot in slots:
        d = f'{PROPS}/{slot}'; fbx = f'{d}/SM_{slot}.fbx'; blend = f'{d}/{slot}.blend'
        before = set(bpy.data.objects)
        try:
            if os.path.exists(fbx):
                bpy.ops.import_scene.fbx(filepath=fbx, use_custom_normals=True)
                res[slot] = 'fbx'
            elif os.path.exists(blend):
                with bpy.data.libraries.load(blend, link=False) as (src, dst):
                    dst.objects = [n for n in src.objects]
                for o in dst.objects:
                    if o and o.type == 'MESH': bpy.context.scene.collection.objects.link(o)
                res[slot] = 'blend'
        except Exception as e:  # a half-written file from a parallel artist must not stop look-dev
            print(f'[place_props] {slot}: import failed: {e}'); res[slot] = 'error'
        new = [o for o in set(bpy.data.objects) - before if o.type in ('MESH', 'EMPTY')]
        if not new:
            res[slot] = ('proxy' if proxies else 'missing') + ('' if slot not in res else f' ({res[slot]} empty/failed)')
            if proxies: _proxy(slot, coll)
            continue
        roots = [o for o in new if o.parent is None or o.parent not in new]
        for o in new:
            for c in list(o.users_collection): c.objects.unlink(o)
            coll.objects.link(o)
        piv = Vector(K.ue_to_bl(K.SPEC[slot]['pivot']))
        for o in roots: o.location = piv
        _remap_materials(new)
        if slot == 'Room_Lamp_Shade':  # the shade must not block its own bulb (UE: shade CastShadow=false)
            for o in new: o.visible_shadow = False
    print('[place_props]', res)
    return res


def lamp_glow(preset='golden', on=True):
    """Make the lamp shade material glow like the UE 'Glow' material parameter (nits)."""
    for o in bpy.data.collections['Props'].objects if 'Props' in bpy.data.collections else []:
        if o.name.startswith(('SM_Room_Lamp_Shade', 'Room_Lamp_Shade')) or 'Shade' in o.name:
            for s in o.material_slots:
                if s.material and s.material.use_nodes:
                    m = s.material.copy(); m.name = 'lk_shade_glow'; s.material = m
                    p = m.node_tree.nodes.get('Principled BSDF')
                    if p:
                        p.inputs['Emission Color'].default_value = K.srgb('FFD9A0')
                        p.inputs['Emission Strength'].default_value = 25.0 if on else 0.0
                        p.inputs['Transmission Weight'].default_value = 0.0
    # Vanity light-bar globes (review P2-9): own slot bulb_frosted, same Glow parameter, 60 nits when on.
    for o in bpy.data.collections['Props'].objects if 'Props' in bpy.data.collections else []:
        for s in getattr(o, 'material_slots', []):
            if s.material and s.material.name.split('.')[0] == 'bulb_frosted':
                m = s.material.copy(); m.name = 'lk_bulb_glow'; s.material = m
                p = m.node_tree.nodes.get('Principled BSDF')
                p.inputs['Emission Color'].default_value = K.srgb('FFE6BC')
                p.inputs['Emission Strength'].default_value = 60.0 if on else 0.0


# ---------------------------------------------------------------- entry
def build_all(preset='golden', quality='high', props=True):
    sc = reset_scene()
    data = load_lights(); P = data['presets'][preset]
    # All look-dev cameras are inside a room or the lobby, so they use the interior post-process volume values.
    setup_render(sc, ev100=P.get('interior_ev100', P['ev100']), white_balance_k=P.get('interior_white_balance_k', P.get('white_balance_k', 6500)))
    setup_world(sc, preset, sky_lux=P['sky_lux_blender'])
    sun = P['sun']
    if sun['lux'] > 0:
        add_sun(sc, sun['pitch'], sun['yaw'], sun['lux'], kelvin_rgb(sun['color_temp_k']), sun['source_angle_deg'])
    moon = P.get('moon')
    if moon:
        add_sun(sc, moon['pitch'], moon['yaw'], moon['lux'], kelvin_rgb(moon['color_temp_k']), 0.5, 'LK_Moon')
    build_room101(preset, quality); build_desk(preset, quality)
    if props:
        place_props([s for s in ROOM_SLOTS + DESK_SLOTS if s not in SKIP_BY_DEFAULT])
        lamp_glow(preset, on=True)
    return sc


def render(cam='cam_room_doorway', out=None, res=(960, 540), samples=40):
    sc = bpy.context.scene; sc.camera = bpy.data.objects[cam]
    sc.render.resolution_x, sc.render.resolution_y = res; sc.cycles.samples = samples
    sc.render.filepath = out or f'{K.ROOT}/renders/lookdev_{cam}.png'
    bpy.ops.render.render(write_still=True)
    return sc.render.filepath


if __name__ == '__main__':
    import argparse
    a = argparse.ArgumentParser()
    a.add_argument('--cam', default='cam_room_doorway'); a.add_argument('--preset', default='golden')
    a.add_argument('--quality', default='high'); a.add_argument('--out', default=None)
    a.add_argument('--samples', type=int, default=40); a.add_argument('--res', type=int, nargs=2, default=(960, 540))
    a.add_argument('--save', action='store_true'); a.add_argument('--no-props', action='store_true')
    args = a.parse_args([x for x in sys.argv[1:] if x != '--'] if '--' not in sys.argv else sys.argv[sys.argv.index('--') + 1:])
    build_all(args.preset, args.quality, not args.no_props)
    if args.save: bpy.ops.wm.save_as_mainfile(filepath=f'{K.ROOT}/lighting/lookdev_{args.preset}.blend')
    for c in args.cam.split(','):
        print('rendered', render(c, args.out if args.out and ',' not in args.cam else None, tuple(args.res), args.samples))
