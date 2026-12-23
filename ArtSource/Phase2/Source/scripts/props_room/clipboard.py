import sys; sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk; rk.reset()
import bpy, bmesh, math
from mathutils import Vector
K = rk.K
parts = []
# local x -0.045 (wall) .. +0.045, faces +X; y +-0.24, z +-0.34
def slab(name, hy, hz, r, x0, x1, mat, bev):
    bm = bmesh.new()
    pts = rk.rrect_pts(hy, hz, r, 5)
    vs = [bm.verts.new((x0, y, z)) for y, z in pts]
    f = bm.faces.new(vs)
    ext = bmesh.ops.extrude_face_region(bm, geom=[f])
    bmesh.ops.translate(bm, verts=[e for e in ext['geom'] if isinstance(e, bmesh.types.BMVert)], vec=(x1 - x0, 0, 0))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    o = rk.from_bm(bm, name, mat)
    if bev: rk.add_bevel(o, bev, 2)
    return o
board = slab('board', 0.235, 0.335, 0.035, -0.044, -0.030, 'plastic_beige', 0.004)
rk.hard(board); parts.append(board)
# under-sheet (slightly rotated) and the top sheet with the unique texture
us = slab('under', 0.205, 0.27, 0.002, -0.0298, -0.0285, 'paper_white', 0)
rk.xform(us, rot=(math.radians(-2.5), 0, 0)); rk.xform(us, loc=(0, 0.006, -0.035)); parts.append(us)
SY, SZ = 0.205, 0.275
bm = bmesh.new(); nyy, nzz = 6, 8; G = []
for j in range(nzz + 1):
    row = []
    for i in range(nyy + 1):
        y = -SY + 2 * SY * i / nyy; z = -SZ + 2 * SZ * j / nzz - 0.03
        # lower corner curls off the board
        cu = max(0, (y / SY) * 0.5 + (-(z + 0.03) / SZ) * 0.5 - 0.45) ** 2 * 0.06
        row.append(bm.verts.new((-0.0275 + cu, y, z)))
    G.append(row)
for j in range(nzz):
    for i in range(nyy):
        bm.faces.new((G[j][i], G[j][i + 1], G[j + 1][i + 1], G[j + 1][i]))
sh = rk.from_bm(bm, 'sheet', 'clipboard_sheet')
if sh.data.polygons[0].normal.x < 0: sh.data.flip_normals()
rk.uv_planar(sh, 1, 2, (-SY, -SZ - 0.03), (SY, SZ - 0.03))
rk.mod(sh, 'SOLIDIFY', thickness=0.0012, offset=-1); rk.apply(sh); rk.smooth(sh, False)
# fix UVs on the back/rim (solidify copies them; fine) 
parts.append(sh)
# chunky chrome lever clip
base = slab('clipbase', 0.095, 0.035, 0.012, -0.0285, -0.0245, 'metal_chrome', 0.0015)
rk.xform(base, loc=(0, 0, 0.27)); rk.hard(base); parts.append(base)
hinge = rk.cyl('hinge', 0.011, 0.15, (-0.016, 0, 0.297), 'metal_chrome', seg=16, axis='Y', bevel=0.002, segs=1); parts.append(rk.hard(hinge))
# lever: curved plate arching up and out from the hinge
bm = bmesh.new(); prof = []
for k in range(11):
    t = k / 10; a = math.radians(-35 + 165 * t)
    prof.append(Vector((-0.016 + 0.036 * math.cos(a), 0, 0.297 + 0.03 * math.sin(a) + 0.012 * t)))
prof = [Vector((-0.016 + 0.006, 0, 0.297 - 0.05))] + prof
rows = []
for p in prof:
    rows.append([bm.verts.new((p.x, y, p.z)) for y in (-0.075, -0.05, 0.05, 0.075)])
for i in range(len(rows) - 1):
    for k in range(3): bm.faces.new((rows[i][k], rows[i][k + 1], rows[i + 1][k + 1], rows[i + 1][k]))
lev = rk.from_bm(bm, 'lever', 'metal_chrome')
rk.mod(lev, 'SOLIDIFY', thickness=0.004, offset=0); rk.add_bevel(lev, 0.001, 1); rk.apply(lev); rk.smooth(lev, False); parts.append(lev)
# jaw pressing on the sheet
jaw = rk.box('jaw', (0.006, 0.17, 0.035), (-0.0245, 0, 0.245), 'metal_chrome', bevel=0.0025, segs=2); parts.append(rk.hard(jaw))
# pen tucked under the clip
pen = rk.cyl('pen', 0.0065, 0.17, (0, 0, 0), 'plastic_red', seg=12, bevel=0.002, segs=1)
cap = rk.cyl('pencap', 0.0072, 0.05, (0, 0, 0.06), 'plastic_black', seg=12, bevel=0.002, segs=1)
tip = rk.cyl('pentip', 0.0065, 0.016, (0, 0, -0.093), 'plastic_black', seg=12, r2=0.0015, bevel=0)
for q in (pen, cap, tip):
    rk.hard(q); rk.xform(q, rot=(math.radians(-8), 0, 0)); rk.xform(q, loc=(-0.0155, 0.196, 0.20)); parts.append(q)
# wall nail behind the hanging hole
nail = rk.cyl('nail', 0.006, 0.01, (-0.012, 0, 0.318), 'metal_black', seg=10, axis='X', bevel=0.002, segs=1); parts.append(rk.hard(nail))
for p in parts: rk.uv_auto(p)
o = rk.join(parts, 'SM_Room_Clipboard')
rk.finish('Room_Clipboard', o, flip_preview=True)
