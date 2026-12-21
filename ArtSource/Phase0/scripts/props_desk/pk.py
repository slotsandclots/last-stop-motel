"""Prop-building helpers for the props_desk artist (vanity + front desk props).
Geometry is authored directly in pivot-local Blender metres (object origin = slot pivot)."""
import bpy, bmesh, math, sys
from mathutils import Vector, Matrix
sys.path.insert(0, '/home/claude/art/scripts')
import artkit as K

TAU = math.tau


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)


class Part:
    """One bmesh + material list + modifier recipe; becomes one object."""

    def __init__(self, name):
        self.name = name
        self.bm = bmesh.new()
        self.mats = []
        self.uvl = self.bm.loops.layers.uv.new('UVMap')
        self.lock = self.bm.faces.layers.int.new('uvlock')
        self.bw = self.bm.edges.layers.float.new('bevel_weight_edge')
        self.grain = self.bm.faces.layers.int.new('grain')

    def set_grain(self, faces, axis):
        g = 'xyz'.index(axis) + 1
        for f in faces:
            f[self.grain] = g
        return faces

    def m(self, name):
        if name not in self.mats:
            self.mats.append(name)
        return self.mats.index(name)

    def _setmat(self, faces, mat):
        mi = self.m(mat)
        for f in faces:
            f.material_index = mi
        return faces

    # ---------- primitives (all return list of new faces) ----------
    def box(self, mn, mx, mat):
        mn, mx = Vector(mn), Vector(mx)
        r = bmesh.ops.create_cube(self.bm, size=1.0)
        vs = r['verts']
        for v in vs:
            v.co = Vector(((mn.x + mx.x) / 2 + v.co.x * (mx.x - mn.x), (mn.y + mx.y) / 2 + v.co.y * (mx.y - mn.y),
                           (mn.z + mx.z) / 2 + v.co.z * (mx.z - mn.z)))
        faces = list({f for v in vs for f in v.link_faces})
        return self._setmat(faces, mat)

    def lathe(self, prof, mat, segs=32, center=(0, 0, 0), cap_bottom=True, cap_top=True, rot=0.0):
        """prof: list of (r, z) bottom->top. r==0 points become poles."""
        c = Vector(center)
        rings = []
        for (r, z) in prof:
            if r <= 1e-6:
                rings.append([self.bm.verts.new(c + Vector((0, 0, z)))])
            else:
                rings.append([self.bm.verts.new(c + Vector((r * math.cos(TAU * i / segs + rot), r * math.sin(TAU * i / segs + rot), z)))
                              for i in range(segs)])
        faces = []
        R = max(r for r, z in prof)
        arc = [0.0]
        for (r0, z0), (r1, z1) in zip(prof[:-1], prof[1:]):
            arc.append(arc[-1] + math.hypot(r1 - r0, z1 - z0))
        for ri, (a, b) in enumerate(zip(rings[:-1], rings[1:])):
            for i in range(segs):
                j = (i + 1) % segs
                if len(a) == 1 and len(b) == 1:
                    continue
                if len(a) == 1:
                    f = self.bm.faces.new((a[0], b[j], b[i])); uvs = [(i + .5, ri), (i + 1, ri + 1), (i, ri + 1)]
                elif len(b) == 1:
                    f = self.bm.faces.new((a[i], a[j], b[0])); uvs = [(i, ri), (i + 1, ri), (i + .5, ri + 1)]
                else:
                    f = self.bm.faces.new((a[i], a[j], b[j], b[i])); uvs = [(i, ri), (i + 1, ri), (i + 1, ri + 1), (i, ri + 1)]
                f[self.lock] = 1
                for l, (u, v) in zip(f.loops, uvs):
                    l[self.uvl].uv = (u / segs * TAU * R, arc[v])
                faces.append(f)
        if cap_bottom and len(rings[0]) > 1:
            faces.append(self.bm.faces.new(list(reversed(rings[0]))))
        if cap_top and len(rings[-1]) > 1:
            faces.append(self.bm.faces.new(rings[-1]))
        return self._setmat(faces, mat)

    def tube(self, pts, r, mat, segs=16, closed=False, caps=True, rfun=None):
        """Sweep a circle along polyline pts (parallel transport)."""
        P = [Vector(p) for p in pts]
        n = len(P)
        tans = []
        for i in range(n):
            if closed:
                t = P[(i + 1) % n] - P[i - 1]
            else:
                t = P[min(i + 1, n - 1)] - P[max(i - 1, 0)]
            tans.append(t.normalized())
        up = Vector((0, 0, 1)) if abs(tans[0].z) < .9 else Vector((1, 0, 0))
        nrm = tans[0].cross(up).normalized()
        rings = []
        for i in range(n):
            if i > 0:
                q = tans[i - 1].rotation_difference(tans[i])
                nrm = (q @ nrm)
                nrm = (nrm - tans[i] * nrm.dot(tans[i])).normalized()
            bn = tans[i].cross(nrm)
            rr = r if rfun is None else rfun(i / (n - 1), r)
            rings.append([self.bm.verts.new(P[i] + (nrm * math.cos(TAU * k / segs) + bn * math.sin(TAU * k / segs)) * rr)
                          for k in range(segs)])
        faces = []
        pairs = list(zip(rings[:-1], rings[1:]))
        if closed:
            # align last->first ring by nearest index
            a, b = rings[-1], rings[0]
            off = min(range(segs), key=lambda k: (a[0].co - b[k].co).length)
            pairs.append((a, b[off:] + b[:off]))
        L = [0.0]
        for i in range(1, n):
            L.append(L[-1] + (P[i] - P[i - 1]).length)
        if closed:
            L.append(L[-1] + (P[0] - P[-1]).length)
        for pi, (a, b) in enumerate(pairs):
            for k in range(segs):
                j = (k + 1) % segs
                f = self.bm.faces.new((a[k], a[j], b[j], b[k]))
                f[self.lock] = 1
                c = TAU * r / segs
                for l, (u, v) in zip(f.loops, [(L[pi], k * c), (L[pi], (k + 1) * c), (L[pi + 1], (k + 1) * c), (L[pi + 1], k * c)]):
                    l[self.uvl].uv = (u, v)
                faces.append(f)
        if caps and not closed:
            faces.append(self.bm.faces.new(list(reversed(rings[0]))))
            faces.append(self.bm.faces.new(rings[-1]))
        return self._setmat(faces, mat)

    def prism(self, outline, z0, z1, mat, axis='Z'):
        """Extrude a 2D CCW outline [(a,b)] between z0..z1 along axis ('Z': (x,y), 'X': (y,z), 'Y': (x,z))."""
        def V(a, b, h):
            if axis == 'Z':
                return Vector((a, b, h))
            if axis == 'X':
                return Vector((h, a, b))
            return Vector((a, h, b))
        bot = [self.bm.verts.new(V(a, b, z0)) for a, b in outline]
        top = [self.bm.verts.new(V(a, b, z1)) for a, b in outline]
        n = len(outline)
        faces = [self.bm.faces.new(list(reversed(bot))), self.bm.faces.new(top)]
        for i in range(n):
            j = (i + 1) % n
            faces.append(self.bm.faces.new((bot[i], bot[j], top[j], top[i])))
        bmesh.ops.recalc_face_normals(self.bm, faces=faces)
        return self._setmat(faces, mat)

    def sphere(self, center, radii, mat, segs=24, rings=12):
        r = bmesh.ops.create_uvsphere(self.bm, u_segments=segs, v_segments=rings, radius=1.0)
        c = Vector(center)
        for v in r['verts']:
            v.co = c + Vector((v.co.x * radii[0], v.co.y * radii[1], v.co.z * radii[2]))
        faces = list({f for v in r['verts'] for f in v.link_faces})
        return self._setmat(faces, mat)

    def transform(self, faces, M):
        vs = {v for f in faces for v in f.verts}
        for v in vs:
            v.co = M @ v.co

    # ---------- UVs ----------
    def uv_planar(self, faces, origin, uax, vax, su, sv):
        """Lock faces to a 0-1 planar map: u = (p-origin).uax / su."""
        o, ua, va = Vector(origin), Vector(uax), Vector(vax)
        for f in faces:
            f[self.lock] = 1
            for l in f.loops:
                d = l.vert.co - o
                l[self.uvl].uv = (d.dot(ua) / su, d.dot(va) / sv)

    def uv_box(self):
        for f in self.bm.faces:
            if f[self.lock]:
                continue
            n = f.normal
            ax = max(range(3), key=lambda i: abs(n[i]))
            g = f[self.grain] - 1
            for l in f.loops:
                p = l.vert.co
                if ax == 0:
                    uv = (p.y * (1 if n.x > 0 else -1), p.z); gb = 2
                elif ax == 1:
                    uv = (p.x * (-1 if n.y > 0 else 1), p.z); gb = 2
                else:
                    uv = (p.x, p.y * (1 if n.z > 0 else -1)); gb = 1
                if g == gb:
                    uv = (uv[1], uv[0])
                l[self.uvl].uv = uv

    # ---------- object ----------
    def build(self, bevel=0.0, segs=3, angle=40, subsurf=0, weighted=True, smooth=True, limit='ANGLE',
              bw_all=None, solidify=0.0, extra=None):
        bm = self.bm
        bm.normal_update()
        self.uv_box()
        if bw_all is not None:
            for e in bm.edges:
                if e[self.bw] == 0:
                    e[self.bw] = bw_all
        me = bpy.data.meshes.new(self.name)
        bm.to_mesh(me)
        bm.free()
        for mname in self.mats:
            me.materials.append(K.mat(mname))
        o = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(o)
        if smooth:
            me.shade_smooth()
        if extra:
            extra(o)
        if solidify:
            s = o.modifiers.new('sol', 'SOLIDIFY'); s.thickness = solidify; s.offset = -1; s.use_even_offset = True
        if bevel > 0:
            b = o.modifiers.new('bev', 'BEVEL'); b.width = bevel; b.segments = segs
            b.limit_method = limit; b.angle_limit = math.radians(angle); b.profile = .5
            b.miter_outer = 'MITER_ARC'
        if subsurf:
            s = o.modifiers.new('sub', 'SUBSURF'); s.levels = subsurf; s.render_levels = subsurf
        if weighted and smooth and not subsurf:
            w = o.modifiers.new('wn', 'WEIGHTED_NORMAL'); w.keep_sharp = True; w.weight = 50
        return o


