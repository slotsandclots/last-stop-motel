import sys; sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk; rk.reset()
import bpy, bmesh, math
from mathutils import Vector
K = rk.K
parts = []
# --- bed base: walnut platform with top lip, kick plinth, raised panels on foot + sides
kick = rk.box('kick', (2.16, 1.66, 0.10), (0, 0, -0.165), 'plastic_black', bevel=0.006, segs=2); parts.append(rk.hard(kick))
car = rk.box('carcass', (2.25, 1.75, 0.32), (0, 0, 0.0), 'wood_walnut', bevel=0.010, segs=3); parts.append(rk.hard(car))
lip = rk.box('lip', (2.28, 1.78, 0.05), (0, 0, 0.17), 'wood_walnut', bevel=0.014, segs=3); parts.append(rk.hard(lip))
brail = rk.box('brail', (2.27, 1.77, 0.04), (0, 0, -0.135), 'wood_walnut', bevel=0.010, segs=3); parts.append(rk.hard(brail))
# raised panels: foot end (-X) 2, each side 3
for y in (-0.42, 0.42):
    p = rk.box('pf', (0.03, 0.74, 0.17), (-1.13, y, 0.01), 'wood_walnut', bevel=0.010, segs=3); parts.append(rk.hard(p))
for sy in (-1, 1):
    for x in (-0.72, 0.0, 0.72):
        p = rk.box('ps', (0.64, 0.03, 0.17), (x, sy * 0.88, 0.01), 'wood_walnut', bevel=0.010, segs=3); parts.append(rk.hard(p))
# --- mattress: soft box, top exactly at 0.485
bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1)
for v in bm.verts: v.co = Vector((v.co.x * 2.23, v.co.y * 1.79, v.co.z * 0.296)) + Vector((0, 0, 0.485 - 0.148))
mat = rk.from_bm(bm, 'mattress', 'linen_white')
rk.add_bevel(mat, 0.045, 5); rk.apply(mat)
rk.smooth(mat, False); parts.append(mat)
# piping on the top & bottom edges + a quilting border seam
for z, hx, hy in ((0.468, 1.112, 0.892), (0.207, 1.112, 0.892)):
    pts = [(x, y, z) for x, y in rk.rrect_pts(hx, hy, 0.03, 3)]
    parts.append(rk.tube('pipe', pts, 0.008, 'linen_white', bevel_res=1))
# side handles (stitched straps) – 2 per long side
for sy in (-1, 1):
    for x in (-0.45, 0.45):
        h = rk.box('handle', (0.16, 0.014, 0.035), (x, sy * 0.902, 0.33), 'linen_white', bevel=0.006, segs=2); parts.append(rk.hard(h))
for p in parts: rk.uv_auto(p)
o = rk.join(parts, 'SM_Room_Bed_Frame')
rk.finish('Room_Bed_Frame', o)
