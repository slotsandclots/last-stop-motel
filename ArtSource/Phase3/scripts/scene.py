"""Preview of the exterior, before and after, laid out with the same numbers (and random stream) as MotelSite.cpp."""
import bpy, math, sys, json, struct
sys.path.insert(0, '/home/claude/art/scripts/exterior')
from mathutils import Matrix, Vector as V
SURF = json.load(open('/home/claude/art/phase3/textures/surfaces.json')); T = '/home/claude/art/phase3/textures'
AFTER = sys.argv[1] == 'after'
bpy.ops.wm.open_mainfile(filepath='/home/claude/art/phase3/models.blend')
MODELS = {o.name[3:]: o for o in bpy.data.objects}; [bpy.context.scene.collection.objects.unlink(o) for o in MODELS.values()]
SKIN = {h: s for s, hs in dict(asphalt='525660 474852', sand='C39869', concrete='CAB9A5', stucco='CD7342 F0CF9C F6DBB3 EBBB8B E6B680', planks='91543F 925941 704335', gravel='E8C28F', siding='FFF0D0', metal='1D5557',
        paint='F1C989 E1B67E F7B451 224C50 794434 A83829 FFEECE FFD598 E9E0C8 ECE3CA F7C064', glass='254859', tile='7A4A3A', carpet='9B654A 358182 266369').items() for h in hs.split()}


class R:
    def __init__(s, seed): s.s = seed
    def r(s, a, b): s.s = (s.s * 196314165 + 907633515) & 0xffffffff; return a + (b - a) * (struct.unpack('f', struct.pack('I', 0x3F800000 | (s.s >> 9)))[0] - 1)


def lin(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]; return [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c]


MC = {}
def mat(surf, h, glow=False):
    k = (surf, h, glow)
    if k in MC: return MC[k]
    if h == 'Door': h = '1D8283'
    m = bpy.data.materials.new(f'{surf}_{h}'); m.use_nodes = True; n = m.node_tree; p = n.nodes['Principled BSDF']; L = n.links.new; c = lin(h); p.inputs['Roughness'].default_value = .7
    if not surf: p.inputs['Base Color'].default_value = (*c, 1); MC[k] = m; return m
    g = n.nodes.new('ShaderNodeNewGeometry'); mp = n.nodes.new('ShaderNodeMapping'); s = 100 / SURF[surf]['tile']; mp.inputs['Scale'].default_value = (s, s, s); L(g.outputs['Position'], mp.inputs['Vector'])
    def img(f, vec, cs):
        i = n.nodes.new('ShaderNodeTexImage'); i.image = bpy.data.images.load(f'{T}/{surf}_{f}.png', check_existing=True); i.image.colorspace_settings.name = cs; i.projection = 'BOX'; i.projection_blend = .25; L(vec, i.inputs['Vector']); return i
    d = img('D', mp.outputs['Vector'], 'sRGB'); q = n.nodes.new('ShaderNodeVectorMath'); q.operation = 'MULTIPLY'; q.inputs[1].default_value = [x / .4 for x in c]; L(d.outputs['Color'], q.inputs[0]); o = q.outputs[0]
    if SURF[surf]['macro']:
        m2 = n.nodes.new('ShaderNodeMapping'); m2.inputs['Scale'].default_value = (s / 7.3,) * 3; L(g.outputs['Position'], m2.inputs['Vector']); e = img('D', m2.outputs['Vector'], 'sRGB'); q2 = n.nodes.new('ShaderNodeVectorMath'); q2.operation = 'MULTIPLY'; q2.inputs[1].default_value = (2.5,) * 3; L(e.outputs['Color'], q2.inputs[0]); q3 = n.nodes.new('ShaderNodeVectorMath'); q3.operation = 'MULTIPLY'; L(o, q3.inputs[0]); L(q2.outputs[0], q3.inputs[1]); o = q3.outputs[0]
    L(o, p.inputs['Base Color']); r = img('NR', mp.outputs['Vector'], 'Non-Color'); sp = n.nodes.new('ShaderNodeSeparateColor'); L(r.outputs['Color'], sp.inputs[0]); L(sp.outputs[2], p.inputs['Roughness'])
    b = n.nodes.new('ShaderNodeBump'); b.inputs['Strength'].default_value = .35; b.inputs['Distance'].default_value = SURF[surf]['tile'] / 100 * .012; L(d.outputs['Color'], b.inputs['Height']); L(b.outputs['Normal'], p.inputs['Normal'])
    if glow: p.inputs['Emission Color'].default_value = (*c, 1); p.inputs['Emission Strength'].default_value = 3
    MC[k] = m; return m