def boolean(o, cutter, op='DIFFERENCE', first=True):
    m = o.modifiers.new('bool', 'BOOLEAN'); m.object = cutter; m.operation = op; m.solver = 'EXACT'
    if first:
        bpy.context.view_layer.objects.active = o
        while o.modifiers[0] != m:
            bpy.ops.object.modifier_move_up(modifier=m.name)
    cutter.hide_render = True; cutter.hide_viewport = True
    return m


def cutter_box(name, mn, mx):
    p = Part(name)
    p.box(mn, mx, 'rubber_dark')
    o = p.build(smooth=False, weighted=False)
    return o


def finalize(objs, name):
    """Bake modifiers of objs into one joined mesh object called name. Removes the sources and hidden cutters."""
    dg = bpy.context.evaluated_depsgraph_get()
    baked = []
    for o in objs:
        ev = o.evaluated_get(dg)
        me = bpy.data.meshes.new_from_object(ev, preserve_all_data_layers=True, depsgraph=dg)
        n = bpy.data.objects.new(o.name + '_b', me)
        bpy.context.scene.collection.objects.link(n)
        n.matrix_world = o.matrix_world
        baked.append(n)
    for o in list(bpy.context.scene.objects):
        if o not in baked:
            bpy.data.objects.remove(o)
    bpy.ops.object.select_all(action='DESELECT')
    for o in baked:
        o.select_set(True)
    bpy.context.view_layer.objects.active = baked[0]
    if len(baked) > 1:
        bpy.ops.object.join()
    j = bpy.context.view_layer.objects.active
    j.name = name
    j.data.name = name
    # drop helper attributes from export
    for a in ('uvlock', 'grain'):
        if a in j.data.attributes:
            j.data.attributes.remove(j.data.attributes[a])
    return j


