"""Models for the motel's exterior (Phase 3). Built in Unreal space (cm, X towards the back of the motel, Y north, Z up) around
each placeholder's pivot, exported in the Phase 0 FBX convention. No UVs are needed: every slot is a world-aligned
surface, named <surface>__<HEX>, or <surface>__<HEX>__glow for lit parts."""
import bpy, bmesh, math, os, sys, json, numpy as np
from mathutils import Matrix, Vector as V, noise
OUT = '/home/claude/art/phase3/props'
rng = np.random.default_rng(3)


class M:
    """collects bmesh pieces per slot"""
    def __init__(s): s.p = []
    def add(s, bm, slot, smooth=None): s.p.append((bm, slot, smooth)); return bm
    def box(s, c, d, slot, bev=1.0, rot=None, seg=2):
        bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); bm.transform(Matrix.Diagonal((*d, 1)))
        bev = min(bev, min(d) * .45)
        if bev > .05: bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bev, segments=seg, profile=.5, affect='EDGES')
        if rot: bm.transform(Matrix.Rotation(math.radians(rot[1]), 4, rot[0]))
        bm.transform(Matrix.Translation(V(c))); return s.add(bm, slot)
    def cyl(s, a, b, r, slot, r2=None, seg=16):
        a, b = V(a), V(b); d = b - a; bm = bmesh.new(); bmesh.ops.create_cone(bm, cap_ends=True, segments=seg, radius1=r, radius2=r if r2 is None else r2, depth=d.length)
        bm.transform(Matrix.Translation((a + b) / 2) @ V((0, 0, 1)).rotation_difference(d).to_matrix().to_4x4()); return s.add(bm, slot)
    def tube(s, pts, r, slot, seg=8, closed=False):
        P = [V(p) for p in pts]; n = len(P); bm = bmesh.new(); rows = []; prev = None
        for i, p in enumerate(P):
            t = ((P[(i + 1) % n] if closed or i < n - 1 else P[i]) - (P[i - 1] if closed or i else P[i])).normalized()
            u = t.orthogonal() if prev is None else prev - t * prev.dot(t); u.normalize(); prev = u; w = t.cross(u); ri = r[i] if isinstance(r, (list, tuple)) else r
            rows.append([bm.verts.new(p + (u * math.cos(2 * math.pi * k / seg) + w * math.sin(2 * math.pi * k / seg)) * ri) for k in range(seg)])
        for i in range(n if closed else n - 1):
            for k in range(seg): bm.faces.new((rows[i][k], rows[i][(k + 1) % seg], rows[(i + 1) % n][(k + 1) % seg], rows[(i + 1) % n][k]))
        if not closed: bm.faces.new(rows[0][::-1]); bm.faces.new(rows[-1])
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces); return s.add(bm, slot)
    def poly(s, pts, x0, x1, slot, bev=1.0):
        """an outline in (y, z) extruded from x0 to x1"""
        bm = bmesh.new(); f = bm.faces.new([bm.verts.new((x0, y, z)) for y, z in pts]); r = bmesh.ops.extrude_face_region(bm, geom=[f])
        for v in r['geom']:
            if isinstance(v, bmesh.types.BMVert): v.co.x = x1
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        if bev: bmesh.ops.bevel(bm, geom=[e for e in bm.edges if abs(e.verts[0].co.x - e.verts[1].co.x) < 1e-4], offset=bev, segments=2, profile=.5, affect='EDGES')
        return s.add(bm, slot)
    def build(s, name, smooth=35):
        me = bpy.data.meshes.new('SM_' + name); o = bpy.data.objects.new('SM_' + name, me); bpy.context.scene.collection.objects.link(o); slots = []; out = bmesh.new()
        for bm, slot, sm in s.p:
            if slot not in slots: slots.append(slot)
            for f in bm.faces: f.material_index = slots.index(slot); f.smooth = True
            t = bpy.data.meshes.new('t'); bm.to_mesh(t); out.from_mesh(t); bpy.data.meshes.remove(t); bm.free()
        out.transform(Matrix.Diagonal((.01, -.01, .01, 1))); bmesh.ops.reverse_faces(out, faces=out.faces[:])
        out.to_mesh(me); out.free(); me.uv_layers.new(name='UVMap')
        for x in slots: me.materials.append(bpy.data.materials.get(x) or bpy.data.materials.new(x))
        me.set_sharp_from_angle(angle=math.radians(smooth)); return o


