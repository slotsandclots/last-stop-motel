import sys; sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk; rk.reset()
import bpy, bmesh, math
from mathutils import Vector
K = rk.K
PI = math.pi
MT = -0.035   # mattress top in laundry-local z
X0, X1, Y0, Y1 = -0.70, 1.30, -0.78, 0.78
HS = 1.0
def mound(x, y):
    g = lambda cx, cy, sx, sy, a: a * math.exp(-(((x - cx) / sx) ** 2 + ((y - cy) / sy) ** 2))
    return (g(0.05, 0.10, 0.50, 0.42, 0.10) + g(0.55, -0.25, 0.35, 0.30, 0.075) + g(1.00, 0.35, 0.28, 0.26, 0.06)
            + g(-0.40, -0.35, 0.30, 0.28, 0.045) + g(0.40, 0.45, 0.30, 0.22, 0.04))
def ridged(p):
    r = 0.0; a = 1.0; f = 1.0
    for _ in range(3):
        n = rk.nz(Vector(p) * f); r += a * (1 - abs(n)) ** 2.2; a *= 0.45; f *= 2.1
    return r
def height(x, y):
    # irregular outline: distance to the heap edge
    ex = min(x - X0, X1 - x) ; ey = min(y - Y0, Y1 - y)
    e = min(ex, ey) + 0.06 * rk.nz((x * 2.5, y * 2.5, 5.0))
    edge = max(0.0, min(1.0, e / 0.18)); edge = edge * edge * (3 - 2 * edge)
    h = 0.6 * mound(x, y) * (0.55 + 0.45 * edge)
    cr = ridged((x * 2.6, y * 3.0, 0.5)) * 0.10 + ridged((x * 8, y * 8, 2.0)) * 0.014
    return 0.016 + max(-0.01, HS * (h + (cr - 0.03) * (0.6 + 0.4 * edge)) * edge)
nx, ny = 52, 42
bm = bmesh.new(); G = []
for i in range(nx + 1):
    row = []
    for j in range(ny + 1):
        x = X0 + (X1 - X0) * i / nx; y = Y0 + (Y1 - Y0) * j / ny
        # wobble the boundary so the outline isn't a rectangle
        ex0, ex1, ey0, ey1 = x - X0, X1 - x, y - Y0, Y1 - y
        W = 0.09 * (0.5 + 0.5 * rk.nz((x * 2.2, y * 2.2, 9.0)))
        fall = lambda e: max(0.0, 1 - e / 0.22) ** 1.5
        x += W * (fall(ex0) - fall(ex1)); y += W * (fall(ey0) - fall(ey1))
        # lateral pinch: fabric gathers toward the mounds
        dx = 0.02 * rk.nz((x * 3, y * 3, 13.0)); dy = 0.02 * rk.nz((x * 3, y * 3, 17.0))
        row.append(bm.verts.new((x + dx, y + dy, MT + height(x, y))))
    G.append(row)
for i in range(nx):
    for j in range(ny):
        bm.faces.new((G[i][j], G[i + 1][j], G[i + 1][j + 1], G[i][j + 1]))
sheet = rk.from_bm(bm, 'heap', 'linen_used')
rk.mod(sheet, 'SOLIDIFY', thickness=0.012, offset=-1)
rk.apply(sheet); rk.smooth(sheet, False)
parts = [sheet]
# twisted, bunched sheet ropes lying on the heap
def rope(name, ctrl, r0, seed):
    pts = []
    n = 34
    for k in range(n + 1):
        t = k / n
        # Catmull-Rom through ctrl
        m = len(ctrl) - 1; f = t * m; i = min(int(f), m - 1); u = f - i
        P = [Vector(ctrl[max(0, min(m, i + d))]) for d in (-1, 0, 1, 2)]
        p = 0.5 * ((2 * P[1]) + (-P[0] + P[2]) * u + (2 * P[0] - 5 * P[1] + 4 * P[2] - P[3]) * u * u + (-P[0] + 3 * P[1] - 3 * P[2] + P[3]) * u ** 3)
        pts.append(p)
    # set z on top of the heap
    for p in pts: p.z = MT + height(p.x, p.y) * 0.7 + r0 * 0.45
    o = rk.tube(name, [tuple(p) for p in pts], r0, 'linen_used', cyclic=False, bevel_res=3)
    # taper ends, twist-wrinkle displacement
    for v in o.data.vertices:
        c = v.co; dmin = min(range(len(pts)), key=lambda k: (pts[k] - c).length_squared); t = dmin / n
        taper = 0.45 + 0.55 * math.sin(PI * min(1, max(0, t)) ) ** 0.5
        ctr = pts[dmin]; d = c - ctr
        s = 1 + 0.32 * rk.nz((c.x * 9 + seed, c.y * 9, c.z * 9)) + 0.12 * math.sin(t * 26 + math.atan2(d.z, d.y) * 2)
        d = d * taper * s; d.z *= 0.6; d.x *= 1.15; d.y *= 1.15
        v.co = ctr + d
        if v.co.z < MT + 0.01: v.co.z = MT + 0.01
    rk.smooth(o, False); return o
