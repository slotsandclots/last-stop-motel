"""Room-props helper layer on top of artkit (Room 101 bedroom side)."""
import bpy, bmesh, math, sys
from mathutils import Vector, Matrix
from mathutils import noise as N
sys.path.insert(0, '/home/claude/art/scripts'); import artkit as K

TILING_EXEMPT = {'print_desert', 'clipboard_sheet', 'ledger_page', 'keytag_101', 'soda_label', 'takeout_print', 'plaque_front_desk', 'screen_tv'}

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)

def link(o):
    bpy.context.scene.collection.objects.link(o); return o

def from_bm(bm, name, mat=None):
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    o = link(bpy.data.objects.new(name, me))
    if mat: me.materials.append(K.mat(mat))
    return o

def box(name, size, center=(0, 0, 0), mat=None, bevel=0.008, segs=3, subdiv=0):
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1)
    for v in bm.verts: v.co = Vector((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2])) + Vector(center)
    o = from_bm(bm, name, mat)
    if bevel: add_bevel(o, bevel, segs)
    return o

def cyl(name, r, h, center=(0, 0, 0), mat=None, seg=32, r2=None, bevel=0.004, segs=2, axis='Z', caps=True):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=caps, cap_tris=False, segments=seg, radius1=r, radius2=r if r2 is None else r2, depth=h)
    if axis == 'X': bmesh.ops.rotate(bm, verts=bm.verts, matrix=Matrix.Rotation(math.pi / 2, 3, 'Y'))
    if axis == 'Y': bmesh.ops.rotate(bm, verts=bm.verts, matrix=Matrix.Rotation(math.pi / 2, 3, 'X'))
    bmesh.ops.translate(bm, verts=bm.verts, vec=Vector(center))
    o = from_bm(bm, name, mat)
    if bevel: add_bevel(o, bevel, segs)
    return o

def lathe(name, prof, seg=32, mat=None, close_top=False, close_bot=False):
    """prof: list of (r, z) from bottom to top. Returns revolved mesh around Z."""
    bm = bmesh.new(); rings = []
    for i in range(seg):
        a = 2 * math.pi * i / seg; ca, sa = math.cos(a), math.sin(a)
        rings.append([bm.verts.new((r * ca, r * sa, z)) for r, z in prof])
    for i in range(seg):
        A, B = rings[i], rings[(i + 1) % seg]
        for j in range(len(prof) - 1):
            bm.faces.new((A[j], B[j], B[j + 1], A[j + 1]))
    if close_bot: bm.faces.new([rings[i][0] for i in range(seg)][::-1])
    if close_top: bm.faces.new([rings[i][-1] for i in range(seg)])
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return from_bm(bm, name, mat)

def add_bevel(o, w, segs=3, angle=30, clamp=True):
    m = o.modifiers.new('Bevel', 'BEVEL'); m.width = w; m.segments = segs
    m.limit_method = 'ANGLE'; m.angle_limit = math.radians(angle); m.use_clamp_overlap = clamp; m.miter_outer = 'MITER_ARC'
    return m

def mod(o, kind, **kw):
    m = o.modifiers.new(kind, kind)
    for k, v in kw.items(): setattr(m, k, v)
    return m

def apply(o):
    dg = bpy.context.evaluated_depsgraph_get(); ev = o.evaluated_get(dg)
    me = bpy.data.meshes.new_from_object(ev, preserve_all_data_layers=True, depsgraph=dg)
    old = o.data; o.modifiers.clear(); o.data = me; me.name = o.name
    if old.users == 0: bpy.data.meshes.remove(old)
    return o

def smooth(o, weighted=True, angle=None):
    me = o.data
    for p in me.polygons: p.use_smooth = True
    if angle is not None: me.set_sharp_from_angle(angle=math.radians(angle))
    if weighted:
        m = o.modifiers.new('WN', 'WEIGHTED_NORMAL'); m.mode = 'FACE_AREA'; m.weight = 50; m.keep_sharp = True
    return o

def hard(o, angle=None):
    """Apply bevel etc., shade smooth with weighted normals, apply."""
    apply(o); smooth(o, True, angle); apply(o); return o

def flat(o):
    for p in o.data.polygons: p.use_smooth = False
    return o

def set_mat(o, name):
    o.data.materials.clear(); o.data.materials.append(K.mat(name)); return o

