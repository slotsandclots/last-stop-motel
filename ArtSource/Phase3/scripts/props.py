"""Props around the motel and in its lobby (Phase 3, second set). Same rules as models.py: Unreal centimetres around each
placeholder's pivot, slots named <surface>__<HEX>. Run it after models.py; it adds to models.json and props/."""
import bpy, bmesh, math, json, sys, numpy as np
sys.path.insert(0, '/home/claude/art/scripts/exterior')
from mathutils import Matrix, Vector as V
from models import M, export


def loft(m, rows, slot, cap=True):
    bm = bmesh.new(); R = [[bm.verts.new(p) for p in r] for r in rows]; n = len(rows[0])
    for a, b in zip(R, R[1:]):
        for k in range(n): bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]))
    if cap: bm.faces.new(R[0][::-1]); bm.faces.new(R[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); return m.add(bm, slot) if slot else bm


def cushion(m, c, d, slot, r=6, puff=1.5):
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); bm.transform(Matrix.Diagonal((*d, 1)))
    bmesh.ops.bevel(bm, geom=list(bm.edges), offset=min(r, min(d) * .48), segments=4, profile=.5, affect='EDGES'); bmesh.ops.subdivide_edges(bm, edges=[e for e in bm.edges if e.calc_length() > 14], cuts=4, use_grid_fill=True)
    for v in bm.verts:                                                               # a stuffed look: fuller in the middle of each side
        q = [v.co[i] / (d[i] / 2) for i in range(3)]; f = [max(0, 1 - x * x) for x in q]
        for i in range(3):
            j, k = [a for a in range(3) if a != i]; v.co[i] += math.copysign(puff * f[j] * f[k] * abs(q[i]) ** 4, v.co[i])
    bm.transform(Matrix.Translation(V(c))); return m.add(bm, slot)


