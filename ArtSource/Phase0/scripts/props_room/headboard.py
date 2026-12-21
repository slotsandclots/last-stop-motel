import sys; sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk; rk.reset()
import bpy, bmesh, math
from mathutils import Vector
K = rk.K
parts = []
# local: x -0.05..0.05 (wall at +0.05, faces -X), y +-1.04, z -0.74..0.74
# backing board
bb = rk.box('back', (0.025, 2.00, 1.40), (0.0375, 0, -0.03), 'wood_walnut', bevel=0.006, segs=2); parts.append(rk.hard(bb))
# posts
for sy in (-1, 1):
    p = rk.box('post', (0.09, 0.085, 1.42), (0.005, sy * 0.995, -0.03), 'wood_walnut', bevel=0.014, segs=3); parts.append(rk.hard(p))
    cap = rk.box('cap', (0.10, 0.095, 0.05), (0.0, sy * 0.995, 0.705), 'wood_walnut', bevel=0.018, segs=3); parts.append(rk.hard(cap))
# crown rail (chunky, rounded) and lower rail at mattress height
cr = rk.box('crown', (0.085, 1.92, 0.11), (0.005, 0, 0.645), 'wood_walnut', bevel=0.025, segs=4); parts.append(rk.hard(cr))
lr = rk.box('lowrail', (0.075, 1.92, 0.07), (0.01, 0, -0.06), 'wood_walnut', bevel=0.014, segs=3); parts.append(rk.hard(lr))
# tufted vinyl panel between posts: y +-0.95, z -0.025..0.59
Y0, Y1, Z0, Z1 = -0.952, 0.952, -0.03, 0.594
ny, nz = 64, 26
bm = bmesh.new(); grid = []
a, b = (Y1 - Y0) / 10, (Z1 - Z0) / 4  # diamond lattice spacing
P = 0.042
for j in range(nz + 1):
    row = []
    for i in range(ny + 1):
        y = Y0 + (Y1 - Y0) * i / ny; z = Z0 + (Z1 - Z0) * j / nz
        u = (y - Y0) / a; v = (z - Z0) / b
        s1 = u + v; s2 = u - v
        d1 = abs(s1 / 2 - round(s1 / 2)) * 2; d2 = abs(s2 / 2 - round(s2 / 2)) * 2   # 0 on pleat lines, 1 mid-cell
        dl = min(d1, d2)
        puff = P * (0.25 + 0.75 * math.sin(min(dl, 1) * math.pi / 2) ** 0.8)
        # button dimples at lattice points (u, v integer & u+v even)
        bu, bv = round(u), round(v)
        cands = [(bu, bv), (bu + 1, bv), (bu - 1, bv), (bu, bv + 1), (bu, bv - 1)]
        dmin = min(math.hypot((u - cu) * a, (v - cv) * b) for cu, cv in cands if (cu + cv) % 2 == 0 and 0 < cu < 10 and 0 < cv < 4) if any((cu + cv) % 2 == 0 and 0 < cu < 10 and 0 < cv < 4 for cu, cv in cands) else 1
        puff *= 1 - 0.85 * math.exp(-(dmin / 0.035) ** 2)
        # roll into the frame at the borders
        e = min(y - Y0, Y1 - y, z - Z0, Z1 - z)
        puff *= math.sin(min(e / 0.05, 1) * math.pi / 2) ** 0.5 if e > 0 else 0.0
        puff = max(puff, 0.004)
        row.append(bm.verts.new((0.025 - puff, y, z)))
    grid.append(row)
for j in range(nz):
    for i in range(ny):
        bm.faces.new((grid[j][i], grid[j + 1][i], grid[j + 1][i + 1], grid[j][i + 1]))
bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
pan = rk.from_bm(bm, 'panel', 'vinyl_red')
for f in pan.data.polygons: f.use_smooth = True
parts.append(pan)
# brass buttons
for cu in range(1, 10):
    for cv in range(1, 4):
        if (cu + cv) % 2: continue
        y = Y0 + cu * a; z = Z0 + cv * b
        bt = rk.lathe('btn', [(0, 0.0), (0.011, 0.0), (0.011, 0.003), (0.008, 0.008), (0.0, 0.009)], seg=12, mat='metal_brass')
        rk.xform(bt, rot=(0, -math.pi / 2, 0)); rk.xform(bt, loc=(0.025 - 0.006, y, z)); rk.smooth(bt, False)
        parts.append(bt)
# brass nailhead trim along the panel border (top and sides)
for yi in range(-17, 18):
    y = yi * 0.054
    for z in (Z1 + 0.012,):
        n = rk.lathe('nail', [(0, 0), (0.007, 0), (0.0055, 0.004), (0, 0.005)], seg=8, mat='metal_brass')
        rk.xform(n, rot=(0, -math.pi / 2, 0)); rk.xform(n, loc=(-0.0385, y, 0.651 - 0.04)); rk.smooth(n, False); parts.append(n)
for p in parts: rk.uv_auto(p)
o = rk.join(parts, 'SM_Room_Bed_Headboard')
rk.finish('Room_Bed_Headboard', o)
