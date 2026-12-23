import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy, bmesh; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector, Matrix
SLOT='Room_Cloth'
# Built flat (thin axis = local z), then rotated so the thin axis is +X (surface normal). Fold on top (+Z after rotation).
p = pk.Part('cloth')
bm = p.bm
bmesh.ops.create_cube(bm, size=1.0)
def cuts(axis, n):
    for i in range(1, n):
        co = Vector((0, 0, 0)); co[axis] = -.5 + i/n; no = Vector((0, 0, 0)); no[axis] = 1
        bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=co, plane_no=no)
cuts(0, 7); cuts(1, 7); cuts(2, 2)
T, A, B = .021, .232, .205      # thickness, width (-> Y), height (-> Z)
for v in bm.verts:
    u, w, h = v.co.x, v.co.y, v.co.z          # u: width, w: height (fold at w=+.5), h: thickness
    x, y, z = u*A, w*B, h*T
    if abs(h) < 1e-4 and w < .499:            # seam between the two layers on the open sides
        if abs(u) > .499: x -= math.copysign(.006, u)
        if w < -.499: y += .006
    if h < -.499 and w < -.499: y += .011     # back layer edge sits higher: layers never line up
    if h < -.499 and abs(u) > .499: x -= math.copysign(.006, u)*(1 - w)
    if w > .499:                              # rounded fold roll
        y += .003
    # gentle wrinkle so it is not a perfect slab
    z += .0018*math.sin(9*u + 4*w)*(1 if h > 0 else .4) + .007*(1 - (2*u)**2)
    v.co = Vector((x, y, z))
for f in bm.faces: f.material_index = p.m('towel_teal')
# little sewn-in tag at an open corner
tg = p.bm
fs = p.box((-.012, -.004, -.0004), (.012, .028, .0004), 'paper_white')
p.transform(fs, Matrix.Translation((A/2 - .02, -B/2 - .012, -T/2 + .001)) @ Matrix.Rotation(math.radians(-12), 4, 'Z'))
# rotate: thin axis z -> x ; width u -> y ; height w -> z
R = Matrix(((0, 0, 1, 0), (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))
p.transform(list(bm.faces), Matrix.Translation((-.0105, -.01, 0)) @ R)
o = p.build(subsurf=1, weighted=False)
o = pk.finalize([o], 'SM_'+SLOT)
pk.ship(o, SLOT)