def wagon():                                     # pivot (-570, 1491, 0): nose at +X; the placeholder is 474 x 190 x 162
    m = M(); P, W, D, C, G, K = 'paint__C9A44A', 'planks__7C4A33', 'paint__B9A47A', 'metal__C9D1CF', 'glass__2B3A44', 'paint__1E1F23'
    ST = [(-229, 82, 34, 78), (-224, 87, 28, 82), (-200, 90, 25, 84), (-110, 91.5, 24, 84), (0, 92, 24, 84), (95, 92, 24, 83), (150, 91.5, 24, 80), (205, 90, 26, 77), (224, 87, 29, 74), (229, 82, 36, 69)]
    def sec(x, w, b, t):                          # rounded shoulders, a crease along the middle
        h = [(w - 8, b), (w - 1.5, b + 6), (w, b + 24), (w - .6, b + 32), (w - 2.5, t - 9), (w - 7, t - 2.5), (w - 16, t)]
        return [(x, y, z) for y, z in h] + [(x, -y, z) for y, z in h[::-1]]
    from mathutils.geometry import interpolate_bezier
    body = loft(None, [sec(*s) for s in ST], None); me = bpy.data.meshes.new('b'); body.to_mesh(me); body.free(); o = bpy.data.objects.new('b', me); bpy.context.scene.collection.objects.link(o)
    AX = (150, -145); cut = bmesh.new()
    for wx in AX: bmesh.ops.create_cone(cut, cap_ends=True, segments=40, radius1=41, radius2=41, depth=260, matrix=Matrix.Translation((wx, 0, 33)) @ Matrix.Rotation(math.pi / 2, 4, 'X'))
    ce = bpy.data.meshes.new('c'); cut.to_mesh(ce); cut.free(); co = bpy.data.objects.new('c', ce); bpy.context.scene.collection.objects.link(co)
    md = o.modifiers.new('x', 'BOOLEAN'); md.object = co; md.operation = 'DIFFERENCE'; md.solver = 'EXACT'; dg = bpy.context.evaluated_depsgraph_get(); bm = bmesh.new(); bm.from_mesh(o.evaluated_get(dg).to_mesh()); m.add(bm, P)
    bpy.data.objects.remove(o); bpy.data.objects.remove(co)
    m.box((-2, 0, 40), (380, 150, 26), K, 2)                                          # underside, seen through the arches
    # greenhouse: dark glass with painted roof and pillars
    lo = lambda s: [(-222, s * 82, 82), (100, s * 80, 82)]; g = [(-222, 80, 81), (104, 78, 81), (104, -78, 81), (-222, -80, 81)]; t = [(-206, 70, 130), (44, 69, 130), (44, -69, 130), (-206, -70, 130)]
    loft(m, [g, t], G)
    roof = [(-212, 66), (-206, 72), (-100, 75), (0, 74), (40, 71), (50, 64)]
    loft(m, [[(x * .995 if z > 133 else x, y * f, z) for x, y in roof] + [(x * .995 if z > 133 else x, -y * f, z) for x, y in roof[::-1]] for z, f in ((128.5, .98), (131, 1), (133.5, .985), (135.5, .93))], P)
    for s in (-1, 1):
        for a, b, r in (((-224, 81, 80), (-207, 70, 131), 4.4), ((106, 79, 80), (46, 69.5, 131), 3.6), ((-122, 81.4, 80), (-118, 71.5, 131), 3.4), ((-22, 81, 80), (-22, 71.5, 131), 3.6)): m.tube([(a[0], s * a[1], a[2]), (b[0], s * b[1], b[2])], r, P, 10)
        m.box((-60, s * 82, 83.5), (326, 2.2, 2.4), C, .8)                               # window sill trim
        loft(m, [[(x, s * (y + e), z) for x, z in ((-222, 40), (-190, 40), (-190, 76), (-222, 76))] for y, e in ((86, 0), (90.6, 0))], W); m.box((2, s * 91.4, 62), (205, 1.6, 24), W, .5); m.box((-60, s * 0, 0), (.1, .1, .1), K, 0)
        for z in (49, 75): m.box((2, s * 91.9, z), (208, 1.8, 2.2), 'paint__D9C08A', .5)
        for x in (-20, 82): m.box((x, s * 91.9, 55), (1.2, 1.6, 54), 'paint__6E5A2C', .2)
        for x in (-34, 66): m.box((x, s * 93.6, 70), (14, 2.4, 2.6), C, .9)
        m.box((84, s * 97, 92), (9, 15, 10), C, 3); m.box((2, s * 91.8, 32), (212, 1.4, 8), D, .5)
        for wx in AX:
            y = s * 80; m.cyl((wx, y - 11, 32), (wx, y + 11, 32), 28, K, seg=36); m.tube([(wx + 26.5 * math.cos(a), y + s * 0, 32 + 26.5 * math.sin(a)) for a in np.linspace(0, 6.2832, 37)[:-1]], 5.6, K, 10, closed=True)
            m.tube([(wx + 26.5 * math.cos(a), y + s * 8, 32 + 26.5 * math.sin(a)) for a in np.linspace(0, 6.2832, 37)[:-1]], 5.4, K, 10, closed=True); m.tube([(wx + 21 * math.cos(a), y + s * 12.2, 32 + 21 * math.sin(a)) for a in np.linspace(0, 6.2832, 37)[:-1]], 1.7, 'paint__EDE6D2', 8, closed=True)
            m.cyl((wx, y + s * 10, 32), (wx, y + s * 13.4, 32), 17, C, 14, 28); m.cyl((wx, y + s * 13, 32), (wx, y + s * 15.4, 32), 6, C, 4.5, 20)
            m.tube([(wx + 41.5 * math.cos(a), s * 91.4, 33 + 41.5 * math.sin(a)) for a in np.linspace(-.12, math.pi + .12, 25)], 1.7, C, 8)
        m.cyl((226, s * 66, 57), (232.5, s * 66, 57), 11.5, C, seg=26); m.cyl((231, s * 66, 57), (234.6, s * 66, 57), 9.4, 'paint__FFF3C4', 8, 26); m.box((-230.5, s * 72, 62), (4, 16, 20), 'paint__B32A1E', 1.4); m.box((229.5, s * 85, 57), (4, 8, 8), 'paint__E08A2E', 1)
        for x in (-150, 20): m.cyl((x, s * 58, 134), (x, s * 58, 141), 1.8, C, seg=10)
        m.tube([(-196, s * 58, 141), (30, s * 58, 141)], 1.7, C, 8)
    for x in (-150, -90, -30, 20): m.tube([(x, -58, 141), (x, 58, 141)], 1.5, C, 8)
    m.box((231, 0, 57), (3, 108, 15), 'paint__33373A', .8); [m.box((233, 0, 51.5 + k * 3.7), (1.6, 106, 1.3), C, .4) for k in range(4)]
    for x, e in ((233.5, 1), (-233.5, -1)): m.box((x, 0, 38), (9, 184, 13), C, 3.4); m.box((x + e * 4.9, 0, 39), (1, 32, 9), 'paint__EDE6D2', .4); [m.box((x + e * 3, s * 44, 38), (7, 7, 17), C, 2) for s in (-1, 1)]
    m.box((165, 0, 80.2), (110, 5, 2), P, .9); m.tube([(88, 22, 84), (77, 8, 97)], .7, K, 6); m.tube([(88, -30, 84), (77, -44, 97)], .7, K, 6)
    cushion(m, (-52, -14, 152), (92, 62, 19), 'paint__7C4A33', 4, 1); [m.box((x, -14, 152), (4, 63, 20.6), 'paint__4E2D1F', 1) for x in (-78, -26)]; m.box((-52, 18.6, 153), (13, 3, 3), 'paint__4E2D1F', 1)
    cushion(m, (-118, 6, 151), (34, 84, 17), 'carpet__4B6B5A', 8, 1.5); [m.tube([(-118 + 17.8 * math.cos(a), y, 151 + 9.4 * math.sin(a)) for a in np.linspace(0, 6.2832, 21)[:-1]], 1, 'paint__D9C08A', 6, closed=True) for y in (-18, 28)]
    return m.build('Site_Wagon', 40)