def xform(o, loc=(0, 0, 0), rot=(0, 0, 0), scale=(1, 1, 1)):
    M = Matrix.Translation(loc) @ mathutils_euler(rot) @ Matrix.Diagonal((*scale, 1))
    o.data.transform(M); o.data.update(); return o

def mathutils_euler(rot):
    from mathutils import Euler
    return Euler(rot, 'XYZ').to_matrix().to_4x4()

def uv_box(o, faces=None, scale=1.0, offset=(0, 0)):
    """World-scale (1 UV = 1 m) box projection; object space == pivot space."""
    me = o.data
    if not me.uv_layers: me.uv_layers.new(name='UVMap')
    uv = me.uv_layers[0].data
    for p in me.polygons:
        if faces is not None and p.index not in faces: continue
        n = p.normal; ax = max(range(3), key=lambda i: abs(n[i]))
        for li in p.loop_indices:
            c = me.vertices[me.loops[li].vertex_index].co
            if ax == 2: u, v = c.x, c.y
            elif ax == 0: u, v = c.y, c.z
            else: u, v = c.x, c.z
            uv[li].uv = (u * scale + offset[0], v * scale + offset[1])
    return o

def uv_planar(o, axis_u, axis_v, lo, hi, faces=None, flip_u=False):
    """0-1 planar map: axis_u/axis_v are 0/1/2, lo/hi (u,v) bounds."""
    me = o.data
    if not me.uv_layers: me.uv_layers.new(name='UVMap')
    uv = me.uv_layers[0].data
    for p in me.polygons:
        if faces is not None and p.index not in faces: continue
        for li in p.loop_indices:
            c = me.vertices[me.loops[li].vertex_index].co
            u = (c[axis_u] - lo[0]) / (hi[0] - lo[0]); v = (c[axis_v] - lo[1]) / (hi[1] - lo[1])
            uv[li].uv = (1 - u if flip_u else u, v)
    return o

def uv_auto(o):
    """Box-project faces with tiling materials, leave unique-texture faces as they are."""
    me = o.data; mats = [m.name if m else '' for m in me.materials]
    faces = {p.index for p in me.polygons if mats and mats[p.material_index] not in TILING_EXEMPT}
    return uv_box(o, faces)

def join(objs, name):
    objs = [o for o in objs if o]
    for o in objs:
        if not o.data.uv_layers: o.data.uv_layers.new(name='UVMap')
        o.data.uv_layers[0].name = 'UVMap'
    with bpy.context.temp_override(active_object=objs[0], selected_editable_objects=objs, selected_objects=objs):
        bpy.ops.object.join()
    o = objs[0]; o.name = name; o.data.name = name
    return o

def tris(o):
    dg = bpy.context.evaluated_depsgraph_get(); me = o.evaluated_get(dg).to_mesh()
    t = sum(len(p.vertices) - 2 for p in me.polygons); o.evaluated_get(dg).to_mesh_clear(); return t

def finish(slot, o, preview=True, flip_preview=False, res=(480, 360), samples=24):
    ok = K.check_fit(o, slot)
    t = tris(o)
    lo, hi = K.fit_box_local(slot)
    dg = bpy.context.evaluated_depsgraph_get(); ev = o.evaluated_get(dg)
    pts = [o.matrix_world @ Vector(c) for c in ev.bound_box]
    mn = [min(p[i] for p in pts) for i in range(3)]; mx = [max(p[i] for p in pts) for i in range(3)]
    fill = [(mx[i] - mn[i]) / (hi[i] - lo[i]) for i in range(3)]
    over = max(max(lo[i] - mn[i], mx[i] - hi[i]) for i in range(3))
    print(f'[stats] {slot}: tris {t} fit_ok {ok} overflow {over*100:.1f}cm fill {[round(f,2) for f in fill]} mats {[m.name for m in o.data.materials]}')
    with open('/home/claude/art/scripts/props_room/stats.txt', 'a') as f:
        f.write(f'{slot}\t{t}\t{ok}\t{over*100:.1f}\t{[round(x,2) for x in fill]}\n')
    K.export([o], slot)
    if preview:
        if flip_preview: o.rotation_euler.z = math.pi
        K.preview(slot, [o], res=res, samples=samples)
        o.rotation_euler.z = 0
    return o

def fbm(p, oct=3):
    return N.fractal(Vector(p), 0.5, 2.0, oct, noise_basis='PERLIN_ORIGINAL')

def nz(p):
    return N.noise(Vector(p), noise_basis='PERLIN_ORIGINAL')

