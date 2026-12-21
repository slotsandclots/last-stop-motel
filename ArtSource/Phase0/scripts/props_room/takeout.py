import sys; sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk; rk.reset()
import bpy, bmesh, math
from mathutils import Vector, Matrix
K = rk.K
PI = math.pi
FLOOR = -0.09
def tray(name, bx, by, tx, ty, h, flange=0.009, n=6):
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=n, y_segments=n, size=0.5)
    for v in bm.verts: v.co = Vector((v.co.x * 2 * bx, v.co.y * 2 * by, 0))
    bnd = [e for e in bm.edges if e.is_boundary]
    ext = bmesh.ops.extrude_edge_only(bm, edges=bnd)
    up = [g for g in ext['geom'] if isinstance(g, bmesh.types.BMVert)]
    for v in up: v.co = Vector((v.co.x * tx / bx, v.co.y * ty / by, h))
    bnd2 = [g for g in ext['geom'] if isinstance(g, bmesh.types.BMEdge) and g.is_boundary]
    ext2 = bmesh.ops.extrude_edge_only(bm, edges=bnd2)
    for v in [g for g in ext2['geom'] if isinstance(g, bmesh.types.BMVert)]:
        v.co = Vector((v.co.x * (tx + flange) / tx, v.co.y * (ty + flange) / ty, h))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    o = rk.from_bm(bm, name, 'paper_white')
    # make normals point outward (bottom faces down)
    if sum(p.normal.z for p in o.data.polygons if p.center.z < 1e-4) > 0: o.data.flip_normals()
    return o
parts = []
# tray sits on the floor
TY = 0.10   # half depth at the rim (was 0.115: a shallower clamshell lets the lid open further inside the fit box)
tr = tray('tray', 0.125, 0.082, 0.145, TY, 0.062)
rk.xform(tr, loc=(0, 0, FLOOR))
rk.mod(tr, 'SOLIDIFY', thickness=0.003, offset=-1); rk.add_bevel(tr, 0.0012, 1, angle=40); rk.apply(tr); rk.smooth(tr, False, 50)
parts.append(tr)
# lid: inverted tray hinged at +Y rim, opened ~13 deg, with a dent
ld = tray('lid', 0.135, TY - 0.01, 0.145, TY, 0.038)
for v in ld.data.vertices: v.co.z = -v.co.z
ld.data.flip_normals()
# dent near the front-left corner of the lid top
for v in ld.data.vertices:
    if v.co.z > -0.004:
        d = math.hypot(v.co.x + 0.07, v.co.y + 0.05); v.co.z -= 0.010 * math.exp(-(d / 0.045) ** 2)
top_faces = set()
for p in ld.data.polygons:
    c = p.center
    if c.z > -0.004 and abs(c.x) < 0.134 and abs(c.y) < TY - 0.011: p.material_index = 1; top_faces.add(p.index)
ld.data.materials.append(K.mat('takeout_print'))
rk.uv_planar(ld, 0, 1, (-0.125, -(TY - 0.01)), (0.125, TY - 0.01), faces=top_faces)
rk.uv_box(ld, faces={p.index for p in ld.data.polygons if p.index not in top_faces})
rk.mod(ld, 'SOLIDIFY', thickness=0.003, offset=-1); rk.add_bevel(ld, 0.0012, 1, angle=40); rk.apply(ld); rk.smooth(ld, False, 50)
# lock tab on the front flange
tab = rk.box('tab', (0.05, 0.022, 0.003), (0, -TY - 0.009 - 0.006, -0.038), 'paper_white', bevel=0.001, segs=1); rk.hard(tab)
rk.uv_auto(tab)   # review P3-15: the tab had default 0-1 UVs (64x paper density)
rk.xform(tab, loc=(0, 0.0, 0.0))
lid = rk.join([ld, tab], 'lid')
rim = FLOOR + 0.062
OPEN = 42   # review P2-5 asked ~70 deg; 42 deg is the most the 14 cm-tall fit box allows (+5 cm tolerance)
H = Matrix.Translation((0, TY, rim)) @ Matrix.Rotation(math.radians(-OPEN), 4, 'X') @ Matrix.Translation((0, -TY, 0))
lid.data.transform(H @ Matrix.Translation((0, 0, 0.038))); parts.append(lid)
# fries heaped in the open box, a few tipped out onto the carpet in front, a ketchup smear in the corner
import random
R_ = random.Random(7)
def fry(name, L, loc, rz, rx=0.0, ry=0.0):
    f = rk.box(name, (0.011, L, 0.011), (0, 0, 0), 'plastic_gold', bevel=0.002, segs=1); rk.hard(f)
    rk.xform(f, rot=(math.radians(rx), math.radians(ry), math.radians(rz))); rk.xform(f, loc=loc); return f
for i in range(11):
    x = R_.uniform(-0.10, 0.10); y = R_.uniform(-0.065, 0.065); z = FLOOR + 0.012 + 0.011 * (i % 3) + R_.uniform(0, 0.006)
    parts.append(fry(f'fin{i}', R_.uniform(0.07, 0.10), (x, y, z), R_.uniform(-80, 80), R_.uniform(-12, 12), R_.uniform(-10, 10)))
for i, (x, y, rz, L) in enumerate([(-0.075, -0.13, 74, 0.085), (-0.02, -0.142, 97, 0.09), (0.035, -0.125, 62, 0.075), (0.09, -0.14, 108, 0.08)]):
    parts.append(fry(f'fout{i}', L, (x, y, FLOOR + 0.0056), rz))
# two fries leaning on the front rim, half out
for i, (x, rz) in enumerate([(-0.045, 8), (0.06, -14)]):
    parts.append(fry(f'flean{i}', 0.095, (x, -TY - 0.005, FLOOR + 0.045), rz, -28))
bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=16, v_segments=8, radius=1.0)
for v in bm.verts: v.co = Vector((v.co.x * 0.032, v.co.y * 0.022, max(v.co.z, -0.2) * 0.006 + 0.0))
ket = rk.from_bm(bm, 'ketchup', 'plastic_red'); rk.xform(ket, loc=(0.09, 0.05, FLOOR + 0.0045)); rk.smooth(ket, False); parts.append(ket)
for p in parts[2:]: rk.uv_auto(p)
rk.uv_auto(tr)
o = rk.join(parts, 'SM_Room_TakeoutCarton')
rk.finish('Room_TakeoutCarton', o)