def sofa():                                      # pivot (470, -660, 0): 70 deep, 236 wide, faces -X
    m = M(); f, d, w = 'carpet__2F6E73', 'carpet__3F8A8F', 'planks__5E3828'
    cushion(m, (3, 0, 24), (62, 226, 20), f, 4, .5); cushion(m, (26, 0, 59), (20, 206, 56), f, 8, 1.5)
    for y in (-46, 46): cushion(m, (-6, y, 41), (58, 91, 17), d, 6, 2.5); cushion(m, (15, y, 66), (17, 89, 40), d, 7, 3)
    for y in (-108, 108): cushion(m, (0, y, 42), (68, 19, 44), f, 8, 1.2); m.box((-33, y, 40), (2, 12, 30), w, .8)
    for x in (-26, 28):
        for y in (-104, 104): m.cyl((x, y, 0), (x, y, 15), 2.2, w, 3.4, 14)
    cushion(m, (0, -78, 59), (15, 40, 36), 'carpet__D9743D', 7, 3.5); return m.build('Site_Sofa', 60)


def coffeetable():                               # pivot (370, -660, 0): 56 x 90, top at 40
    m = M(); w, l = 'planks__8A5634', 'planks__5E3828'; pts = [(28 * math.copysign(abs(math.cos(a)) ** .6, math.cos(a)), 45 * math.copysign(abs(math.sin(a)) ** .6, math.sin(a))) for a in np.linspace(0, 6.2832, 49)[:-1]]
    loft(m, [[(x * f, y * f, z) for x, y in pts] for z, f in ((36, .97), (37, 1), (39.2, 1), (40, .985))], w); m.box((0, 0, 14), (40, 66, 2.4), w, .8)
    for x in (-1, 1):
        for y in (-1, 1): m.cyl((x * 23, y * 38, 0), (x * 18, y * 32, 37), 1.7, l, 2.8, 14); m.cyl((x * 23, y * 38, 0), (x * 22.6, y * 37.5, 4), 1.9, 'metal__F3B456', 2, 14)
    return m.build('Site_CoffeeTable')