def pylon():                                     # pivot (-264, -493, 202); faces look along -X and +X
    m = M(); teal, cream, red, gold = 'metal__235259', 'paint__FBE2B1', 'paint__B93F29', 'paint__F7B451'
    for y in (-79, 79):
        m.cyl((0, y, -206), (0, y, 74), 8.2, teal, seg=20); m.cyl((0, y, -206), (0, y, -198), 17, teal, 15, 20); m.cyl((0, y, -198), (0, y, -190), 11, teal, 9, 20)
        for a in range(4): m.cyl((12.5 * math.cos(a * 1.571 + .78), y + 12.5 * math.sin(a * 1.571 + .78), -199), (12.5 * math.cos(a * 1.571 + .78), y + 12.5 * math.sin(a * 1.571 + .78), -195), 1.8, 'metal__8C8F8E', seg=6)
    m.box((0, 0, 172), (30, 300, 198), teal, 3)                                        # cabinet
    for s in (-1, 1):
        m.box((s * 16, 0, 172), (9, 288, 184), red, 1.5)                                # lit face, flush with the old one
        fx = s * 18                                                                    # raised cream frame round the edge
        for z in (76, 268): m.box((fx, 0, z), (13, 312, 11), cream, 2)
        for y in (-150.5, 150.5): m.box((fx, y, 172), (12.4, 10.6, 181.4), cream, 1.6)
        for z in (86.5, 257.5): m.box((s * 20.3, 0, z), (2, 254, 2.4), gold, .6)           # pinstripe inside the bulbs
        for y in (-117, 117): m.box((s * 20.3, y, 172), (2, 2.4, 173), gold, .6)
        m.box((s * 20.6, 0, 172), (2, 214, 2), gold, .6)                                # rule between the two lines of the name
        for q in (-1, 1): m.poly([(q * 107 + (0 if a % 2 else 0) + (6.5 if a % 2 == 0 else 2.6) * math.cos(a * math.pi / 4), 172 + (6.5 if a % 2 == 0 else 2.6) * math.sin(a * math.pi / 4)) for a in range(8)], s * 19.5, s * 22, gold, 0)
        for q in (-1, 1): 
            for i in range(7): m.cyl((s * 19, q * 134, 94 + i * 26), (s * 21.5, q * 134, 94 + i * 26), 7.2, cream, 6.4, 14)   # sockets behind the bulbs
        m.box((s * 14, 0, 25), (5, 212, 44), 'paint__164850', 1.2)                         # VACANCY face
        for z in (0.5, 49.5): m.box((s * 15, 0, z), (7, 226, 5), cream, 1.2)
        for y in (-110.5, 110.5): m.box((s * 15, y, 25), (6.6, 4.8, 44.2), cream, 1)
    m.box((0, 0, 25), (26, 222, 52), teal, 2); m.box((0, 0, 280), (24, 270, 10), teal, 3)
    for y in (-79, 79): m.box((0, y, 62), (24, 24, 10), teal, 2)
    m.tube([(0, 88, -198), (0, 92, -160), (0, 92, -20), (0, 88, 0)], 2, 'metal__5B6168')      # conduit
    return m.build('Site_Pylon')