SH = {}
def shape(k):
    if k not in SH:
        {'C': lambda: bpy.ops.mesh.primitive_cube_add(size=1), 'T': lambda: bpy.ops.mesh.primitive_cylinder_add(radius=.5, depth=1), 'B': lambda: bpy.ops.mesh.primitive_uv_sphere_add(radius=.5, segments=40, ring_count=24)}[k]()
        o = bpy.context.object; SH[k] = o.data; [setattr(p, 'use_smooth', True) for p in o.data.polygons] if k != 'C' else None; bpy.data.objects.remove(o)
    return SH[k]


def put(me, p, s, yaw=0): o = bpy.data.objects.new('x', me); bpy.context.scene.collection.objects.link(o); o.matrix_world = Matrix.Translation(V((p[0], -p[1], p[2])) / 100) @ Matrix.Rotation(-math.radians(yaw), 4, 'Z') @ Matrix.Diagonal((*s, 1)); return o
def tint(o, m):
    if not o.data.materials: o.data.materials.append(m)
    o.material_slots[0].link = 'OBJECT'; o.material_slots[0].material = m
def Box(p, d, h, sh='C', yaw=0, skin=True): o = put(shape(sh), p, [x / 100 for x in d], yaw); tint(o, mat(SKIN.get(h) if AFTER and skin else None, h)); return o
def Art(n, p, s=(1, 1, 1), yaw=0, h=None):
    o = put(MODELS[n].data, p, s, yaw)
    for i, sl in enumerate(o.material_slots):
        q = MODELS[n].data.materials[i].name.split('__'); sl.link = 'OBJECT'; sl.material = mat(q[0], h or q[1], 'glow' in q)
    return o
def Text(t, p, size, h, yaw=180):
    c = bpy.data.curves.new('t', 'FONT'); c.body = t; c.size = size / 100 * 1.25; c.align_x = 'CENTER'; c.align_y = 'CENTER'; c.materials.append(mat(None, h)); o = bpy.data.objects.new('t', c); bpy.context.scene.collection.objects.link(o)
    f = bpy.data.fonts.load('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', check_existing=True); c.font = f; o.location = V((p[0], -p[1], p[2])) / 100; o.rotation_euler = (math.pi / 2, 0, -math.pi / 2)


GAP, MAXR = 180, int(sys.argv[2]) if len(sys.argv) > 2 else 7
def RY(i): return i * 460 + (GAP if i >= 4 else 0)
NE = MAXR * 460 + GAP; North = NE - 4 * 460
Box((0, 0, -54), (90000, 90000, 80), 'C39869'); Box((-880, 472.5 + North / 2, -14), (2000, 3345 + North, 24), '525660'); Box((-2200, 0, -12), (630, 50000, 12), '474852')
for i in range(-20, 21): Box((-2200, i * 480, -5), (9, 225, 1), 'F7C064')
for i in range(12):
    y = -60 + i * 282; Box((-550, y, -1), (512, 8, 1), 'ECE3CA')
    if i < 11: Art('Site_WheelStop', (-331, y + 141, 6)) if AFTER else Box((-331, y + 141, 6), (23, 166, 16), 'ECA143')
for y in (-1130, 2090 + North):
    if AFTER: [Art('Site_FenceBay', (-1755 + i * 235, y, 0)) for i in range(10)]; Art('Site_FenceBay', (595, y, 0), yaw=180)
    else:
        Box((-583, y, 47), (2370, 18, 100), '91543F'); Box((-583, y, 104), (2370, 24, 14), 'F1C989'); [Box((-1755 + i * 235, y, 55), (27, 27, 120), '704335') for i in range(11)]
Box((-1755, 471 + North / 2, 40), (18, 3218 + North, 88), '925941'); Box((-1755, 471 + North / 2, 88), (25, 3218 + North, 10), 'E1B67E'); Box((590, 472.5 + North / 2, 49), (20, 3265 + North, 110), '925941')
r = R(1728)
for i in range(72):
    A = i * 2.39996; D = r.r(6800, 17400); H = r.r(1200, 2450); sx, sy = r.r(3800, 8400), r.r(3200, 5400); h = '967F81' if D > 10500 else ('BC7351' if i % 2 else 'B97254'); P = (D * math.cos(A), D * math.sin(A), -H * .19); S = (sx, sy, H * 1.95)
    Art('Site_Ridge_' + 'ABC'[i % 3], P, [x / 100 for x in S], A * 57, h) if AFTER else Box(P, S, h, 'B', A * 57)