def leaf(m, base, yaw, lean, L, w, slot, curl=1.0):
    bm = bmesh.new(); rows = []; p = V(base); a = lean; o = V((math.cos(yaw), math.sin(yaw), 0)); s = V((-math.sin(yaw), math.cos(yaw), 0)); n = 9
    for i in range(n + 1):
        t = i / n; r = w * math.sin(math.pi * min(1, t * .93 + .07)) ** .8 * (1 if t < .5 else (1.0 - (t - .5) * .5)); up = o * -math.sin(a) + V((0, 0, 1)) * math.cos(a) if False else V((0, 0, 1))
        rows.append([bm.verts.new(p + s * r + up * r * .3), bm.verts.new(p), bm.verts.new(p - s * r + up * r * .3)]); p = p + (o * math.sin(a) + V((0, 0, 1)) * math.cos(a)) * (L / n); a += curl * 1.5 / n
    for x, y in zip(rows, rows[1:]):
        for k in (0, 1): bm.faces.new((x[k], x[k + 1], y[k + 1], y[k]))
    bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=.5); m.add(bm, slot)


def plant():                                     # pivot (400, -790, 0): a floor plant, 144 tall
    m = M(); r = np.random.default_rng(8)
    m.cyl((0, 0, 0), (0, 0, 40), 14, 'paint__B5603C', 18, 32); m.cyl((0, 0, 40), (0, 0, 47), 19.5, 'paint__B5603C', 19.5, 32); m.cyl((0, 0, 44), (0, 0, 47.4), 17, 'sand__4A3426', 17, 28)
    for k in range(6): a = k * 1.05; m.tube([(0, 0, 44), (4 * math.cos(a), 4 * math.sin(a), 74), (8 * math.cos(a), 8 * math.sin(a), 92 + 5 * (k % 3))], 1.2, 'plant__6E7A46', 7)
    for k in range(38):
        a = k * 2.4 + r.normal(0, .2); t = (k / 38); leaf(m, (5 * math.cos(a), 5 * math.sin(a), 58 + 46 * t), a, .95 - .75 * t + r.normal(0, .08), 40 + 7 * r.random(), 6.4, 'plant__4F7A4C' if k % 3 else 'plant__6B9155', 1.0)
    return m.build('Site_LobbyPlant', 60)


def coffeebar():                                 # pivot (490, -495, 0): table 40 x 80, top at 77.5, machine, cups and tray
    m = M(); w, k, c = 'planks__5B3626', 'paint__2A2D31', 'metal__C9D1CF'
    m.box((0, 0, 75.8), (40, 80, 3.4), w, 1.2); m.box((0, 0, 68), (34, 72, 10), w, 1); m.box((0, 0, 20), (34, 72, 2.4), w, .8)
    for x in (-15.5, 15.5):
        for y in (-34, 34): m.box((x, y, 37), (4, 4, 74), w, 1)
    m.box((6, -20, 79.6), (24, 21, 4), k, 1.4); m.box((12, -20, 96), (11, 21, 32), k, 2.2); m.box((2, -20, 111), (25, 21, 8), k, 2.4); m.cyl((-1, -20, 81.7), (-1, -20, 82.6), 7.4, c, seg=24); m.box((-10.8, -20, 111), (.8, 12, 4), 'paint__B93F29', .3); m.cyl((-1, -20, 103), (-1, -20, 107.4), 5, k, 6.6, 20)
    loft(m, [[(-1 + q * math.cos(a), -20 + q * math.sin(a), z) for a in np.linspace(0, 6.2832, 25)[:-1]] for z, q in ((82.8, 5.6), (84, 6.6), (91, 6.6), (96, 4.8), (98, 5))], 'glass__3A2418'); m.tube([(-7, -20, 95), (-12, -20, 94), (-12, -20, 86), (-7.5, -20, 85)], 1, k, 8)
    for y, n in ((15, 5), (25, 3)):
        for i in range(n): m.cyl((-2, y, 77.6 + i * 2.2), (-2, y, 86 + i * 2.2), 2.9, 'paint__F7F3E8', 4, 20)
    m.box((-5, 40 - 3, 80), (12, 6, 5), 'paint__D9743D', .8); m.box((11, 30, 82), (9, 14, 9), 'paint__D9743D', 1); m.box((11, 30, 87), (7, 11, 2), 'paint__F7F3E8', .4)
    return m.build('Site_CoffeeBar')


