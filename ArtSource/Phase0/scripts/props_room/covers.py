import sys; sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk; rk.reset()
import bpy, bmesh, math
from mathutils import Vector, Matrix
K = rk.K
PI = math.pi
# covers-local frame (pivot UE 367,317,72). Mattress: x -1.105..1.125, y +-0.895, top z -0.015
MX0, MX1, YE, MT = -1.105, 1.125, 0.895, -0.015

def samples(a, b, regions):
    """regions: list of (lo, hi, step); default step = last region with lo=None."""
    out = [a]; x = a
    default = [r for r in regions if r[0] is None][0][2]
    while x < b - 1e-6:
        st = default
        for lo, hi, s in regions:
            if lo is not None and lo - 1e-6 <= x <= hi: st = s
        x = min(b, x + st)
        if b - x < st * 0.35: x = b
        out.append(x)
    return out

def arc(d, R):
    """outer offset and z drop for arc length d past the fold start."""
    if d <= 0: return 0.0, 0.0
    if d < R * PI / 2: return R * math.sin(d / R), R * (1 - math.cos(d / R))
    return R, R + (d - R * PI / 2)

def drape(s, t, zt, yc, xc, R, foot=True, fold_amp=0.012, lam=0.5, seed=0.0):
    """Map flat cloth coords (s along X, t along Y) to a draped surface over the mattress."""
    dy = abs(t) - yc; dx = (xc - s) if foot else -1
    sg = 1 if t >= 0 else -1
    if dx > 0 and dy > 0:
        m = max(dx, dy); q = (dy - dx) / m
        out, dz = arc(m, R); phi = PI / 4 * (1 + q)
        fin = 0.22 * max(0.0, m - R * PI / 2) * (1 - abs(q)) ** 2
        out += fin
        x = xc - out * math.cos(phi); y = sg * (yc + out * math.sin(phi)); z = zt - dz
        depth = max(0.0, m - R * PI / 2)
    elif dy > 0:
        out, dz = arc(dy, R); x = s; y = sg * (yc + out); z = zt - dz; depth = max(0.0, dy - R * PI / 2)
        f = fold_amp * min(1, depth / 0.12) ** 1.3 * (0.5 + 0.5 * math.sin(2 * PI * s / lam + seed + sg))
        y += sg * f
    elif dx > 0:
        out, dz = arc(dx, R); x = xc - out; y = t; z = zt - dz; depth = max(0.0, dx - R * PI / 2)
        f = fold_amp * min(1, depth / 0.12) ** 1.3 * (0.5 + 0.5 * math.sin(2 * PI * t / lam + seed))
        x -= f
    else:
        x, y, z = s, t, zt
    return Vector((x, y, z))

def sheet_obj(name, S, T, fn, mat, thick):
    bm = bmesh.new(); G = [[bm.verts.new(fn(s, t)) for t in T] for s in S]
    for i in range(len(S) - 1):
        for j in range(len(T) - 1):
            bm.faces.new((G[i][j], G[i + 1][j], G[i + 1][j + 1], G[i][j + 1]))
    o = rk.from_bm(bm, name, mat)
    rk.mod(o, 'SOLIDIFY', thickness=thick, offset=-1, use_even_offset=True, use_quality_normals=True)
    rk.apply(o); rk.smooth(o, False); return o

parts = []
# ---------- bedspread ----------
th = 0.03; ZT = 0.02; R = 0.045
yc = YE + 0.006 + th - R; xc = MX0 - 0.006 - th + R
hem = -0.24   # review P3-13: 4.5 cm longer drop hides the white mattress band above the frame
dmax = R * PI / 2 + (ZT - R - hem) + R  # arc + straight drop
dmax = R * PI / 2 + ((ZT - R) - hem)
XH = 0.785
S = samples(xc - dmax, XH, [(xc - R * PI / 2 - 0.004, xc + 0.004, 0.012), (xc - dmax, xc - R * PI / 2, 0.045), (None, None, 0.075)])
T = samples(-(yc + dmax), yc + dmax, [(-(yc + R * PI / 2) - 0.004, -yc + 0.004, 0.012), (yc - 0.004, yc + R * PI / 2 + 0.004, 0.012),
                                      (-(yc + dmax), -(yc + R * PI / 2), 0.045), (yc + R * PI / 2, yc + dmax, 0.045), (None, None, 0.075)])
def spread_fn(s, t):
    p = drape(s, t, ZT, yc, xc, R, True, 0.024, 0.5, 0.7)
    # soft quilted body: gentle low-frequency waviness on top, sag at the head edge
    p.z += 0.003 * rk.nz((s * 3, t * 3, 0.3))
    if s > XH - 0.06: p.z -= 0.008 * ((s - (XH - 0.06)) / 0.06) ** 2
    return p
spread = sheet_obj('spread', S, T, spread_fn, 'fabric_bedspread', th)
parts.append(spread)
# ---------- folded-back top sheet (on spread 0.38..0.785, then down onto the mattress to the head) ----------
th2 = 0.009; Z_on = ZT + 0.004 + th2; Z_off = MT + 0.003 + th2
def zt_sheet(s):
    a, b = XH - 0.025, XH + 0.045
    if s <= a: return Z_on
    if s >= b: return Z_off
    k = (s - a) / (b - a); k = 0.5 - 0.5 * math.cos(PI * k); return Z_on + (Z_off - Z_on) * k
def yc_sheet(s):
    on = yc + 0.004 + th2; off = YE + 0.004 + th2 - R
    a, b = XH - 0.025, XH + 0.045
    k = min(1, max(0, (s - a) / (b - a))); return on + (off - on) * k
