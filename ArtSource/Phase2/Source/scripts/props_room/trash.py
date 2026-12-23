import sys; sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk; rk.reset()
import bpy, bmesh, math
from mathutils import Vector
K = rk.K
PI = math.pi
# ================= bin (pivot Z27): outer r 0.24, rim r 0.255, z -0.255..0.29, floor z -0.27
prof = [(0.0, -0.268), (0.17, -0.268), (0.192, -0.266), (0.204, -0.258), (0.207, -0.247), (0.202, -0.236), (0.204, -0.226),
        (0.209, -0.20), (0.2144, -0.120), (0.2198, -0.040), (0.2252, 0.040), (0.2306, 0.120), (0.236, 0.20), (0.238, 0.222), (0.247, 0.232), (0.255, 0.245), (0.258, 0.262), (0.252, 0.277),
        (0.241, 0.284), (0.231, 0.281), (0.227, 0.268), (0.225, 0.252), (0.197, -0.232), (0.185, -0.240), (0.0, -0.240)]
seg = 64
b = rk.lathe('bin', prof, seg=seg, mat='plastic_beige')
# vertical ribs on the outer wall
for v in b.data.vertices:
    x, y, z = v.co; r = math.hypot(x, y)
    if r < 1e-6: continue
    rw = 0.209 + (0.236 - 0.209) * (z + 0.20) / 0.40  # outer wall radius at z
    if -0.21 < z < 0.21 and abs(r - rw) < 0.004:
        th = math.atan2(y, x); f = max(0, math.cos(16 * th)) ** 2
        k = 1 + 0.032 * f * (1 if abs(z) < 0.19 else 0.4)
        v.co.x *= k; v.co.y *= k
rk.smooth(b, True, 55); rk.apply(b); rk.uv_auto(b); b.name = 'SM_Room_TrashBin'; b.data.name = b.name
rk.finish('Room_TrashBin', b, preview=False)
# ================= liner (pivot Z0): body r .205 Z .13-.59; top r .22 Z .55-.69
bpy.ops.wm.read_factory_settings(use_empty=True)
parts = []
bp = [(0.0, 0.095), (0.12, 0.098), (0.170, 0.11), (0.192, 0.14), (0.196, 0.19), (0.201, 0.26), (0.207, 0.33),
      (0.213, 0.41), (0.218, 0.48), (0.221, 0.53), (0.224, 0.553), (0.229, 0.564), (0.240, 0.570), (0.252, 0.567), (0.260, 0.556),
      (0.263, 0.540), (0.262, 0.522)]
bag = rk.lathe('bag', bp, seg=36, mat='plastic_black')
for v in bag.data.vertices:
    x, y, z = v.co; r = math.hypot(x, y)
    if r < 1e-6: continue
    th = math.atan2(y, x)
    n = rk.nz((math.cos(th) * 2.5, math.sin(th) * 2.5, z * 6))
    crease = (1 - abs(rk.nz((math.cos(th) * 4, math.sin(th) * 4, z * 1.5 + 3)))) ** 4
    if r > 0.2 and z > 0.52:   # outside fold-over: floppy hem with 4 soft sags hanging over the rim (review P2-4)
        dr = 0.004 * n + 0.004 * max(0.0, math.cos(4 * th + 0.7)) ** 2
        w = min(1.0, max(0.0, (0.566 - z) / 0.04))
        sag = 0.075 * max(0.0, math.cos(4 * th + 0.7)) ** 2 * (0.75 + 0.25 * rk.nz((math.cos(th) * 2, math.sin(th) * 2, 4.0)))
        v.co.z -= w * (sag + 0.008) - 0.012 * w * rk.nz((math.cos(th) * 3, math.sin(th) * 3, 7.0))
    elif z > 0.1:
        lump = rk.nz((math.cos(th) * 1.6, math.sin(th) * 1.6, z * 4 + 11))
        dr = -0.009 * crease - 0.012 * (lump + 1) * 0.5 - 0.003 * (n + 1)
    else:
        dr = 0.0
    k = (r + dr) / r; v.co.x *= k; v.co.y *= k