def bench():                                     # pivot (-45, -125, 0): 40 x 90, faces -X
    m = M(); w, i = 'planks__C98954', 'metal__2A2D31'
    for k in range(4): m.box((-14.5 + k * 9, 0, 44 + (.6 if k in (0, 3) else 0)), (8, 96, 3), w, 1)
    for k in range(3): m.box((18.5 + k * 1.3, 0, 58 + k * 10), (2.6, 96, 8), w, 1, ('Y', 7))
    for y in (-37, 37):
        m.tube([(-17, y, 0), (-16, y, 20), (-17, y, 42), (0, y, 41), (16, y, 41), (18.5, y, 55), (22.5, y, 82)], 2, i, 8); m.tube([(17, y, 41), (15, y, 20), (19, y, 0)], 2, i, 8); m.tube([(-17, y, 42), (-18, y, 58), (-12, y, 62), (17, y, 60)], 1.8, i, 8); m.tube([(-16, y, 14), (0, y, 20), (16, y, 14)], 1.3, i, 8)
        for x in (-17, 19): m.cyl((x, y, 0), (x, y, 1.6), 4, i, seg=14)
    return m.build('Site_Bench')


def newsbox():                                   # pivot (-35, -205, 0): front at -X, face within 19 cm so the lettering stays in view
    m = M(); b, c = 'paint__2A5D8F', 'metal__C9D1CF'
    m.box((0, 0, 66), (35, 34, 64), b, 2.5); loft(m, [[(-18, y, 96), (18, y, 96), (18, y, 106), (-6, y, 106), (-18, y, 99)] for y in (-18, 18)], 'paint__21486F'); m.box((0, 0, 20), (22, 20, 30), b, 1.5); m.box((0, 0, 2.5), (34, 32, 5), 'paint__21486F', 1.4)
    m.box((-17.4, 0, 68), (2.4, 28, 28), c, .7); m.box((-18.3, 0, 68), (1.2, 23, 22), 'paint__E8E1CF', .2)
    for k, (h, l) in enumerate(((3.6, 19), (1, 19), (1, 19), (1, 12))): m.box((-19, (19 - l) / 2, 76 - k * 4), (.4, l, h), 'paint__3B3F44', .1)
    m.box((-19, 5, 60.5), (.4, 9, 8), 'paint__9A8A6A', .1); m.tube([(-18, -9, 50), (-21, -9, 50), (-21, 9, 50), (-18, 9, 50)], 1, c, 8); m.box((-17.6, 10, 42), (1.6, 6, 8), c, .5); m.box((-18.5, 10, 43), (.6, 3, .7), 'paint__2A2D31', .1)
    return m.build('Site_NewsBox')