hem2 = -0.11
d2 = R * PI / 2 + (Z_on - R - hem2)
S2 = samples(0.38, 1.085, [(XH - 0.04, XH + 0.06, 0.016), (None, None, 0.07)])
T2 = samples(-(yc + d2), yc + d2, [(-(yc + R * PI / 2) - 0.01, -yc + 0.02, 0.014), (yc - 0.02, yc + R * PI / 2 + 0.01, 0.014), (None, None, 0.075)])
def sheet_fn(s, t):
    ycs = yc_sheet(s); zt = zt_sheet(s)
    # keep the hem at a constant height
    dd = R * PI / 2 + (zt - R - hem2)
    tt = t * (ycs + dd) / T2[-1]
    p = drape(s, tt, zt, ycs, -9, R, False, 0.01, 0.45, 2.0)
    p.z += 0.002 * rk.nz((s * 5, t * 5, 1.7))
    return p
sheet = sheet_obj('sheet', S2, T2, sheet_fn, 'linen_white', th2)
parts.append(sheet)
# soft rolled fold where the sheet turns back over the spread
pts = []
for t in samples(-(yc + d2 - 0.005), yc + d2 - 0.005, [(None, None, 0.03)]):
    p = sheet_fn(0.38, t); n = Vector((0, 0, 1)) if abs(t) < yc else Vector((0, 1 if t > 0 else -1, 0))
    if abs(t) - yc_sheet(0.38) > 0 and abs(t) - yc_sheet(0.38) < R * PI / 2:
        a = (abs(t) - yc_sheet(0.38)) / R; n = Vector((0, math.sin(a) * (1 if t > 0 else -1), math.cos(a)))
    pts.append(tuple(p - n * th2 * 0.5 + Vector((0.004, 0, 0))))
roll = rk.tube('roll', pts, th2 * 0.75, 'linen_white', cyclic=False, bevel_res=1)
parts.append(roll)
# ---------- throw across the foot ----------
th3 = 0.026; Z3 = ZT + 0.003 + th3; R3 = R + 0.02; yc3 = yc + 0.003 + th3 - 0.02
hem3 = -0.07
d3 = R3 * PI / 2 + (Z3 - R3 - hem3)
S3 = samples(-0.885, -0.395, [(None, None, 0.06)])
T3 = samples(-(yc3 + d3), yc3 + d3, [(-(yc3 + R3 * PI / 2) - 0.004, -yc3 + 0.004, 0.014), (yc3 - 0.004, yc3 + R3 * PI / 2 + 0.004, 0.014), (None, None, 0.07)])
def throw_fn(s, t):
    sk = 0.03 * math.sin(PI * (t + 1) / 2.2)  # slight diagonal lay
    p = drape(s + sk, t, Z3, yc3, -9, R3, False, 0.01, 0.4, 0.3)
    # rounded, puffy throw edges
    e = min(s + 0.885, -0.395 - s); p.z -= 0.012 * max(0, 1 - e / 0.05) ** 2
    p.z += 0.004 * rk.nz((s * 4, t * 4, 3.1))
    return p
throw = sheet_obj('throw', S3, T3, throw_fn, 'towel_teal', th3)
parts.append(throw)
# ---------- pillows ----------
def pillow(name, cx, cy, L=0.80, D=0.50, H=0.18, nu=22, nv=14, lean=-11, seed=0.0):
    bm = bmesh.new(); top = []; bot = []
    for j in range(nv + 1):
        rt, rb = [], []
        v = -1 + 2 * j / nv
        for i in range(nu + 1):
            u = -1 + 2 * i / nu
            # pinched corners: edges bow inward between the corners
            x = v * D / 2 * (1 - 0.06 * (1 - u * u)); y = u * L / 2 * (1 - 0.05 * (1 - v * v))
            h = H / 2 * max(0, 1 - abs(u) ** 3) ** 0.42 * max(0, 1 - abs(v) ** 3) ** 0.42
            h *= 1 + 0.06 * rk.nz((u * 1.5 + seed, v * 1.5, 0))
            on_edge = i in (0, nu) or j in (0, nv)
            rt.append(bm.verts.new((x, y, h))); rb.append(rt[-1] if on_edge else bm.verts.new((x, y, -h)))
        top.append(rt); bot.append(rb)
    for j in range(nv):
        for i in range(nu):
            bm.faces.new((top[j][i], top[j + 1][i], top[j + 1][i + 1], top[j][i + 1]))
            bm.faces.new((bot[j][i], bot[j][i + 1], bot[j + 1][i + 1], bot[j + 1][i]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    o = rk.from_bm(bm, name, 'linen_white')
    # seam flange: thin rim via slight inflate is enough; flatten bottom where it rests
    rk.xform(o, rot=(0, math.radians(lean), 0))
    rk.xform(o, loc=(cx, cy, 0))
    zmin = min(v.co.z for v in o.data.vertices); floor = Z_off
    for v in o.data.vertices:
        v.co.z += floor - zmin + 0.022
        if v.co.z < floor: v.co.z = floor + (v.co.z - floor) * 0.15
    rk.smooth(o, False); return o
parts.append(pillow('pillowA', 0.795, 0.44, seed=0.0))
parts.append(pillow('pillowB', 0.805, -0.44, seed=3.0, lean=-9))
for p in parts: rk.uv_auto(p)
o = rk.join(parts, 'SM_Room_Bed_CleanCovers')
rk.finish('Room_Bed_CleanCovers', o)
