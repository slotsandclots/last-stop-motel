import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy, bmesh; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector, Matrix
SLOT='Room_TowelStack'
# fold side faces the room (-Y); open edges toward the wall (+Y). Box local X +-.285, Y +-.195, Z +-.205
def towel(name, mat, X, Y, H, z0, dx, dy, rz, dome):
    p = pk.Part(name)
    r = bmesh.ops.create_cube(p.bm, size=1.0)
    bm = p.bm
    def cuts(axis, n):
        for i in range(1, n):
            t = -.5 + i/n
            co = Vector((0, 0, 0)); co[axis] = t; no = Vector((0, 0, 0)); no[axis] = 1
            bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=co, plane_no=no)
    cuts(0, 8); cuts(1, 6); cuts(2, 6)
    for v in bm.verts:
        u, w, h = v.co.x, v.co.y, v.co.z + .5       # u,w in -.5..5 ; h 0..1
        x, y = u*X, w*Y
        z = z0 + h*H
        on_fold = w < -.499
        # layer grooves at 1/3 and 2/3 on the open sides
        for lv in (1/3, 2/3):
            if abs(h - lv) < 1e-3 and not on_fold:
                k = .016
                if abs(u) > .499: x -= math.copysign(k, u)
                if w > .499: y -= k
        # rounded roll on the fold side
        if on_fold:
            y -= .012*math.sin(math.pi*h)
        # plush dome on top, slight belly on sides
        if h > .999:
            z += dome*(1 - (2*u)**2)*(1 - (2*w)**2)
        if abs(u) > .499 and 0 < h < 1:
            x += math.copysign(.006*math.sin(math.pi*h), u)
        v.co = Vector((x, y, z))
    for f in bm.faces: f.material_index = p.m(mat)
    cr = bm.edges.layers.float.new('crease_edge')
    for e in bm.edges:
        if all(abs(v.co.z - z0) < 1e-6 for v in e.verts): e[cr] = .6
    p.transform(list(bm.faces), Matrix.Translation((dx, dy, 0)) @ Matrix.Rotation(math.radians(rz), 4, 'Z'))
    return p.build(subsurf=1, weighted=False)
Z = -.21   # review P2-10: dropped 0.5 cm onto the shelf top (UE 91)
t1 = towel('t1', 'towel_white', .555, .365, .128, Z, .004, .006, .8, .006)
t2 = towel('t2', 'towel_teal', .548, .36, .134, Z + .126, -.006, -.002, -1.4, .008)
t3 = towel('t3', 'towel_white', .552, .362, .14, Z + .126 + .132, .003, .004, .9, .012)
o = pk.finalize([t1, t2, t3], 'SM_'+SLOT)
pk.ship(o, SLOT)