def rrect_pts(hx, hy, r, n=4):
    """Rounded rectangle outline (xy) centred at 0."""
    pts = []
    for cx, cy, a0 in ((hx - r, hy - r, 0), (-hx + r, hy - r, 90), (-hx + r, -hy + r, 180), (hx - r, -hy + r, 270)):
        for i in range(n + 1):
            a = math.radians(a0 + 90 * i / n); pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts

def tube(name, pts3, radius, mat=None, cyclic=True, res=6, bevel_res=2):
    cu = bpy.data.curves.new(name, 'CURVE'); cu.dimensions = '3D'; cu.bevel_depth = radius; cu.bevel_resolution = bevel_res
    cu.use_fill_caps = True
    sp = cu.splines.new('POLY'); sp.points.add(len(pts3) - 1)
    for p, c in zip(sp.points, pts3): p.co = (*c, 1)
    sp.use_cyclic_u = cyclic
    co = link(bpy.data.objects.new(name + '_c', cu))
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(co.evaluated_get(dg), depsgraph=dg)
    bpy.data.objects.remove(co); o = link(bpy.data.objects.new(name, me))
    me.materials.clear()
    if mat: me.materials.append(K.mat(mat))
    for p in me.polygons: p.use_smooth = True
    return o

def frame_sweep(name, hy, hz, prof, mat=None, closed=True, axis='X'):
    """Rectangular moulding. prof: list of (inset, depth) - inset from the outer edge, depth along the facing axis (X).
    Rings are mitred rectangles in the YZ plane."""
    bm = bmesh.new(); rings = []
    for a, d in prof:
        yy, zz = hy - a, hz - a
        rings.append([bm.verts.new((d, y, z)) for y, z in ((yy, zz), (-yy, zz), (-yy, -zz), (yy, -zz))])
    n = len(rings)
    for i in range(n if closed else n - 1):
        A, B = rings[i], rings[(i + 1) % n]
        for k in range(4):
            bm.faces.new((A[k], A[(k + 1) % 4], B[(k + 1) % 4], B[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return from_bm(bm, name, mat)

def uv_frame(o, hy, hz):
    """Grain runs along each bar of a rectangular frame in the YZ plane."""
    me = o.data
    if not me.uv_layers: me.uv_layers.new(name='UVMap')
    uv = me.uv_layers[0].data
    for p in me.polygons:
        c = p.center; vertical = (hy - abs(c.y)) < (hz - abs(c.z))
        for li in p.loop_indices:
            q = me.vertices[me.loops[li].vertex_index].co
            if vertical: uv[li].uv = (q.z, q.x + q.y)
            else: uv[li].uv = (q.y, q.x + q.z)
    return o

def quickview(blend, out, d=(0.3, -1.0, 0.6), res=(320, 240), samples=12, dist=1.4):
    bpy.ops.wm.open_mainfile(filepath=blend)
    sc = bpy.context.scene; cam = bpy.data.objects['_cam'] if '_cam' in bpy.data.objects else None
    objs = [o for o in sc.objects if o.type == 'MESH']
    dg = bpy.context.evaluated_depsgraph_get(); pts = []
    for o in objs: pts += [o.matrix_world @ Vector(c) for c in o.evaluated_get(dg).bound_box]
    mn = Vector([min(p[i] for p in pts) for i in range(3)]); mx = Vector([max(p[i] for p in pts) for i in range(3)])
    ctr = (mn + mx) / 2; r = (mx - mn).length
    if cam is None:
        cam = link(bpy.data.objects.new('_cam', bpy.data.cameras.new('_cam')))
    cam.location = ctr + Vector(d).normalized() * r * dist
    cam.rotation_euler = (ctr - cam.location).to_track_quat('-Z', 'Y').to_euler(); sc.camera = cam
    if not any(o.type == 'LIGHT' for o in sc.objects):
        k = link(bpy.data.objects.new('_key', bpy.data.lights.new('_key', 'SUN'))); k.data.energy = 3.5; k.rotation_euler = (.9, .2, -.6)
    w = sc.world or bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True
    w.node_tree.nodes['Background'].inputs[0].default_value = (.55, .5, .45, 1)
    sc.render.engine = 'CYCLES'; sc.cycles.samples = samples; sc.render.resolution_x, sc.render.resolution_y = res
    sc.view_settings.view_transform = 'AgX'; sc.render.filepath = out; bpy.ops.render.render(write_still=True)