for i in range(16):
    y = -17500 + i * 2400; x = r.r(9000, 15400); H = r.r(1200, 2150); W = r.r(900, 3900)
    if AFTER: Art('Site_Mesa_' + 'AB'[i % 2], (x, y, 0), (W * 1.45 / 100, W * 1.45 / 100, H * 1.1 / 100), i * 77, 'A65840')
    else:
        for j in range(4): d = W * (1 - .08 * j); Box((x, y, H * (.2 + j * .23)), (d, d, H * .42), 'B96849' if j == 3 else 'A65840', 'T')
for i in range(-4, 5):
    if AFTER: Art('Site_PowerPole', (-2870, i * 1500, 0))
    else: Box((-2870, i * 1500, 390), (27, 27, 815), '593D38'); Box((-2870, i * 1500, 712), (216, 19, 17), '593D38')
    for x in (-2950, -2790): Box((x, i * 1500 + 750, 727), (3, 1502, 3), '312D32')
for i in range(26):
    x = r.r(-1660, 500); y = -1071 if i % 2 else 2028 + North; H = r.r(54, 220)
    if AFTER: k = 'Barrel' if H < 95 else 'Arms' if i % 3 == 0 else 'Tall'; s = H * 1.02 / 100; w = .8 if k == 'Barrel' else max(s, 1.25) if k == 'Tall' else max(s, 1.2); Art('Site_Cactus_' + k, (x, y, 0), (w, w, s if k != 'Barrel' else s * 1.5), i * 47 if k != 'Arms' else (i * 11) % 30); continue
    if i % 3 == 0:
        for s in (-1, 1): Box((x + s * 21, y, H * .39), (55, 23, 23), '506E52'); Box((x + s * 43, y, H * .51), (23, 23, H * .31), '506E52', 'T'); Box((x + s * 43, y, H * .665), (23, 23, 23), '658455', 'B')
    Box((x, y, H * .38), (42, 48, H), '506E52', 'T'); Box((x, y, H * .88), (42, 48, 44), '658455', 'B')
if AFTER:
    q = R(66); n = 0
    for i in range(150):
        y = q.r(-5200, 6800 + North); b = i % 3; x = q.r(-3900, -2960) if b == 0 else q.r(-2560, -1840) if b == 1 else q.r(700, 2600); z = q.r(.7, 1.7); yaw = q.r(0, 360)
        if b == 1 and abs(y - 740) < 1100 : continue
        Art('Site_Stones' if i % 5 == 0 else 'Site_Scrub_' + 'ABC'[i % 7 % 3], (x, y, -14), (z, z, z), yaw)
    Art('Site_Pylon', (-264, -493, 202))
else:
    for y in (-572, -414): Box((-264, y, 202), (17, 17, 420), '235259')
    Box((-264, -493, 374), (38, 310, 208), 'FBE2B1'); Box((-264, -493, 374), (41, 298, 194), 'B93F29'); Box((-264, -493, 227), (33, 226, 56), '164850')
Text('LAST STOP', (-287, -493, 411), 47, 'FFF5C8'); Text('MOTEL', (-287, -493, 337), 72, 'FFEEB3'); Text('VACANCY', (-283, -493, 227), 33, 'FFDF84')
for y in (-627, -359):
    for i in range(7): Box((-288, y, 296 + i * 26), (10, 10, 10), 'FFDC82', 'B')
N2 = 500 + North / 2
for a in (((160, N2, -8), (774, 2700 + North, 16), 'CAB9A5'), ((522, N2, 146), (18, 2690 + North, 292), 'F0CF9C'), ((248, N2, 294), (572, 2730 + North, 24), 'E8C28F'), ((-124, N2, 269), (208, 2730 + North, 14), 'FFF0D0'), ((-222, N2, 280), (20, 2730 + North, 45), '1D5557'), ((-234, N2, 268), (6, 2730 + North, 8), 'F7B451')): Box(*a)
for y in [-827, 0, 460, 920, 1380, 1840] + [RY(i) for i in range(4, MAXR)] + [NE]:
    if AFTER: Art('Site_CanopyPost', (-190, y, 130))
    else: Box((-190, y, 130), (14, 14, 265), '20565C'); Box((-190, y, 26), (31, 31, 52), 'DD9B63')
    Box((257, y, 145), (531, 14, 290), 'F6DBB3')
