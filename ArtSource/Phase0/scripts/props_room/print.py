import sys; sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk; rk.reset()
import bpy, bmesh, math
K = rk.K
HY, HZ = 0.68, 0.435
parts = []
def rounded(pts, r, n=3):
    """round each interior corner of a polyline (inset, depth) by r using n segments (simple chaikin)."""
    out = pts
    for _ in range(n):
        nw = [out[0]]
        for i in range(len(out) - 1):
            a, b = out[i], out[i + 1]
            nw += [(a[0] * .75 + b[0] * .25, a[1] * .75 + b[1] * .25), (a[0] * .25 + b[0] * .75, a[1] * .25 + b[1] * .75)]
        nw.append(out[-1]); out = nw
    return out
prof = [(0.0, 0.035), (0.0, -0.008), (0.004, -0.03), (0.018, -0.038), (0.032, -0.034), (0.036, -0.024), (0.05, -0.021), (0.056, -0.016), (0.058, -0.004), (0.058, 0.035)]
prof = rounded(prof, 0, 2)
fr = rk.frame_sweep('frame', HY, HZ, prof, 'wood_walnut', closed=True)
rk.smooth(fr, True, 50); rk.apply(fr); rk.uv_frame(fr, HY, HZ); parts.append(fr)
# cream mat with a bevelled cut edge
M0 = 0.056; MW = 0.065
mat = rk.frame_sweep('mat', HY, HZ, [(M0, 0.006), (M0, -0.002), (M0 + MW - 0.004, -0.002), (M0 + MW, 0.003), (M0 + MW, 0.006)], 'paper_white', closed=True)
rk.smooth(mat, True, 40); rk.apply(mat); parts.append(mat)
# print plane, 0-1 UVs, faces -X
py, pz = HY - M0 - MW, HZ - M0 - MW
bm = bmesh.new()
vs = [bm.verts.new((0.003, y, z)) for y, z in ((py, pz), (-py, pz), (-py, -pz), (py, -pz))]
f = bm.faces.new(vs)
o = rk.from_bm(bm, 'print', 'print_desert')
if o.data.polygons[0].normal.x > 0: o.data.flip_normals()
rk.uv_planar(o, 1, 2, (-py, -pz), (py, pz), flip_u=True)
parts.append(o)
# back board (hidden) + two felt bumpers + hanging wire
bb = rk.box('backboard', (0.006, 2 * HY - 0.05, 2 * HZ - 0.05), (0.03, 0, 0), 'cardboard', bevel=0.002, segs=1); parts.append(rk.hard(bb))
for p in parts[1:]: rk.uv_auto(p)
o = rk.join(parts, 'SM_Room_WallPrint')
rk.finish('Room_WallPrint', o)
