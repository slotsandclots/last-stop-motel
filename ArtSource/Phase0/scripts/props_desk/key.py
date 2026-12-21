import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector
SLOT='Lobby_Desk_Key'
Z0=-.015
xc, w, y0, y1, ym = -.025, .09, -.062, .068, .0
# --- diamond fob, 1 cm thick, keytag_101 planar map from top
f = pk.Part('fob')
dia = pk.round_poly([(xc, y0), (xc+w/2, ym), (xc, y1), (xc-w/2, ym)], .009, 5)
fs = f.prism(dia, Z0, Z0+.010, 'keytag_101')
# texture: diamond tips at ~0.05/0.95, eyelet at top (V+), '101' along U -> V = +Y (eyelet tip), U = +X
f.uv_planar(fs, (xc-w/2 - .05*w/.9, y0 - .05*(y1-y0)/.9, 0), (1,0,0), (0,1,0), w/.9, (y1-y0)/.9)
fo = f.build(bevel=.0028, segs=3, angle=35)
E = (xc, .046)
cut = pk.Part('cut'); cut.prism(pk.circle(.0042, 20, *E), Z0-.01, Z0+.02, 'keytag_101'); co = cut.build(smooth=False, weighted=False)
pk.boolean(fo, co)
# --- brass grommet in the hole
g = pk.Part('grommet')
prof = [(.0036,Z0-.0004),(.0072,Z0-.0004),(.0074,Z0+.0008),(.0047,Z0+.0012),(.0047,Z0+.0098),(.0074,Z0+.0102),(.0072,Z0+.0114),(.0036,Z0+.0114),(.0036,Z0-.0004)]
g.lathe(prof, 'metal_brass', segs=20, center=(E[0],E[1],0), cap_bottom=False, cap_top=False); pk.weld(g)
go = g.build(weighted=False)
# --- split ring standing through the eyelet, looping round the tip
rg = pk.Part('ring'); R=.0085; C=Vector((E[0], E[1]+R, Z0+.0083))
rg.tube([C+Vector((0, -R*math.cos(a*math.tau/28), R*math.sin(a*math.tau/28))) for a in range(28)], .0013, 'metal_chrome', segs=6, closed=True)
ro = rg.build(weighted=False)
# --- brass key lying flat, bow hole on the ring
KS = 1.12; d = Vector((math.cos(math.radians(34)), math.sin(math.radians(34)))); nrm = Vector((-d.y, d.x))
H = Vector((E[0], E[1]+2*R)); B = H + d*.0085*KS
def kp(s, t): p = B + (d*s + nrm*t)*KS; return (p.x, p.y)
k = pk.Part('key')
outer = [kp(.0155*math.cos(a*math.tau/24), .0155*math.sin(a*math.tau/24)) for a in range(24)]
inner = [kp(-.0085+.0038*math.cos(a*math.tau/24), .0038*math.sin(a*math.tau/24)) for a in range(24)]
pk.add_annulus(k, outer, inner, Z0+.0032, 'metal_brass')
blade = [(.010,-.0062),(.0185,-.0062),(.0185,-.0048),(.074,-.0048),(.0815,.0004),(.0795,.0028),(.0765,.0048),(.0725,.0018),(.0685,.0048),(.064,.0020),(.0600,.0048),(.0560,.0012),(.0520,.0048),(.0480,.0022),(.0440,.0048),(.0400,.0015),(.0360,.0048),(.0185,.0048),(.0185,.0062),(.010,.0062)]
pk.add_face2d(k, [kp(s,t) for s,t in blade], Z0+.0026, 'metal_brass')
ko = k.build(bevel=.0007, segs=2, angle=35, solidify=.0026)
o = pk.finalize([fo, go, ro, ko], 'SM_'+SLOT)
# ---- review P1-2: rest the key on the open register page (the fit box assumed a 3 cm book; the pages
# under the key sit at UE Z ~108.2-108.9). Ray-cast against the shipped register, drop the whole key so the
# fob rests on the page, then tilt the blade about its bow until the tip touches too.
from mathutils.bvhtree import BVHTree
bpy.ops.import_scene.fbx(filepath=K.ROOT + '/props/Lobby_Desk_Register/SM_Lobby_Desk_Register.fbx')
reg = [r for r in bpy.context.scene.objects if r.type == 'MESH' and r is not o][0]
kp_, rp_ = K.SPEC[SLOT]['pivot'], K.SPEC['Lobby_Desk_Register']['pivot']
reg.location = Vector(K.ue_to_bl([rp_[i] - kp_[i] for i in range(3)])); bpy.context.view_layer.update()
dg = bpy.context.evaluated_depsgraph_get(); me = reg.evaluated_get(dg).to_mesh()
bvh = BVHTree.FromPolygons([reg.matrix_world @ v.co for v in me.vertices], [p.vertices[:] for p in me.polygons])
def gap(p):
    h = bvh.ray_cast(Vector((p.x, p.y, p.z + .0005)), Vector((0, 0, -1)), .1)
    return None if h[0] is None else h[3] - .0005
mats = [m.name for m in o.data.materials]; brass = mats.index('metal_brass')
vidx_key = set()
for poly in o.data.polygons:
    if poly.material_index == brass and (Vector(poly.center[:2]) - Vector(E)).length > .011: vidx_key.update(poly.vertices)
fob_low = [v.co for v in o.data.vertices if v.index not in vidx_key and v.co.z < Z0 + .0015]  # fob + split ring underside
drop = min(g for g in (gap(p) for p in fob_low) if g is not None)
for v in o.data.vertices: v.co.z -= drop
kv = [o.data.vertices[i] for i in vidx_key]
s_of = lambda c: (Vector(c[:2]) - B).dot(d)
tip = max(kv, key=lambda v: s_of(v.co)); s_tip = s_of(tip.co)
low_tip = min((v for v in kv if s_of(v.co) > s_tip - .004), key=lambda v: v.co.z)
tg = gap(low_tip.co) or 0.0
for v in kv:
    sv = max(0.0, s_of(v.co)); v.co.z -= tg * sv / s_tip
o.data.update()
bpy.data.objects.remove(reg)
print(f'[key] dropped {drop*100:.2f} cm, blade tip lowered {tg*100:.2f} cm; fob bottom UE Z {kp_[2] + (Z0 - drop)*100:.2f}')
pk.ship(o, SLOT)