for i in range(-1, 15): Box((-114, -440 + i * 238, .3), (220, 1.4, .5), '847D76')
def wall(a, b, lo=0, hi=286): Box((0, (a + b) / 2, (lo + hi) / 2), (16, b - a, hi - lo), 'CD7342')
def win(a, b):
    m, w = (a + b) / 2, b - a; wall(a, b, 0, 92); wall(a, b, 218, 286); Box((0, m, 155), (6, w, 126), '254859')
    for s in (-10, 10):
        Box((s, m, 92), (4, w, 6), 'FFEECE'); Box((s, m, 218), (4, w, 6), 'FFEECE'); [Box((s, e, 155), (4, 6, 126), 'FFEECE') for e in (a + 3, m, b - 3)]
wall(-820, -760); win(-760, -540); wall(-540, -490); wall(-490, -270, 230, 286); wall(-270, -230); win(-230, -50); wall(-50, -6)
Box((-26, -380, 237), (20, 346, 52), 'A83829'); Text('RECEPTION', (-38, -380, 236), 36, 'FFF0C5'); [Box((-38, -380, z), (4, 346, 4), 'FFD598') for z in (212, 262)]; Box((-45, -380, 1), (89, 181, 2), '266369'); Box((250, -470, 1), (480, 560, 1), '7A4A3A')
for i in range(MAXR):
    Y = RY(i); Box((0, Y + 20, 143), (20, 38, 286), 'EBBB8B'); Box((0, Y + 308, 143), (20, 294, 286), 'EBBB8B'); Box((0, Y + 100, 256), (20, 124, 60), 'E6B680'); Box((-13, Y + 100, 237), (6, 130, 34), '224C50'); Text(str(101 + i), (-18, Y + 100, 237), 28, 'FFF3DE')
    for e in (35, 165): Box((-9, Y + e, 110), (11, 11, 220), '794434')
    Box((-56, Y + 100, 1.4), (76, 117, 2), '8B5B41')
    if AFTER: Art('Site_RoomDoor', (-2, Y + 100, 110)); Art('Site_RoomWindow', (-13, Y + 310, 152)); Art('Site_AirCon', (-19, Y + 310, 47)); Art('Site_Lantern', (-18, Y + 184, 178))
    else:
        Box((-2, Y + 100, 110), (8, 122, 220), '1D8283'); Box((-7, Y + 100, 143), (3, 86, 103), '236668'); Box((-7, Y + 100, 48), (3, 86, 57), '236668'); Box((-13, Y + 310, 152), (9, 208, 134), 'FFEECE'); Box((-19, Y + 310, 152), (5, 190, 118), '254859'); [Box((-23, Y + 310, 99 + j * 9.6), (5, 190, 4), '79A3A8') for j in range(12)]
        Box((-26, Y + 310, 152), (5, 7, 122), 'FFEECE'); Box((-19, Y + 310, 47), (26, 113, 58), 'D3D1BE'); [Box((-33, Y + 310, 31 + j * 5), (2, 93, 3), '38484A') for j in range(7)]; Box((-18, Y + 184, 178), (13, 15, 33), 'FFF0BB'); Box((-18, Y + 184, 196), (18, 19, 7), '583D36')
    Text(str(101 + i), (-9, Y + 100, 151), 27, 'FFE8BA')
sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.samples = 24; sc.cycles.use_denoising = True; sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Medium High Contrast'; sc.view_settings.exposure = -.4
s = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN')); s.data.energy = 5; s.data.angle = .009; s.data.color = (1, .87, .69); sc.collection.objects.link(s); pit, yw = math.radians(-29), math.radians(37); d = V((math.cos(pit) * math.cos(yw), -math.cos(pit) * math.sin(yw), math.sin(pit))); s.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.42, .60, .78, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .75
cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.clip_end = 1000; sc.render.resolution_x, sc.render.resolution_y = 960, 540; sc.render.image_settings.file_format = 'PNG'
VIEWS = dict(hero=((-1150, -1000, 190), (100, 250, 190), 28), walk=((-150, -250, 165), (-60, 900, 140), 24), sign=((-760, -560, 170), (-264, -480, 300), 30), road=((-2650, -900, 200), (200, 700, 250), 24), desert=((-300, 1900, 170), (4000, -3000, 700), 22), door=((-330, 560, 160), (0, 620, 135), 28))
for k in (sys.argv[3].split(',') if len(sys.argv) > 3 else VIEWS):
    a, b, f = VIEWS[k]; a, b = (V((q[0], -q[1], q[2])) / 100 for q in (a, b)); cam.location = a; cam.rotation_euler = (b - a).to_track_quat('-Z', 'Y').to_euler(); cam.data.lens = f; sc.render.filepath = f'/tmp/ig/x_{sys.argv[1]}_{k}.png'; bpy.ops.render.render(write_still=True)