def vending():                                   # pivot (95, 1885, 0): 86 x 74 x 180, front at +Y 37; stock stands in front of the back panel at Y 38-44
    m = M(); r, d, c, k = 'paint__B93F29', 'paint__8E2E1E', 'metal__C9D1CF', 'paint__2A2D31'
    m.box((0, 0, 92), (86, 72, 176), r, 4); m.box((0, 0, 3), (78, 64, 6), k, 1); m.box((-15, 36.4, 105), (56, 1.4, 112), 'paint__FFE3B8__glow', .3)
    for z in (68, 92, 116, 140): m.box((-15, 40.5, z + .6), (54, 8, 1.4), c, .3)
    for x in (-45, 14.4): m.box((x if x > 0 else -43.4, 41, 105), (4, 12, 116), c, 1.4)
    for z in (48.5, 161.6): m.box((-14.6, 41, z), (61, 12, 4), c, 1.4)
    m.box((0, 39, 171), (84, 5, 14), d, 1.6); m.box((29, 38, 108), (22, 4, 100), d, 1.4); m.box((27, 39.8, 128), (13, 1.4, 26), k, .5)
    for i in range(5):
        for x in (23.5, 30.5): m.box((x, 40.8, 137 - i * 4.4), (5, 1, 2.8), 'paint__F7B451', .3)
    m.box((27, 40, 106), (8, 1.6, 10), c, .5); m.box((27, 41, 107), (.8, .6, 5), k, .1); m.cyl((34, 40, 96), (34, 42, 96), 2.2, c, seg=14); m.box((-8, 38, 28), (62, 4, 20), k, 1.4); m.box((-8, 40.4, 30), (56, 1.4, 13), 'paint__4A4F55', .5)
    return m.build('Site_DrinksMachine')


def ice():                                       # pivot (205, 1883, 0): 84 x 70 x 150, front at +Y 35
    m = M(); w, c, k = 'metal__D9DEDB', 'metal__A6B7B8', 'paint__2A2D31'
    m.box((0, -1, 78), (84, 68, 144), w, 4); m.box((0, -1, 3.5), (76, 60, 7), k, 1); m.box((0, 34.4, 128), (76, 2.6, 32), 'paint__1D5557', 1); m.box((0, 34.6, 110), (78, 2, 1.8), 'paint__F7B451', .5)
    m.box((0, 34.2, 62), (68, 2, 70), c, 1.6); m.box((0, 34.6, 30), (60, 2.4, 10), k, .6); [m.box((0, 35.4, 26.4 + j * 2.4), (58, 1.4, 1), c, .2) for j in range(4)]
    m.tube([(-12, 35, 92), (-12, 39.5, 92), (12, 39.5, 92), (12, 35, 92)], 1.4, c, 8)
    for x in (-34, 34):
        for z in (36, 88): m.cyl((x, 34, z), (x, 36, z), 1.4, c, seg=10)
    m.box((0, -1, 151), (78, 62, 3), c, 1.2); return m.build('Site_IceMachine')


def chair():                                     # pivot (-42, room + 430, 0): moulded chair on metal legs, faces -X
    m = M(); s, l = 'paint__E8E1CF', 'metal__B8B4A6'
    rows = []
    for x, z in ((-21, 38.5), (-19, 41), (-8, 40), (6, 39.4), (14, 42), (18, 50), (20.5, 66), (23.5, 86), (23.8, 88)):
        w = 20 if z < 60 else 19 - (z - 60) * .1; rows.append([(x + (2.6 * (abs(t) ** 2) * -1 if z > 48 else 0), t * w, z + (2.6 * abs(t) ** 3 if z < 48 else 0)) for t in np.linspace(-1, 1, 13)])
    bm = bmesh.new(); R = [[bm.verts.new(p) for p in r] for r in rows]; [bm.faces.new((a[k], b[k], b[k + 1], a[k + 1])) for a, b in zip(R, R[1:]) for k in range(12)]; bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=1.5); m.add(bm, s)
    for y in (-17, 17): m.tube([(-20, y, 0), (-14, y, 37.6), (12, y, 37.6), (19, y, 0)], 1.2, l, 8)
    m.tube([(-14, -17, 37.4), (-14, 17, 37.4)], 1, l, 8); m.tube([(12, -17, 37.4), (12, 17, 37.4)], 1, l, 8); return m.build('Site_Chair', 50)