rk.mod(bag, 'SOLIDIFY', thickness=0.002, offset=-1); rk.apply(bag); rk.smooth(bag, False)
parts.append(bag)
# rubbish surface sunk inside the open bag mouth (the old flat disc at the rim read as a lid)
bm = bmesh.new(); bmesh.ops.create_circle(bm, cap_ends=True, segments=32, radius=0.215)
bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=3, use_grid_fill=True)
top = rk.from_bm(bm, 'fill', 'plastic_black')
for v in top.data.vertices:
    r = math.hypot(v.co.x, v.co.y); v.co.z = 0.495 + 0.02 * (1 - (r / 0.215) ** 2) + 0.012 * rk.nz((v.co.x * 12, v.co.y * 12, 1))
rk.smooth(top, False); parts.append(top)
# crumpled paper wads: subdivided, ridged creases, smooth shaded (no faceted icospheres)
def wad(name, c, r, seed, squash=0.85):
    bm = bmesh.new(); bmesh.ops.create_icosphere(bm, subdivisions=3, radius=1.0)
    for v in bm.verts:
        d = v.co.normalized(); q = d * 1.7 + Vector((seed, seed * 1.3, 0.5))
        ridge = (1 - abs(rk.nz(d * 3.2 + Vector((0, seed, 3))))) ** 3
        k = 1 + 0.22 * rk.nz(q) + 0.16 * ridge - 0.10 * (1 - abs(rk.nz(d * 6.5 + Vector((seed, 0, 5))))) ** 4
        v.co = d * r * k; v.co.z *= squash
    o = rk.from_bm(bm, name, 'paper_white'); rk.xform(o, rot=(seed, seed * 0.7, seed * 1.3)); rk.xform(o, loc=c)
    rk.smooth(o, False); return o
wads = [((0.03, 0.02, 0.585), 0.068, 0.3), ((-0.105, -0.07, 0.565), 0.058, 1.1), ((0.115, -0.085, 0.56), 0.05, 2.3),
        ((-0.08, 0.115, 0.56), 0.055, 3.7), ((0.12, 0.10, 0.565), 0.045, 4.4), ((-0.02, -0.03, 0.655), 0.045, 6.5),
        ((0.06, -0.15, 0.545), 0.036, 7.9), ((-0.15, 0.04, 0.6), 0.04, 9.2)]
for i, (c, r, sd) in enumerate(wads): parts.append(wad(f'wad{i}', c, r, sd))
# paper cup lying on the heap (cream paper body, rust band), open mouth toward the room
cup = rk.lathe('cup', [(0.0, 0.0), (0.026, 0.0), (0.028, 0.004), (0.040, 0.10), (0.042, 0.104), (0.040, 0.106), (0.038, 0.10), (0.025, 0.008), (0.0, 0.008)], seg=24, mat='paper_white')
band_ = rk.lathe('cupband', [(0.0338, 0.045), (0.0362, 0.045), (0.0382, 0.075), (0.0358, 0.075)], seg=24, mat='plastic_red')
for o_ in (cup, band_):
    rk.xform(o_, loc=(0, 0, -0.05)); rk.xform(o_, rot=(math.radians(78), 0, math.radians(-35))); rk.xform(o_, loc=(0.06, 0.09, 0.64))
    rk.smooth(o_, False)
parts += [cup, band_]
# crumpled tissue on top
bm = bmesh.new(); bmesh.ops.create_grid(bm, x_segments=10, y_segments=10, size=0.075)
tis = rk.from_bm(bm, 'tissue', 'paper_white')
for v in tis.data.vertices:
    x, y = v.co.x, v.co.y; rr = math.hypot(x, y)
    v.co.z = 0.03 * (1 - (rr / 0.11) ** 2) + 0.018 * rk.nz((x * 30, y * 30, 2.0)) + 0.008 * rk.nz((x * 70, y * 70, 4.0))
    v.co.x *= 1 - 0.25 * (rr / 0.11); v.co.y *= 1 - 0.25 * (rr / 0.11)
rk.mod(tis, 'SOLIDIFY', thickness=0.002, offset=0); rk.apply(tis)
rk.xform(tis, rot=(0.25, -0.15, 0.6)); rk.xform(tis, loc=(-0.07, -0.01, 0.645)); rk.smooth(tis, False); parts.append(tis)
for p in parts: rk.uv_auto(p)
o = rk.join(parts, 'SM_Room_TrashLiner')
rk.finish('Room_TrashLiner', o)