def tris(o):
    o.data.calc_loop_triangles()
    return len(o.data.loop_triangles)


def ship(o, slot, preview=True, res=(480, 360), samples=24):
    ok = K.check_fit(o, slot)
    t = tris(o)
    print(f'[ship] {slot}: fit_ok={ok} tris={t} mats={[m.name for m in o.data.materials]}')
    K.export([o], slot)
    if preview:
        K.preview(slot, [o], res=res, samples=samples)
    return ok, t


def rrect(w, h, r, n=4, cx=0.0, cy=0.0):
    """CCW rounded-rectangle outline, size w x h, corner radius r, n segs per corner."""
    pts = []
    for cxs, cys, a0 in ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270)):
        ccx, ccy = cx + cxs * (w / 2 - r), cy + cys * (h / 2 - r)
        for k in range(n + 1):
            a = math.radians(a0 + 90 * k / n)
            pts.append((ccx + r * math.cos(a), ccy + r * math.sin(a)))
    return pts


def circle(r, n, cx=0.0, cy=0.0):
    return [(cx + r * math.cos(TAU * i / n), cy + r * math.sin(TAU * i / n)) for i in range(n)]


def round_poly(pts, r, n=4):
    """Round every corner of a CCW polygon with radius r (n segments per corner)."""
    out = []
    N = len(pts)
    for i in range(N):
        p0, p1, p2 = Vector(pts[i - 1]), Vector(pts[i]), Vector(pts[(i + 1) % N])
        a = (p0 - p1).normalized(); b = (p2 - p1).normalized()
        th = math.acos(max(-1, min(1, a.dot(b))))
        d = r / math.tan(th / 2)
        t1 = p1 + a * d; t2 = p1 + b * d
        bis = (a + b).normalized(); c = p1 + bis * (r / math.sin(th / 2))
        a1 = math.atan2(t1.y - c.y, t1.x - c.x); a2 = math.atan2(t2.y - c.y, t2.x - c.x)
        da = (a2 - a1 + math.pi) % TAU - math.pi
        for k in range(n + 1):
            ang = a1 + da * k / n
            out.append((c.x + r * math.cos(ang), c.y + r * math.sin(ang)))
    return out