def ashcan():                                    # pivot at the foot of a 22 x 72 bin
    m = M(); s, c = 'metal__9AA7A6', 'metal__C9D1CF'
    m.cyl((0, 0, 2), (0, 0, 70), 10.6, s, 10.6, 32); m.cyl((0, 0, 0), (0, 0, 3), 11.4, 'paint__4A4F55', 11, 32)
    for z in (8, 38, 66): m.tube([(10.9 * math.cos(a), 10.9 * math.sin(a), z) for a in np.linspace(0, 6.2832, 33)[:-1]], .7, c, 6, closed=True)
    loft(m, [[(q * math.cos(a), q * math.sin(a), z) for a in np.linspace(0, 6.2832, 33)[:-1]] for z, q in ((69, 11.8), (72, 12.2), (74, 12), (74.4, 10.4), (72.6, 9.8))], c); m.cyl((0, 0, 71), (0, 0, 73), 9.8, 'sand__D9C7A0', 9.6, 28); m.box((3, 1, 74), (6, 1, 1), 'paint__F7F3E8', .3, ('Z', 35))
    return m.build('Site_AshCan')


def potcactus():                                 # pivot (-38, -250, 0)
    m = M(); g = 'plant__5E8C5A'
    m.cyl((0, 0, 0), (0, 0, 31), 12.5, 'paint__B5603C', 16.5, 32); m.cyl((0, 0, 30), (0, 0, 37), 18, 'paint__9B4E32', 18, 32); m.cyl((0, 0, 34), (0, 0, 37.4), 15.6, 'sand__C2A37E', 15.6, 28)
    def rib(P, R):
        P = [V(p) for p in P]; rows = []; prev = None
        for i, p in enumerate(P):
            t = (P[min(i + 1, len(P) - 1)] - P[max(i - 1, 0)]).normalized(); u = (prev - t * prev.dot(t)).normalized() if prev else t.orthogonal().normalized(); prev = u; w = t.cross(u); rows.append([p + (u * math.cos(a) + w * math.sin(a)) * R[i] * (1 + .09 * math.cos(a * 9)) for a in np.linspace(0, 6.28319, 55)[:-1]])
        loft(m, rows, g)
    rib([(0, 0, z) for z in (35, 60, 90, 102, 109, 112)], [7, 7.6, 7.6, 6.8, 4.4, .8])
    for s, z in ((-1, 68), (1, 78)): rib([(0, s * 5, z), (0, s * 13, z + 1), (0, s * 17.5, z + 6), (0, s * 18, z + 14), (0, s * 18, z + 24), (0, s * 18, z + 29), (0, s * 18, z + 31)], [3.8, 4.2, 4.6, 4.7, 4.5, 2.8, .5])
    for a in range(4): m.cyl((2 * math.cos(a * 1.6), 2 * math.sin(a * 1.6), 110), (3.4 * math.cos(a * 1.6), 3.4 * math.sin(a * 1.6), 114.5), .8, 'paint__E8739A', 1.7, 8)
    return m.build('Site_PotCactus', 60)


def phone():                                     # pivot (140, -840, 150): on the end wall, faces -Y
    m = M(); s, k, c, t = 'metal__9AA7A6', 'paint__2A2D31', 'metal__C9D1CF', 'paint__1D5557'
    m.box((0, 0, 0), (33, 11, 56), s, 2); m.box((0, -6, 8), (25, 1.6, 24), c, .8)
    for i in range(4):
        for j in range(3): m.box((-6 + j * 6, -7.2, 14 - i * 5), (4, 1.4, 3.6), k, .5)
    m.box((-6, -6.4, 23), (12, 1.4, 3), k, .3); m.box((-9, -6.4, -15), (9, 1.6, 9), c, .6); m.box((-9, -7, -16), (6, 1.4, 5), k, .4); m.box((16, -4, 2), (5, 6, 30), s, 1)
    m.tube([(16, -7, 14), (16, -8.5, 0), (16, -7, -14)], 1.9, k, 10); [m.cyl((16, -9.5, z), (16, -5.6, z), 3.4, k, 3.2, 16) for z in (13, -13)]; m.tube([(16, -7, -16), (15, -9, -26), (8, -10, -30), (2, -8, -26)], .7, c, 7)
    m.box((0, -8, 38), (47, 34, 7), t, 1.4); m.box((0, -8, 34.4), (46, 33, 1.4), 'paint__F7B451', .4); [m.box((x, -8, 0), (2, 24, 70), t, .8) for x in (-22, 22)]; m.box((0, -6, -33), (42, 24, 3), s, 1); m.box((-3, -9, -30.2), (24, 14, 2.6), 'paint__F7D46B', .6)
    return m.build('Site_PayPhone')


