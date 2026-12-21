import sys; sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk; rk.reset()
import bpy, math
from mathutils import Vector
K = rk.K
# ---------------- base ----------------
parts = []
foot = rk.lathe('foot', [(0, -0.03), (0.125, -0.03), (0.134, -0.027), (0.137, -0.02), (0.137, -0.012), (0.132, -0.006),
                          (0.115, 0.0), (0.085, 0.008), (0.062, 0.016), (0.055, 0.022), (0.0, 0.022)], seg=48, mat='metal_brass')
rk.smooth(foot, True, 40); rk.apply(foot); parts.append(foot)
body_prof = [(0.0, 0.02), (0.05, 0.02), (0.056, 0.026), (0.052, 0.034), (0.06, 0.05), (0.076, 0.08), (0.086, 0.115), (0.087, 0.135),
             (0.084, 0.15), (0.088, 0.156), (0.088, 0.166), (0.083, 0.172), (0.078, 0.195), (0.066, 0.232), (0.05, 0.262),
             (0.038, 0.282), (0.034, 0.296), (0.036, 0.304), (0.0, 0.304)]
body = rk.lathe('body', body_prof, seg=32, mat='ceramic_white')
rk.smooth(body, False, 50); rk.apply(body); parts.append(body)
neck = rk.lathe('neck', [(0, 0.30), (0.04, 0.30), (0.043, 0.306), (0.04, 0.314), (0.016, 0.322), (0.012, 0.33),
                          (0.011, 0.41), (0.016, 0.415), (0.021, 0.422), (0.021, 0.462), (0.018, 0.47), (0, 0.47)], seg=24, mat='metal_brass')
rk.smooth(neck, True, 40); rk.apply(neck); parts.append(neck)
knob = rk.cyl('knob', 0.007, 0.026, (0, -0.03, 0.442), 'metal_brass', seg=12, axis='Y', bevel=0.002, segs=1)
parts.append(rk.hard(knob))
for p in parts: rk.uv_auto(p)
o = rk.join(parts, 'SM_Room_Lamp_Base')
rk.finish('Room_Lamp_Base', o)
base_obj = o
# ---------------- shade ----------------
bpy.ops.wm.read_factory_settings(use_empty=True)
import importlib
parts = []
prof = []
H = 0.32; rb, rt = 0.205, 0.172
# rolled bead at bottom, straight tapered wall, bead at top
for i in range(5):
    a = math.pi * i / 4
    prof.append((rb + 0.006 * math.sin(a) - 0.001, -H / 2 + 0.006 - 0.006 * math.cos(a)))
for i in range(1, 2):
    t = i / 2; prof.append((rb + (rt - rb) * t, -H / 2 + 0.012 + (H - 0.024) * t))
for i in range(5):
    a = math.pi * i / 4
    prof.append((rt + 0.006 * math.sin(a) - 0.001, H / 2 - 0.012 + 0.006 - 0.006 * math.cos(a)))
sh = rk.lathe('shade', prof, seg=40, mat='lampshade_fabric')
rk.mod(sh, 'SOLIDIFY', thickness=0.004, offset=-1)
rk.apply(sh); rk.smooth(sh, False)
# uno-fitter spider: top ring, 3 spokes down to a washer over the socket (socket top at Z126 = shade-local -0.05)
ring = rk.lathe('ring', [(rt - 0.006 + 0.003 * math.cos(a), H / 2 - 0.016 + 0.003 * math.sin(a)) for a in [2 * math.pi * k / 8 for k in range(9)]], seg=40, mat='metal_brass')
rk.smooth(ring, False); parts.append(ring)
wash = rk.lathe('washer', [(0.006, -0.052), (0.026, -0.052), (0.028, -0.047), (0.026, -0.042), (0.006, -0.042), (0.006, -0.052)], seg=24, mat='metal_brass')
rk.smooth(wash, False, 40); parts.append(wash)
import bmesh
for k in range(3):
    a = 2 * math.pi * k / 3 + 0.3
    p0 = Vector((0.024 * math.cos(a), 0.024 * math.sin(a), -0.046)); p1 = Vector(((rt - 0.01) * math.cos(a), (rt - 0.01) * math.sin(a), H / 2 - 0.016))
    d = p1 - p0; L = d.length
    sp = rk.cyl(f'spoke{k}', 0.0025, L, (0, 0, 0), 'metal_brass', seg=8, bevel=0)
    q = Vector((0, 0, 1)).rotation_difference(d.normalized())
    sp.data.transform(q.to_matrix().to_4x4()); rk.xform(sp, loc=(p0 + p1) / 2); rk.smooth(sp, False); parts.append(sp)
parts.insert(0, sh)
for p in parts: rk.uv_auto(p)
o = rk.join(parts, 'SM_Room_Lamp_Shade')
rk.finish('Room_Lamp_Shade', o)
