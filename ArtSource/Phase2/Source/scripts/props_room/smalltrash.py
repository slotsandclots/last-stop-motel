import sys; sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk; rk.reset()
import bpy, bmesh, math
from mathutils import Vector, Matrix
K = rk.K
PI = math.pi
# ================= soda can: lying along X, local box x+-0.15, y/z +-0.085, floor z -0.11
R = 0.074
# profile along the can axis a (bottom -0.137 .. top +0.137): (r, a, region) region 0=metal 1=label
P = [(0.0, -0.128, 0), (0.035, -0.128, 0), (0.05, -0.134, 0), (0.060, -0.137, 0), (0.066, -0.132, 0), (0.070, -0.122, 0),
     (R, -0.108, 0), (R, -0.100, 1)] + [(R, -0.100 + 0.188 * k / 22, 1) for k in range(1, 22)] + [(R, 0.088, 1), (R, 0.094, 0),
     (0.068, 0.112, 0), (0.062, 0.122, 0), (0.063, 0.130, 0), (0.060, 0.136, 0), (0.056, 0.131, 0), (0.054, 0.126, 0), (0.0, 0.126, 0)]
seg = 32
bm = bmesh.new(); rings = []
for i in range(seg):
    t = 2 * PI * i / seg
    rings.append([bm.verts.new((a, r * math.cos(t), r * math.sin(t))) for r, a, _ in P])
uvl = bm.loops.layers.uv.new('UVMap')
for i in range(seg):
    A, B = rings[i], rings[(i + 1) % seg]
    for j in range(len(P) - 1):
        f = bm.faces.new((A[j], A[j + 1], B[j + 1], B[j]))
        lab = P[j][2] == 1 and P[j + 1][2] == 1
        f.material_index = 1 if lab else 0
        if lab:
            for lp, (ii, jj) in zip(f.loops, ((i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j))):
                lp[uvl].uv = (ii / seg, (P[jj][1] + 0.100) / 0.188)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
can = rk.from_bm(bm, 'can', 'metal_chrome'); can.data.materials.append(K.mat('soda_label'))
# crush: pinch the middle, buckle folds, dents
for v in can.data.vertices:
    a, y, z = v.co; r = math.hypot(y, z)
    if r < 1e-6: continue
    th = math.atan2(z, y)
    w = math.exp(-((a + 0.01) / 0.055) ** 2)
    buck = 1 - 0.17 * w * abs(math.sin(3 * th + a * 40)) ** 0.7
    dent = 1 - 0.12 * max(0, rk.nz((a * 18, y * 18, z * 18))) * min(1, (0.11 - abs(a)) / 0.02 if abs(a) < 0.11 else 0)
    acc = 1 - 0.09 * math.exp(-((a + 0.01) / 0.07) ** 2) * abs(math.sin(a * 75 + th * 0.5))
    buck *= acc
    y2 = y * buck * dent * (1 + 0.26 * w); z2 = z * buck * dent * (1 - 0.58 * w)
    # slight bend of the axis
    v.co = Vector((a, y2, z2 + 0.012 * math.cos(a / 0.137 * PI / 2)))
# pull tab on the lid
tab = rk.box('tab', (0.004, 0.036, 0.020), (0.131, 0, 0.018), 'metal_chrome', bevel=0.003, segs=1); rk.hard(tab)
rk.xform(tab, rot=(0, math.radians(-8), 0))
rk.smooth(can, False)
o = rk.join([can, tab], 'SM_Room_SodaCan')
rk.uv_auto(o)
rk.xform(o, rot=(math.radians(12), 0, math.radians(8)))
zmin = min(v.co.z for v in o.data.vertices); rk.xform(o, loc=(0, 0, -0.106 - zmin))
rk.finish('Room_SodaCan', o)