def post():                                      # pivot (-190, Y, 130)
    m = M(); t = 'paint__20565C'; st = 'stucco__DD9B63'
    m.box((0, 0, 14), (11.5, 11.5, 236), t, 1.6)
    for a in (-1, 1): m.box((0, a * 5.2, 14), (13.5, 2, 232), t, .5)
    m.box((0, 0, -106), (31, 31, 46), st, 2.2); m.box((0, 0, -129), (34, 34, 7), 'concrete__CAB9A5', 1.2); m.box((0, 0, -81), (34, 34, 5.5), 'concrete__E6D8C0', 1.6); m.box((0, 0, -76), (18, 18, 5), t, 1)
    m.box((0, 0, 126), (18, 18, 7), t, 1.2)
    for a in (-1, 1):                                # curved brackets under the canopy
        m.tube([(0, a * 6, 78), (0, a * 12, 92), (0, a * 23, 108), (0, a * 40, 119), (0, a * 52, 122)], 2.6, t, 8); m.box((0, a * 30, 124.5), (7, 52, 3), t, .6)
    return m.build('Site_CanopyPost')


def wheelstop():                                 # pivot centre, 23 x 166 x 16
    m = M(); bm = bmesh.new(); prof = [(-11.5, -8), (11.5, -8), (11, -1), (6.5, 7.2), (-6.5, 7.2), (-11, -1)]; ys = [-83, -78, -28, -26, 26, 28, 78, 83]; rows = []
    for j, y in enumerate(ys): k = .86 if j in (0, 7) else 1; rows.append([bm.verts.new((x * k, y, -8 + (z + 8) * k)) for x, z in prof])
    for a, b in zip(rows, rows[1:]):
        for i in range(6): bm.faces.new((a[i], a[(i + 1) % 6], b[(i + 1) % 6], b[i]))
    bm.faces.new(rows[0]); bm.faces.new(rows[-1][::-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bmesh.ops.bevel(bm, geom=[e for e in bm.edges if e.calc_face_angle(0) > .4], offset=.9, segments=2, profile=.5, affect='EDGES')
    m.add(bm, 'concrete__ECA143')
    for y in (-55, 55): m.cyl((0, y, 6), (0, y, 8.6), 2.6, 'metal__7B7F80', seg=10)
    return m.build('Site_WheelStop')


def fence():                                     # one 235 cm bay running +X from its post; pivot at the post's foot (z 0)
    m = M(); w = 'planks__91543F'; d = 'planks__704335'; r = np.random.default_rng(2)
    m.box((0, 0, 55), (24, 24, 122), d, 1.6); m.box((0, 0, 118), (30, 30, 5), 'paint__F1C989', 1.6); m.cyl((0, 0, 120), (0, 0, 126), 10, 'paint__F1C989', 3, 4)
    n = 11; pit = 211 / n
    for i in range(n):
        x = 12 + pit * (i + .5); h = 92 + r.uniform(-1.5, 1.5); m.box((x, r.uniform(-.8, .8), h / 2 + 1), (pit - 1.6, 4.4, h), w, .9, ('Y', r.uniform(-.5, .5)))
    for z in (24, 74):
        for s in (-1, 1): m.box((117.5, s * 4.6, z), (212, 4.4, 9), d, .9)
    m.box((117.5, 0, 103), (213, 22, 6), 'paint__F1C989', 1.4); m.box((117.5, 0, 97), (212, 13, 6), 'paint__E1B67E', 1)
    return m.build('Site_FenceBay')


def pole():                                      # pivot at the ground on the pole's axis; wires hang from (+-80, 727)
    m = M(); w = 'planks__593D38'; g = 'paint__C9D6CF'
    m.cyl((0, 0, -20), (0, 0, 800), 15, w, 10.5, 14); m.cyl((0, 0, 800), (0, 0, 804), 10.5, w, 8, 14); m.box((9, 0, 712), (11, 13, 15), w, 1.2) if False else None
    m.box((0, 11, 712), (226, 11, 14), w, 1.2)
    for s in (-1, 1): m.box((s * 30, 5.5, 688), (70, 3, 4), 'metal__7B7F80', .5, ('Y', s * -38))
    for x in (-80, 80, -100, 100):
        m.cyl((x, 11, 719), (x, 11, 724), 1.6, 'metal__7B7F80', seg=8); [m.cyl((x, 11, 721 + k * 3.4), (x, 11, 724 + k * 3.4), 4.6 - k * .7, g, 3.6 - k * .7, 12) for k in range(3)]
    m.cyl((-24, 0, 590), (-24, 0, 655), 17, 'metal__8C9797', seg=18); m.cyl((-24, 0, 655), (-24, 0, 661), 18, 'metal__8C9797', 12, 18); m.box((-10, 0, 640), (12, 8, 5), 'metal__7B7F80', .6); m.box((-10, 0, 604), (12, 8, 5), 'metal__7B7F80', .6)
    for y in (-6, 6): m.cyl((-24, y, 661), (-24, y, 672), 2.4, g, 1.6, 10)
    m.tube([(-24, 6, 672), (-40, 9, 700), (-78, 11, 722)], .9, 'metal__312D32', 6); m.box((12.8, 0, 160), (1.2, 12, 16), 'paint__F7D46B', .3)
    return m.build('Site_PowerPole')


def cactus(kind):                                # pivot at the ground, 100 cm tall (barrel: 60 tall), scaled in the game
    m = M(); g = 'plant__506E52'; tip = 'plant__658455'
    def col(P, R, ribs=11, seg=44, slot=g, cap=True):
        P = [V(p) for p in P]; bm = bmesh.new(); rows = []; prev = V((1, 0, 0)); n = len(P)
        for i, p in enumerate(P):
            t = ((P[min(i + 1, n - 1)]) - P[max(i - 1, 0)]).normalized(); u = prev - t * prev.dot(t); u.normalize(); prev = u; w = t.cross(u); row = []
            for k in range(seg):
                a = 2 * math.pi * k / seg; r = R[i] * (1 - .13 * (1 - abs(math.cos(a * ribs / 2))) * 1.4); row.append(bm.verts.new(p + (u * math.cos(a) + w * math.sin(a)) * r))
            rows.append(row)
        for a, b in zip(rows, rows[1:]):
            for k in range(seg): bm.faces.new((a[k], a[(k + 1) % seg], b[(k + 1) % seg], b[k]))
        bm.faces.new(rows[-1]); bm.faces.new(rows[0][::-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); m.add(bm, slot)
    def dome(z0, z1, r, bot=.86):                    # straight trunk with a rounded top
        zs = list(np.linspace(z0, z1 - r, 7)) + [z1 - r + r * math.sin(a) for a in np.linspace(.25, 1.5, 6)]; rs = list(np.linspace(r * bot, r, 7)) + [r * math.cos(a) for a in np.linspace(.25, 1.5, 6)]; return zs, rs
    if kind == 'barrel':
        a = np.linspace(-1.2, 1.5, 14); col([(0, 0, 27 + 33 * math.sin(x)) for x in a], [30 * math.cos(x) ** .8 for x in a], 17, 68)
        for k in range(7): b = k * .9; m.cyl((9 * math.cos(b), 9 * math.sin(b), 57), (12 * math.cos(b), 12 * math.sin(b), 64), 3.2, 'plant__E8703A', 5.2, 7)
        return m.build('Site_Cactus_Barrel', 60)
    zs, rs = dome(-4, 100, 10.5); col([(0, 0, z) for z in zs], rs)
    if kind == 'arms':
        for s, z, up, out in ((1, 40, 82, 25), (-1, 52, 90, 23)):
            P = [(s * 7, 0, z)] + [(s * (7 + (out - 7) * math.sin(a)), 0, z + 9 * (1 - math.cos(a))) for a in np.linspace(.35, 1.57, 5)]; zz = np.linspace(z + 13, up - 6, 5); P += [(s * out, 0, q) for q in zz] + [(s * out, 0, up - 6 + 6.5 * math.sin(a)) for a in np.linspace(.3, 1.5, 5)]
            col(P, [6.2] * (len(P) - 5) + [6.6 * math.cos(a) for a in np.linspace(.3, 1.5, 5)], 9, 36)
    else:
        for k in range(5): b = k * 1.257; m.cyl((5 * math.cos(b), 5 * math.sin(b), 97), (7 * math.cos(b), 7 * math.sin(b), 102), 1.5, 'plant__F4E9D2', 2.6, 7)
    return m.build('Site_Cactus_' + kind.capitalize(), 60)


def terrain(name, f, nx=80, na=72, r=.5, slot='rock__BC7351', skirt=-.06):
    """a polar height field, unit sized (100 cm), pivot at the centre of the placeholder it replaces"""
    m = M(); bm = bmesh.new(); rad = [r * (i / nx) ** .8 for i in range(nx + 1)]; c = bm.verts.new((0, 0, f(0, 0) * 100)); rows = []
    for q in rad[1:]: rows.append([bm.verts.new((q * math.cos(a) * 100, q * math.sin(a) * 100, f(q * math.cos(a), q * math.sin(a)) * 100)) for a in np.linspace(0, 2 * math.pi, na + 1)[:-1]])
    for k in range(na): bm.faces.new((c, rows[0][k], rows[0][(k + 1) % na]))
    for a, b in zip(rows, rows[1:]):
        for k in range(na): bm.faces.new((a[k], b[k], b[(k + 1) % na], a[(k + 1) % na]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces); z = sum(x.normal.z for x in bm.faces)
    if z < 0: bmesh.ops.reverse_faces(bm, faces=bm.faces[:])
    m.add(bm, slot); return m.build(name, 38)


def fb(x, y, s, o=5): return noise.fractal(V((x, y, s)), 1.0, 2.1, o)


def ridge(i):
    """eroded sandstone hill standing in for a scaled ball: base below the ground line, top at +50"""
    s = 10 + i * 7.3
    def f(x, y):
        r = math.hypot(x, y) / .5; a = math.atan2(y, x); wob = 1 + .16 * fb(math.cos(a) * 1.6, math.sin(a) * 1.6, s) ; e = max(0, 1 - r / wob)
        base = e ** .62; gul = abs(fb(x * 7, y * 7, s + 3, 4)); h = base * (.92 + .22 * fb(x * 4, y * 4, s + 5)) - .16 * gul * base ** .4 * (1 - .4 * base)
        t = h * 7; fl = math.floor(t); fr = t - fl; h = h * .35 + .65 * (fl + min(1, max(0, (fr - .30) / .34)) ** 1.0) / 7        # cliffs and ledges
        return min(.5, h * .5) if r < .999 else -.05
    return terrain(f'Site_Ridge_{"ABC"[i]}', f, slot='rock__FFFFFF')


def mesa(i):
    """flat-topped butte: diameter 100, height 100, pivot at the ground"""
    s = 40 + i * 9.1
    def f(x, y):
        r = math.hypot(x, y) / .5; a = math.atan2(y, x); ed = .60 + .11 * fb(math.cos(a) * 1.3, math.sin(a) * 1.3, s, 3) + .055 * fb(math.cos(a) * 5, math.sin(a) * 5, s, 4) + .03 * fb(math.cos(a) * 14, math.sin(a) * 14, s, 2)
        top = 1 - .03 * abs(fb(x * 6, y * 6, s))
        if r < ed: return top
        d = r - ed
        if d < .035: return top - (d / .035) * .32
        if d < .06: return top - .32 - (d - .035) * .6
        if d < .085: return top - .335 - ((d - .06) / .025) * .20
        u = min(1, (d - .085) / max(.02, 1 - ed - .085)); h0 = top - .535
        return max(-.05, h0 * (1 - u) ** 1.5 * (1 + .25 * fb(x * 9, y * 9, s + 2)) - .05 * u)
    return terrain(f'Site_Mesa_{"AB"[i]}', f, 96, 120, slot='rock__FFFFFF')


def sage(i):                                     # scrub: a tuft of short blades, about 50 cm
    m = M(); r = np.random.default_rng(20 + i); cols = ('plant__8C9A6B', 'plant__7A8757') if i < 2 else ('plant__C9A95E', 'plant__B08F4C'); bms = [bmesh.new(), bmesh.new()]
    for k in range(90 if i < 2 else 70):
        a = r.uniform(0, 6.28); t = r.uniform(.15, 1.25) if i < 2 else r.uniform(.05, .8); L = r.uniform(24, 44); b = V((r.normal(0, 6), r.normal(0, 6), -2)); d = V((math.cos(a) * math.sin(t), math.sin(a) * math.sin(t), math.cos(t))); w = d.cross(V((0, 0, 1))).normalized() * (2.6 if i < 2 else 1.2)
        bm = bms[k % 2]; mid = b + d * L * .55 + V((0, 0, 2)); e = b + d * L + V((0, 0, -4 * t)); n = d.cross(w).normalized() * .8
        q = [bm.verts.new(x) for x in (b - w * .4, b + w * .4, mid + w, e, mid - w)]; bm.faces.new(q); bm.faces.new([bm.verts.new(v.co - n * .3) for v in q][::-1])
    for bm, c in zip(bms, cols): m.add(bm, c)
    return m.build(f'Site_Scrub_{"ABC"[i]}', 180)


def stones():
    m = M(); r = np.random.default_rng(5)
    for k in range(7):
        bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=2, radius=1); s = r.uniform(5, 17); c = V((r.normal(0, 26), r.normal(0, 26), s * .25)); q = r.uniform(0, 9)
        for v in bm.verts: v.co = c + V((v.co.x * s * 1.25, v.co.y * s, v.co.z * s * .7)) * (1 + .28 * noise.noise(v.co * 1.3 + V((q, q, q))))
        m.add(bm, 'rock__B98561')
    return m.build('Site_Stones', 30)


def window():                                    # room window, pivot (-13, Y+310, 152): 208 x 134 frame, glass and blinds
    m = M(); c = 'paint__FFEECE'
    m.box((2, 0, 0), (5, 200, 126), 'paint__2A3B40', .5); m.box((-1.5, 0, 0), (1.5, 192, 120), 'glass__254859', .2)
    for j in range(14): m.box((-5, 0, -52 + j * 8), (4.6, 190, .8), 'paint__79A3A8', .2, ('Y', 38))
    for z in (-63, 63): m.box((-6, 0, z), (15, 208, 8), c, 1.4)
    for y in (-100, 100): m.box((-6, y, 0), (14.4, 7.8, 118.2), c, 1.2)
    m.box((-7, 0, 0), (11, 6, 120), c, 1); m.box((-10, 0, -69), (22, 218, 5), 'concrete__E6D8C0', 1.4); m.box((-13, 0, 4), (2, 3, 9), 'metal__C9C2AE', .6)
    return m.build('Site_RoomWindow')


def aircon():                                    # pivot (-19, Y+310, 47): 26 x 113 x 58
    m = M(); c = 'metal__D3D1BE'
    m.box((1, 0, 0), (24, 113, 58), c, 2.5); m.box((-12, 0, 4), (4, 103, 42), 'paint__38484A', .8)
    for j in range(9): m.box((-14, 0, -13 + j * 4.3), (4, 100, 1.2), c, .3, ('Y', -30))
    for y in (-50.5, 0, 50.5): m.box((-14, y, 4), (4.5, 2, 43), c, .5)
    m.box((-12.3, 34, -23), (2, 30, 7), 'paint__B9B6A2', .5); m.box((-13.6, 43, -23), (1.4, 5, 3), 'paint__B93F29', .4)
    for y in (-44, 44): m.box((-3, y, -31), (18, 5, 5), 'metal__7B7F80', .7)
    return m.build('Site_AirCon')


def lantern():                                   # pivot (-18, Y+184, 178): lit porch light
    m = M(); d = 'metal__583D36'
    m.box((6.5, 0, 4), (3, 12, 30), d, 1); m.box((1, 0, 19), (14, 4, 3), d, .8); m.box((0, 0, 15), (18, 19, 4), d, 1.6); m.box((0, 0, 19), (11, 12, 4), d, 1.6)
    m.box((0, 0, -1), (10, 11, 27), 'paint__FFF0BB__glow', 1.6); m.box((0, 0, -16), (14, 15, 3.4), d, 1)
    for x in (-5.8, 5.8):
        for y in (-6.3, 6.3): m.box((x, y, -1), (1.4, 1.4, 29), d, .3)
    return m.build('Site_Lantern')


def door():                                      # pivot (0, 0, 110) on the sliding group; slab 8 x 122 x 220. 'paint__Door' takes the player's paint
    m = M(); p, q, g = 'paint__Door', 'paint__236668', 'metal__F3B456'
    m.box((0, 0, 0), (7, 121, 219), p, 1)
    for s in (-1, 1):
        m.box((s * 3.6, 0, 33), (2.4, 86, 103), q, .8); m.box((s * 3.6, 0, -62), (2.4, 86, 57), q, .8)
        for z, h in ((33, 103), (-62, 57)):
            for e in (-1, 1): m.box((s * 4.6, 0, z + e * h / 2), (3, 92, 4.5), p, 1); m.box((s * 4.6, e * 43, z), (3, 4.5, h), p, 1)
        m.box((s * 4.2, 0, -101), (1.6, 112, 13), g, .5)
        m.box((s * 5, -47, -4), (2.4, 8, 27), g, .9); m.cyl((s * 5, -47, -2), (s * 11, -47, -2), 1.7, g, seg=12); m.tube([(s * 11, -48.5, -2), (s * 11.3, -42, -2), (s * 10.6, -33, -2.6)], 1.6, g, 8)
        m.cyl((s * 4, -47, 14), (s * 6.8, -47, 14), 3, g, 2.7, 14); m.cyl((s * 4, 0, 92), (s * 5, 0, 92), 1.6, g, seg=10)
    return m.build('Site_RoomDoor')


ALL = dict(Site_Pylon=pylon, Site_CanopyPost=post, Site_WheelStop=wheelstop, Site_FenceBay=fence, Site_PowerPole=pole, Site_Cactus_Arms=lambda: cactus('arms'), Site_Cactus_Tall=lambda: cactus('tall'), Site_Cactus_Barrel=lambda: cactus('barrel'),
           Site_Ridge_A=lambda: ridge(0), Site_Ridge_B=lambda: ridge(1), Site_Ridge_C=lambda: ridge(2), Site_Mesa_A=lambda: mesa(0), Site_Mesa_B=lambda: mesa(1), Site_Scrub_A=lambda: sage(0), Site_Scrub_B=lambda: sage(1), Site_Scrub_C=lambda: sage(2), Site_Stones=stones,
           Site_RoomWindow=window, Site_AirCon=aircon, Site_Lantern=lantern, Site_RoomDoor=door)


def export(o):
    n = o.name[3:]; os.makedirs(f'{OUT}/{n}', exist_ok=True); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.fbx(filepath=f'{OUT}/{n}/SM_{n}.fbx', use_selection=True, object_types={'MESH'}, apply_scale_options='FBX_SCALE_ALL', axis_forward='-Z', axis_up='Y', use_mesh_modifiers=True, mesh_smooth_type='FACE', add_leaf_bones=False, path_mode='STRIP', use_tspace=False)


if __name__ == '__main__':
    bpy.ops.wm.read_factory_settings(use_empty=True); spec = {}
    for n, f in ALL.items():
        o = f(); export(o); b = np.array([v.co[:] for v in o.data.vertices]) * (100, -100, 100); t = sum(len(p.vertices) - 2 for p in o.data.polygons)
        spec[n] = dict(min=b.min(0).round(1).tolist(), max=b.max(0).round(1).tolist(), tris=t, slots=[m.name for m in o.data.materials]); print('MODEL', n, t, spec[n]['min'], spec[n]['max'], len(spec[n]['slots']))
    json.dump(spec, open('/home/claude/art/phase3/models.json', 'w'), indent=1); bpy.ops.wm.save_as_mainfile(filepath='/home/claude/art/phase3/models.blend')