def add_face2d(part, outline, z, mat):
    vs = [part.bm.verts.new((a, b, z)) for a, b in outline]
    f = part.bm.faces.new(vs)
    f.material_index = part.m(mat)
    return [f]


def add_annulus(part, outer, inner, z, mat):
    o = [part.bm.verts.new((a, b, z)) for a, b in outer]
    i_ = [part.bm.verts.new((a, b, z)) for a, b in inner]
    n = len(o); fs = []
    for k in range(n):
        j = (k + 1) % n
        f = part.bm.faces.new((o[k], o[j], i_[j], i_[k])); f.material_index = part.m(mat); fs.append(f)
    return fs


def weld(part, dist=1e-6):
    bmesh.ops.remove_doubles(part.bm, verts=part.bm.verts, dist=dist)


def loft(part, loops, mat, cap0=True, cap1=True, closed=True):
    """Bridge a list of 3D point loops (equal counts). Normals recalculated (closed shell expected)."""
    vl = [[part.bm.verts.new(p) for p in L] for L in loops]
    n = len(vl[0]); fs = []
    for a, b in zip(vl[:-1], vl[1:]):
        for k in range(n if closed else n - 1):
            j = (k + 1) % n
            fs.append(part.bm.faces.new((a[k], a[j], b[j], b[k])))
    if cap0: fs.append(part.bm.faces.new(vl[0]))
    if cap1: fs.append(part.bm.faces.new(vl[-1]))
    bmesh.ops.recalc_face_normals(part.bm, faces=fs)
    for f in fs: f.material_index = part.m(mat)
    return fs