parts.append(rope('ropeA', [(-0.55, 0.40, 0), (-0.20, 0.15, 0), (0.20, 0.05, 0), (0.55, -0.20, 0), (0.85, -0.10, 0)], 0.12, 1.0))
parts.append(rope('ropeB', [(0.70, 0.60, 0), (0.95, 0.35, 0), (1.15, 0.05, 0), (1.05, -0.35, 0)], 0.10, 7.0))
parts.append(rope('ropeC', [(-0.60, -0.55, 0), (-0.25, -0.45, 0), (0.05, -0.55, 0)], 0.08, 4.0))
zmax = max(v.co.z for p in parts for v in p.data.vertices)
k = (0.205 - MT) / (zmax - MT)
if k < 1:
    for p in parts:
        for v in p.data.vertices: v.co.z = MT + (v.co.z - MT) * k
kk = min(k, 1.0)
ZTOP = 0.205
# ---- review P1-3: one or two crumpled, used pillows at the head end (the clean ones live in CleanCovers,
# so without these the dirty bed read as "stripped" instead of "slept in").
def used_pillow(name, cx, cy, rz, L=0.70, D=0.44, H=0.15, dent=0.4, fold=0.05, seed=0.0, nu=24, nv=14):
    bm = bmesh.new(); top = []; bot = []
    for j in range(nv + 1):
        rt, rb = [], []
        v = -1 + 2 * j / nv
        for i in range(nu + 1):
            u = -1 + 2 * i / nu
            x = v * D / 2 * (1 - 0.08 * (1 - u * u)); y = u * L / 2 * (1 - 0.06 * (1 - v * v))
            h = H / 2 * max(0, 1 - abs(u) ** 3) ** 0.42 * max(0, 1 - abs(v) ** 3) ** 0.42
            h *= 1 - dent * math.exp(-((u - 0.1) / 0.35) ** 2 - (v / 0.6) ** 2)        # head dent
            cr = 1 - abs(rk.nz((u * 2.2 + seed, v * 2.2, 0.7)))
            h *= 1 + 0.35 * (cr ** 3 - 0.3) + 0.12 * rk.nz((u * 5 + seed, v * 5, 3.1))  # crumple
            on_edge = i in (0, nu) or j in (0, nv)
            zb = fold * u * u
            rt.append(bm.verts.new((x, y, zb + h))); rb.append(rt[-1] if on_edge else bm.verts.new((x, y, zb - h * 0.7)))
        top.append(rt); bot.append(rb)
    for j in range(nv):
        for i in range(nu):
            bm.faces.new((top[j][i], top[j + 1][i], top[j + 1][i + 1], top[j][i + 1]))
            bm.faces.new((bot[j][i], bot[j][i + 1], bot[j + 1][i + 1], bot[j + 1][i]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    o = rk.from_bm(bm, name, 'linen_used')
    rk.xform(o, rot=(math.radians(6), math.radians(-8), math.radians(rz)))
    rk.xform(o, loc=(cx, cy, 0))
    # rest on the heap: lift so the underside meets the sheet surface, conform the lowest verts to it
    surf = lambda x, y: MT + (0.016 + max(0.0, height(x, y) - 0.016)) * kk + 0.006
    cen = [v.co.z for v in o.data.vertices if (v.co.x - cx) ** 2 + (v.co.y - cy) ** 2 < 0.08 ** 2]
    lift = surf(cx, cy) - min(cen) - 0.01
    for v in o.data.vertices:
        v.co.z += lift
        sz = surf(v.co.x, v.co.y)
        if v.co.z < sz: v.co.z = sz + (v.co.z - sz) * 0.1
    zt = max(v.co.z for v in o.data.vertices); zb = min(v.co.z for v in o.data.vertices)
    if zt > ZTOP:  # keep the loose fit box: squash the pillow onto the heap rather than float it above
        for v in o.data.vertices: v.co.z = zb + (v.co.z - zb) * (ZTOP - zb) / (zt - zb)
    rk.smooth(o, False); return o
parts.append(used_pillow('pillowA', 1.02, -0.40, 18, seed=0.0))
parts.append(used_pillow('pillowB', 0.96, 0.43, -32, dent=0.25, fold=0.09, seed=5.0))
for p in parts: rk.uv_auto(p)
o = rk.join(parts, 'SM_Room_Bed_Laundry')
rk.finish('Room_Bed_Laundry', o)
