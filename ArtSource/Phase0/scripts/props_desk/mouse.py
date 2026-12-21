import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy, bmesh; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree
SLOT='Lobby_Desk_Mouse'
ZC = -.015; ZP = ZC + .006       # counter, pad top
# ---- pad: fabric top, rubber base
pd = pk.Part('pad')
fs = pd.prism(pk.rrect(.18, .22, .016, 5), ZC, ZP, 'rubber_dark')
pd.bm.normal_update()
for f in fs:
    if f.normal.z > .5: f.material_index = pd.m('fabric_bedspread')
pdo = pd.build(bevel=.0018, segs=2, angle=35)
# ---- mouse body: points to -X (staff at +X)
mb = pk.Part('mouse')
nx, ny = 6, 4
r = bmesh.ops.create_grid(mb.bm, x_segments=nx, y_segments=ny, size=.5)
top = r['verts']
def prof(x):  # top height along x (-1 front .. +1 rear)
    return .0105 + .0215*math.exp(-((x-.25)/.95)**2)
for v in top:
    x, y = v.co.x*2, v.co.y*2
    w = .029*(0.86 + .14*(x+1)/2)          # slightly wider at the rear
    v.co = Vector((x*.05, y*w, ZP + prof(x)*(1 - .28*y*y)))
ext = bmesh.ops.extrude_face_region(mb.bm, geom=list(mb.bm.faces))
nv = [e for e in ext['geom'] if isinstance(e, bmesh.types.BMVert)]
for v in nv: v.co.z = ZP
bmesh.ops.recalc_face_normals(mb.bm, faces=mb.bm.faces)
for f in mb.bm.faces: f.material_index = mb.m('plastic_beige')
cr = mb.bm.edges.layers.float.new('crease_edge')
for e in mb.bm.edges:
    if all(abs(v.co.z - ZP) < 1e-6 for v in e.verts): e[cr] = .75
mbo = mb.build(subsurf=2, weighted=False)
# ---- button seams found by ray-casting the smoothed body
dg = bpy.context.evaluated_depsgraph_get()
bvh = BVHTree.FromObject(mbo, dg)
def surf(x, y):
    hit = bvh.ray_cast(Vector((x, y, .1)), Vector((0, 0, -1)))
    return hit[0].z if hit[0] else ZP
sm = pk.Part('seams')
xs = -.012
line1 = [(xs + .002*math.sin(t*math.pi), -.025 + .05*t) for t in [i/16 for i in range(17)]]
sm.tube([(x, y, surf(x, y) - .0004) for x, y in line1], .0009, 'plastic_black', segs=6)
line2 = [(-.049 + (xs+.049)*t, 0) for t in [i/12 for i in range(13)]]
sm.tube([(x, y, surf(x, y) - .0004) for x, y in line2], .0009, 'plastic_black', segs=6)
# cable out of the nose, over the pad edge, down onto the counter
cpts = [(-.049, 0, ZP+.006), (-.058, .001, ZP+.0038), (-.068, .006, ZP+.0034), (-.080, .010, ZP+.0034), (-.089, .006, ZP+.0030),
        (-.096, -.002, ZC+.0034), (-.106, -.010, ZC+.0034), (-.118, -.012, ZC+.0034), (-.128, -.006, ZC+.0034)]
sm.tube(cpts, .0032, 'plastic_beige', segs=8)
smo = sm.build(weighted=False)
o = pk.finalize([pdo, mbo, smo], 'SM_'+SLOT)
pk.ship(o, SLOT)
