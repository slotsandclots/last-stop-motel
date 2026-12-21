import sys; sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk; rk.reset()
import bpy, math
from mathutils import Vector
K = rk.K
parts = []
# top slab with soft chunky edge
top = rk.box('top', (0.77, 0.85, 0.042), (0, 0, 0.379), 'wood_walnut', bevel=0.012, segs=3)
parts.append(rk.hard(top))
# carcass
car = rk.box('carcass', (0.66, 0.78, 0.60), (0.005, 0, 0.06), 'wood_walnut', bevel=0.009, segs=3)
parts.append(rk.hard(car))
# recessed apron / plinth
ap = rk.box('apron', (0.60, 0.72, 0.04), (0.01, 0, -0.255), 'wood_walnut', bevel=0.006, segs=2)
parts.append(rk.hard(ap))
# drawer fronts (face -X), slightly proud, chunky bevel
for i, (z0, z1) in enumerate([(-0.225, 0.055), (0.075, 0.345)]):
    d = rk.box(f'drawer{i}', (0.022, 0.73, z1 - z0), (-0.333, 0, (z0 + z1) / 2), 'wood_walnut', bevel=0.008, segs=3)
    parts.append(rk.hard(d))
    zc = (z0 + z1) / 2 + 0.02
    # brass bar pull: bar + 2 posts
    bar = rk.cyl(f'bar{i}', 0.009, 0.20, (-0.372, 0, zc), 'metal_brass', seg=16, axis='Y', bevel=0.003, segs=2)
    parts.append(rk.hard(bar))
    for y in (-0.08, 0.08):
        p = rk.cyl(f'post{i}{y}', 0.0075, 0.03, (-0.357, y, zc), 'metal_brass', seg=12, axis='X', bevel=0.002, segs=1)
        parts.append(rk.hard(p))
    # brass backplate
    bp = rk.box(f'plate{i}', (0.004, 0.24, 0.05), (-0.346, 0, zc), 'metal_brass', bevel=0.0018, segs=2)
    parts.append(rk.hard(bp))
# splayed tapered legs with brass shoes
for sx in (-1, 1):
    for sy in (-1, 1):
        L = rk.cyl('leg', 0.024, 0.115, (0, 0, 0), 'wood_walnut', seg=16, r2=0.017, bevel=0, caps=True)
        # cone: radius1 bottom=0.024? create_cone radius1 is at -depth/2 -> flip so wide at top
        rk.xform(L, rot=(math.pi, 0, 0))
        rk.xform(L, rot=(-sy * math.radians(7), sx * math.radians(7), 0))
        rk.xform(L, loc=(sx * 0.27, sy * 0.32, -0.30))
        rk.add_bevel(L, 0.003, 2)
        parts.append(rk.hard(L))
        s = rk.cyl('shoe', 0.0175, 0.025, (0, 0, 0), 'metal_brass', seg=16, r2=0.0165, bevel=0.002, segs=1)
        rk.xform(s, loc=(0, 0, -0.045))
        rk.xform(s, rot=(-sy * math.radians(7), sx * math.radians(7), 0))
        rk.xform(s, loc=(sx * 0.27, sy * 0.32, -0.30))
        parts.append(rk.hard(s))
# review P3-12: the spec boxes of the nightstand and headboard overlap 2.7 cm in Y (213-215.5), the mesh sat 2.1 cm
# into the headboard. Narrow 3 cm on the UE +Y side (Blender -Y) inside the existing box; pivot and fit box unchanged.
NA = (0.85 - 0.03) / 0.85; NB = 0.425 * (1 - NA)
for p in parts:
    for v in p.data.vertices: v.co.y = NA * v.co.y + NB
for p in parts: rk.uv_auto(p)
o = rk.join(parts, 'SM_Room_Nightstand')
rk.finish('Room_Nightstand', o)