def planter():                                   # pivot (290, 1880, 0): the square bin past the machines
    m = M(); g = 'metal__4F7A4C'; m.box((0, 0, 33), (39, 39, 64), g, 2.5)
    for x in (-1, 1):
        for k in range(5): m.box((x * 19.6, -14 + k * 7, 34), (1.4, 3, 50), g, .5); m.box((-14 + k * 7, x * 19.6, 34), (3, 1.4, 50), g, .5)
    m.box((0, 0, 67), (44, 44, 4), 'metal__3B5F3A', 1.4); loft(m, [[(q * x, q * y, z) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for z, q in ((69, 20), (75, 13), (76, 12))], 'metal__3B5F3A'); m.box((0, 14.6, 71.6), (18, 6, 4), 'paint__1E1F23', .8)
    return m.build('Site_Bin')


def fan():                                       # pivot (300, -470, 265): blades 80 out, hub, rod to the ceiling
    m = M(); w, b = 'planks__8A5634', 'metal__C79A4A'
    m.cyl((0, 0, 4), (0, 0, 15), 1.5, b, seg=12); m.cyl((0, 0, 14), (0, 0, 17), 7, b, 6, 24); loft(m, [[(q * math.cos(a), q * math.sin(a), z) for a in np.linspace(0, 6.2832, 29)[:-1]] for z, q in ((-6, 3), (-4, 7), (0, 9), (4, 8), (6, 3))], b)
    for d in (20, 110, 200, 290):
        a = math.radians(d); q = Matrix.Rotation(a, 4, 'Z'); bm = bmesh.new(); o = [(22, -5), (66, -7.5), (70, -6.5), (72, 0), (70, 6.5), (66, 7.5), (22, 5)]; f = bm.faces.new([bm.verts.new((x, y, 0)) for x, y in o]); r = bmesh.ops.extrude_face_region(bm, geom=[f]); [setattr(v.co, 'z', 1.2) for v in r['geom'] if isinstance(v, bmesh.types.BMVert)]
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.transform(q @ Matrix.Translation((0, 0, -.6)) @ Matrix.Rotation(.16, 4, 'X')); m.add(bm, w); m.tube([q @ V((7, 0, 0)), q @ V((16, 0, 0)), q @ V((28, 0, 0))], 1.5, b, 8)
    return m.build('Site_CeilingFan')


ALL = dict(Site_Wagon=wagon, Site_Sofa=sofa, Site_CoffeeTable=coffeetable, Site_LobbyPlant=plant, Site_CoffeeBar=coffeebar, Site_Bench=bench, Site_NewsBox=newsbox, Site_DrinksMachine=vending, Site_IceMachine=ice,
           Site_Chair=chair, Site_AshCan=ashcan, Site_PotCactus=potcactus, Site_PayPhone=phone, Site_Bin=planter, Site_CeilingFan=fan)

if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); spec = json.load(open('/home/claude/art/phase3/models.json'))
    for n, f in ALL.items():
        o = f(); export(o); b = np.array([v.co[:] for v in o.data.vertices]) * (100, -100, 100); t = sum(len(p.vertices) - 2 for p in o.data.polygons)
        spec[n] = dict(min=b.min(0).round(1).tolist(), max=b.max(0).round(1).tolist(), tris=t, slots=[m.name for m in o.data.materials]); print('MODEL', n, t, spec[n]['min'], spec[n]['max'], len(spec[n]['slots']))
    json.dump(spec, open('/home/claude/art/phase3/models.json', 'w'), indent=1); bpy.ops.wm.save_as_mainfile(filepath='/home/claude/art/phase3/props.blend')
