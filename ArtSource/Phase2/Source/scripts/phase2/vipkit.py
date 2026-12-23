"""Hand-made signature pieces for the seven VIPs (called at the end of prep.py; N = prep.py's namespace).
Everything is modelled here (primitives fused by a voxel remesh, then smoothed and decimated), so nothing needs a licence.
Character space: metres, faces +X, +Y = the character's left, soles at z = 0, A-pose. Carried props hang from the grip point
H0, the same handle centre as the Phase 1 bags."""
import bpy, bmesh, math, numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree

V = Vector
H0 = V((.02, -.478, .8709))


class Kit:
    def __init__(self, N):
        self.N, self.NAME, self.arm, self.PAL = N, N['NAME'], N['arm'], N['PAL']
        self.o = lambda role: bpy.data.objects.get(f'{self.NAME}_{role}')
        self.b = lambda n: self.arm.data.bones[n].head_local.copy()
        self.t = lambda n: self.arm.data.bones[n].tail_local.copy()

    # ------------------------------------------------------------ primitives (each returns a bmesh)
    def ell(self, c, r, rot=(0, 0, 0), seg=20):
        bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=seg, v_segments=max(8, seg // 2), radius=1)
        r = (r, r, r) if isinstance(r, (int, float)) else r
        M = Matrix.Translation(V(c)) @ Matrix.Rotation(rot[2], 4, 'Z') @ Matrix.Rotation(rot[1], 4, 'Y') @ Matrix.Rotation(rot[0], 4, 'X') @ Matrix.Diagonal((*r, 1))
        bm.transform(M); return bm

    def box(self, c, s, bev=.0, rot=(0, 0, 0), seg=2):
        bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1)
        for v in bm.verts: v.co = V((v.co.x * s[0], v.co.y * s[1], v.co.z * s[2]))
        if bev: bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bev, segments=seg, profile=.5, affect='EDGES')
        bm.transform(Matrix.Translation(V(c)) @ Matrix.Rotation(rot[2], 4, 'Z') @ Matrix.Rotation(rot[1], 4, 'Y') @ Matrix.Rotation(rot[0], 4, 'X')); return bm

    def cyl(self, a, b, r, r2=None, seg=16):
        a, b = V(a), V(b); d = b - a; bm = bmesh.new()
        bmesh.ops.create_cone(bm, cap_ends=True, segments=seg, radius1=r, radius2=r if r2 is None else r2, depth=d.length)
        bm.transform(Matrix.Translation((a + b) / 2) @ V((0, 0, 1)).rotation_difference(d).to_matrix().to_4x4()); return bm

    def tube(self, pts, r, seg=8, caps=True, flat=None, up=(0, 0, 1), closed=False):
        """tube along pts; r = number or per-point list; flat = (width, thickness) half sizes for a strap"""
        P = [V(p) for p in pts]; n = len(P); bm = bmesh.new(); rows = []; prev = V(up)
        for i, p in enumerate(P):
            t = ((P[(i + 1) % n] if closed or i < n - 1 else P[i]) - (P[i - 1] if closed or i > 0 else P[i])).normalized()
            u = prev - t * prev.dot(t); u = u.normalized() if u.length > 1e-4 else t.orthogonal().normalized(); prev = u; w = t.cross(u)
            ri = r[i] if isinstance(r, (list, tuple)) else r
            f = flat or (ri, ri)
            rows.append([bm.verts.new(p + w * math.cos(2 * math.pi * k / seg) * f[0] + u * math.sin(2 * math.pi * k / seg) * f[1]) for k in range(seg)])
        for i in range(n if closed else n - 1):
            a, b = rows[i], rows[(i + 1) % n]
            for k in range(seg): bm.faces.new((a[k], a[(k + 1) % seg], b[(k + 1) % seg], b[k]))
        if caps and not closed: bm.faces.new(rows[0][::-1]); bm.faces.new(rows[-1])
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces); return bm

    def ring(self, c, R, r, axis=(0, 0, 1), seg=28, a0=0, a1=2 * math.pi, start=(1, 0, 0)):
        ax = V(axis).normalized(); s = V(start); s = (s - ax * s.dot(ax)).normalized(); q = ax.cross(s); full = a1 - a0 > 6.28; n = seg if full else seg + 1
        return self.tube([V(c) + (s * math.cos(a0 + (a1 - a0) * k / seg) + q * math.sin(a0 + (a1 - a0) * k / seg)) * R for k in range(n)], r, closed=full, up=axis)

    @staticmethod
    def spline(pts, n=8):
        P = [V(p) for p in pts]; P = [P[0] * 2 - P[1]] + P + [P[-1] * 2 - P[-2]]; out = []
        for i in range(1, len(P) - 2):
            for k in range(n):
                t = k / n; a, b, c, d = P[i - 1:i + 3]
                out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
        return out + [P[-2]]

    # ------------------------------------------------------------ meshes -> objects
    def fuse(self, bms, voxel=.006, smooth=4, tris=None):
        """union of overlapping primitives as one soft sculpted surface"""
        o = self.raw('_tmp', bms); m = o.modifiers.new('r', 'REMESH'); m.mode = 'VOXEL'; m.voxel_size = voxel
        if smooth: s = o.modifiers.new('s', 'SMOOTH'); s.iterations = smooth; s.factor = .6
        if tris:
            dg = bpy.context.evaluated_depsgraph_get(); e = o.evaluated_get(dg); n = sum(len(p.vertices) - 2 for p in e.data.polygons)
            if n > tris: d = o.modifiers.new('d', 'DECIMATE'); d.ratio = tris / n
        dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(o.evaluated_get(dg))
        bpy.data.objects.remove(o); bm = bmesh.new(); bm.from_mesh(me); bpy.data.meshes.remove(me); return bm

    def raw(self, name, bms):
        bms = bms if isinstance(bms, (list, tuple)) else [bms]; out = bmesh.new()
        for b in bms:
            me = bpy.data.meshes.new('t'); b.to_mesh(me); out.from_mesh(me); bpy.data.meshes.remove(me); b.free()
        me = bpy.data.meshes.new(name); out.to_mesh(me); out.free()
        o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); return o

    def paint(self, o, mat, scale=2.5):
        me = o.data
        for l in list(me.uv_layers): me.uv_layers.remove(l)
        uv = me.uv_layers.new(name='UVMap'); me.materials.clear()
        for p in me.polygons:
            n = p.normal; k = max(range(3), key=lambda i: abs(n[i])); a, b = [i for i in range(3) if i != k]
            for li in p.loop_indices:
                c = me.vertices[me.loops[li].vertex_index].co; uv.data[li].uv = (c[a] * scale, c[b] * scale)
        if '__' in mat: me.materials.append(bpy.data.materials.get(mat) or bpy.data.materials.new(mat))
        else:
            me.materials.append(self.N['atlas']); u0, v0, u1, v1 = self.PAL.swatch_uv(mat, .3)
            for l in uv.data: l.uv = ((u0 + u1) / 2, (v0 + v1) / 2)

    def add(self, role, bms, mat, bone=None, like=None, flat=False, weights=None):
        """bone = rigid part; like = role whose skin weights are copied from the nearest vertices; weights = function(co) -> {bone: w}"""
        o = self.raw(f'{self.NAME}_{role}', bms); self.paint(o, mat); me = o.data
        for p in me.polygons: p.use_smooth = not flat
        o.parent = self.arm; md = o.modifiers.new('Armature', 'ARMATURE'); md.object = self.arm
        if bone: o.vertex_groups.new(name=bone).add(list(range(len(me.vertices))), 1.0, 'REPLACE')
        else:
            if like:
                src = self.o(like); kd = KDTree(len(src.data.vertices)); [kd.insert(v.co, v.index) for v in src.data.vertices]; kd.balance()
                gn = {g.index: g.name for g in src.vertex_groups}
                def weights(co):
                    w = {}
                    for _, i, d in kd.find_n(co, 3):
                        for g in src.data.vertices[i].groups: w[gn[g.group]] = w.get(gn[g.group], 0) + g.weight / (d + .002)
                    return w
            bones = self.arm.data.bones
            for v in me.vertices:
                w = sorted(((k, x) for k, x in weights(v.co).items() if k in bones and x > 0), key=lambda q: -q[1])[:4]; s = sum(x for _, x in w)
                for k, x in w: (o.vertex_groups.get(k) or o.vertex_groups.new(name=k)).add([v.index], x / s, 'REPLACE')
        return o

    def drop(self, *roles):
        for r in roles:
            o = self.o(r)
            if o: bpy.data.objects.remove(o, do_unlink=True)

    def prop(self, parts):
        """replaces the Phase 1 bag: parts = [(bmesh list, material)], all in one object named <Name>_Bag"""
        self.drop('Bag'); obs = []
        for i, (b, m) in enumerate(parts):
            o = self.raw(f'{self.NAME}_p{i}', b); self.paint(o, m)
            for p in o.data.polygons: p.use_smooth = True
            try: o.data.set_sharp_from_angle(angle=math.radians(40))
            except Exception: pass
            obs.append(o)
        bpy.ops.object.select_all(action='DESELECT')
        for o in obs: o.select_set(True)
        bpy.context.view_layer.objects.active = obs[0]; bpy.ops.object.join(); obs[0].name = f'{self.NAME}_Bag'; return obs[0]

    def cloth_bvh(self, *roles):
        vs, fs = [], []
        for r in roles:
            o = self.o(r)
            if not o: continue
            k = len(vs); vs += [v.co.copy() for v in o.data.vertices]; fs += [[i + k for i in p.vertices] for p in o.data.polygons]
        return BVHTree.FromPolygons(vs, fs)

    def face(self):
        """landmarks: eye centres, nose tip, mouth line, head top, half width at the temples"""
        e = np.array([v.co[:] for v in self.o('eyes').data.vertices]); L = V(e[e[:, 1] > 0].mean(0)); Rr = V(e[e[:, 1] < 0].mean(0))
        c = np.array([v.co[:] for v in self.o('body').data.vertices]); ez = L.z
        n = c[(abs(c[:, 1]) < .02) & (c[:, 2] < ez) & (c[:, 2] > ez - .08)]; tip = V(n[n[:, 0].argmax()])
        ch = c[(abs(c[:, 1]) < .015) & (c[:, 2] < tip.z - .045) & (c[:, 2] > tip.z - .1)]
        bv = self.cloth_bvh('body')
        # mouth: going down from the nose, the skin bulges out to the upper lip and then dips where the lips part
        zs = np.linspace(tip.z - .012, tip.z - .066, 109); xs = []
        for z in zs:
            h = bv.ray_cast(V((1, 0, z)), V((-1, 0, 0))); xs.append(h[0].x if h[0] else 0)
        a = next(i for i in range(6, 90) if xs[i] <= xs[i - 1] and xs[i] < xs[i + 3])                                   # philtrum
        u = next(i for i in range(a, 100) if xs[i] >= xs[i - 1] and xs[i] > xs[i + 3]); k = next(i for i in range(u + 1, 104) if xs[i] <= xs[i - 1] and xs[i] < xs[i + 3])
        print('mouth: upper lip %.4f, parting %.4f below the nose tip' % (tip.z - zs[u], tip.z - zs[k]))
        w = c[abs(c[:, 2] - ez - .01) < .012]; hx = self.b('head').x
        q = c[(c[:, 2] > tip.z - .012) & (c[:, 2] < ez + .012) & (c[:, 0] < L.x - .055) & (c[:, 0] > L.x - .13)]; e = q[abs(q[:, 1]) > np.percentile(abs(q[:, 1]), 90)]   # the ears stick out furthest
        ear = V((float(e[:, 0].mean()), float(abs(e[:, 1]).mean()), float(e[:, 2].mean())))
        return dict(lip=V((xs[u], 0, zs[u])), ear=ear, L=L, R=Rr, tip=tip, mouth=V((xs[k], 0, zs[k])), top=c[:, 2].max(), half=float(abs(w[:, 1]).max()), bv=bv, hx=float(np.median(w[:, 0])))

    def on(self, bv, y, z, off=.003, x0=1.0):
        h = bv.ray_cast(V((x0, y, z)), V((-1, 0, 0))); return None if h[0] is None else (h[0] + h[1] * off, h[1])

    def side(self, x, z, bv=None):
        h = (bv or self.cloth_bvh('body', 'hair')).ray_cast(V((x, .3, z)), V((0, -1, 0))); return h[0].y if h[0] and h[0].y < .13 else .075

    def push_out(self, role, over, zmax, off=.007):
        """lift the loose vertices of <role> below zmax clear of the clothes underneath"""
        bv = self.cloth_bvh(*over); o = self.o(role); n = 0
        for v in o.data.vertices:
            if v.co.z > zmax: continue
            p, m, _, d = bv.find_nearest(v.co)
            if p is None or d > .07: continue
            sd = (v.co - p).dot(m)
            if sd < off: v.co = p + m * off; n += 1
        for _ in range(12):                                                    # then whole faces, so no triangle cuts through between its corners
            m2 = 0
            for f in o.data.polygons:
                c = sum((o.data.vertices[i].co for i in f.vertices), V()) / len(f.vertices)
                if c.z > zmax: continue
                p, m, _, d = bv.find_nearest(c)
                if p is None or d > .07 or (c - p).dot(m) >= off * .8: continue
                m2 += 1
                for i in f.vertices: o.data.vertices[i].co += m * min(.006, off - (c - p).dot(m))
            if not m2: break
        print('pushed out', role, n, 'faces left', m2)

    # ------------------------------------------------------------ shared pieces
    def band(self, z, off=.004, tilt=0.0, n=48, roles=('hair', 'body'), smooth=2, q=1.0, snug=None):
        """closed line round the head at height z that lies on the hair and skin; tilt lifts the back"""
        F = self.face(); hv = self.cloth_bvh(*roles); c0 = V((F['hx'], 0, z)); r = []; D = []
        for a in np.linspace(0, 2 * math.pi, n + 1)[:-1]:
            d = V((math.cos(a), math.sin(a), -tilt * math.cos(a))); h = hv.ray_cast(c0 + d * .35, -d, .34); D.append(d); r.append((h[0] - c0).length / d.length if h[0] else .085)
        r = [sorted((r[i - 1], r[i], r[(i + 1) % n]))[2 if q == 1 else 1] for i in range(n)]
        if snug is not None:                                                    # no further from the skin than <snug>, and not pushed out by the ear tops or by see-through hair cards
            bb = self.cloth_bvh('body'); s = [(lambda h: (h[0] - c0).length / d.length if h[0] else .085)(bb.ray_cast(c0 + d * .35, -d, .34)) for d in D]
            s = [min(s[i], (s[i - 6] + s[(i + 6) % n]) / 2) if abs(D[i].y) > .78 else s[i] for i in range(n)]
            r = [min(a, b + snug) for a, b in zip(r, s)]
        for _ in range(smooth): r = [(r[i - 1] + 2 * r[i] + r[(i + 1) % n]) / 4 for i in range(n)]
        return [c0 + d * (x + off) for d, x in zip(D, r)]

    def tufts(self, guide, h, mat, role='moustache', n=70, r=.0015, thick=.0045, run=.42, seed=3, mirror=(1, -1), tilt=0.0, z0=None):
        """hair as fine tapered strands that flow along a guide line on the face: guide = [(y, z above the mouth line)], h = half height (number or list)"""
        F = self.face(); bv = F['bv']; z0 = F['mouth'].z if z0 is None else z0; R = np.random.default_rng(seed); G = self.spline([(0, y, z) for y, z in guide], 10); m = len(G) - 1
        hh = h if isinstance(h, (list, tuple)) else [h] * len(guide); H = lambda t: float(np.interp(t, np.linspace(0, 1, len(hh)), hh))
        at = lambda t: G[min(m, int(t * m))].lerp(G[min(m, int(t * m) + 1)], t * m - int(t * m)) if t < 1 else G[-1]
        def pt(s, t, v, lift):
            g = at(min(1, t)); g2 = at(min(1, t + .03)); g1 = at(max(0, t - .03)); d = (g2 - g1).normalized(); nn = V((0, -d.z, d.y)); q = g + nn * v * H(t); y = s * q.y
            p = self.on(bv, y, z0 + q.z + tilt * y, lift); return p[0] if p else None
        st = []
        for s in mirror:
            for layer in range(2):                                            # an underlayer close to the skin, then the loose top hairs
                for i in range(n):
                    t0 = (i + R.random()) / n * (1 - run * .45); v = R.uniform(-1, 1); L = run * R.uniform(.75, 1.15); P = []; w = v * R.uniform(.55, 1.05)
                    for j in range(5):
                        u = j / 4; t = min(1, t0 + L * u); a = .0006 + thick * (1 - v * v * .75) * (.45 if layer == 0 else 1) * math.sin(math.pi * min(1, .22 + .78 * u) ** .9) * (1 - .55 * t)
                        p = pt(s, t, v + (w - v) * u, a)
                        if p is None or P and (p - P[-1]).length < 4e-4: break
                        P.append(p)
                    if len(P) > 2: k = len(P) - 1; st.append(self.tube(P, [r * (.75 + .25 * min(1, 3 * j / k)) * (1 - .82 * (j / k) ** 2) for j in range(k + 1)], 4, caps=False, up=(1, 0, 0)))
        return self.add(role, st, mat, 'head')

    def brows(self, mat, guide=((.016, .0215), (.026, .0270), (.037, .0290), (.050, .0245)), h=(.0028, .0036, .0030, .0008), n=55, r=.0011, thick=.0022):
        """eyebrows as real strands in a relaxed, friendly arch (heights are above the eye centres)"""
        self.drop('eyebrows'); return self.tufts(list(guide), list(h), mat, role='brows', n=n, r=r, thick=thick, run=.34, seed=11, z0=self.face()['L'].z)

    def vest(self, mat='tee_cream', drop=.075, w=.058, roles=('outfit', 'jacket')):
        """an undershirt in the open collar, so nothing shows a gap where the shirt opens"""
        bv = self.cloth_bvh(*roles); bb = self.cloth_bvh('body'); nz = self.b('neck_01').z; X_ = lambda y, z: (lambda h: h[0].x if h[0] is not None and h[1].x > .1 else None)(bv.ray_cast(V((1, y, z)), V((-1, 0, 0))))
        zs = np.linspace(nz - .005, nz - .26, 40); op = [z for z in zs if X_(0, z) is None or max(X_(-.05, z) or 0, X_(.05, z) or 0) - X_(0, z) > .022]
        if not op: print('vest: collar is closed'); return
        zb, zt = min(op) - .03, min(op) + drop; ys = np.linspace(-w, w, 17); G = np.zeros((14, 17))
        for i, z in enumerate(np.linspace(zb, zt, 14)):
            e = [X_(y, z) for y in ys]; sk = [(lambda h: h[0].x if h[0] else None)(bb.ray_cast(V((1, y, z)), V((-1, 0, 0)))) for y in ys]; ref = [q for q in (e[0], e[1], e[-1], e[-2]) if q]; m = min(ref) if ref else .05
            for j in range(17): G[i, j] = max(m - .012 - .010 * (1 - abs(ys[j]) / w), (sk[j] + .004) if sk[j] else -1)
        for _ in range(4): P = np.pad(G, 1, 'edge'); G = (P[:-2, 1:-1] + P[2:, 1:-1] + P[1:-1, :-2] + P[1:-1, 2:]) / 4
        zz = np.linspace(zb, zt, 14)
        for i in range(14):                                                    # and always clearly behind the shirt's edges
            for j in range(17):
                near = [q for q in (X_(ys[j] + a, zz[i] - .020 * (1 - (ys[j] / w) ** 2) * (i / 13) ** 2 + b) for a in (-.007, 0, .007) for b in (-.008, 0, .008)) if q]
                if near: G[i, j] = min(G[i, j], min(near) - .006)
        bm = bmesh.new(); vs = [[bm.verts.new((G[i, j], ys[j], z - .020 * (1 - (ys[j] / w) ** 2) * (i / 13) ** 2)) for j in range(17)] for i, z in enumerate(np.linspace(zb, zt, 14))]
        [bm.faces.new((vs[i][j], vs[i][j + 1], vs[i + 1][j + 1], vs[i + 1][j])) for i in range(13) for j in range(16)]; rim = [v.co + V((.0008, 0, 0)) for v in vs[-1]]; bm.normal_update()
        if sum(f.normal.x for f in bm.faces) < 0: bmesh.ops.reverse_faces(bm, faces=bm.faces[:])
        print('vest: opening down to %.3f under the neck' % (nz - min(op))); self.add('vestIn', [bm, self.tube(rim, .003, 6, flat=(.0018, .0040), up=(1, 0, 0))], mat, like='outfit')

    def beard(self, mat, n=900, length=.011, r=.0011, seed=5, cheek=.0, role='beard'):
        """short strands over the painted beard, so its edge and outline read as hair"""
        F = self.face(); o = self.o('body'); me = o.data; me.calc_loop_triangles(); R = np.random.default_rng(seed); m, ez = F['mouth'], F['L'].z; chin = min(v.co.z for v in me.vertices if v.co.x > F['tip'].x - .035 and v.co.z > m.z - .075)
        T = []
        for t in me.loop_triangles:
            c = sum((me.vertices[i].co for i in t.vertices), V()) / 3; ax = abs(c.y)
            top = np.interp(ax, [0, .012, .03, .05, .066, .09], [m.z + .015, m.z + .015, m.z + .016, m.z + .030, ez - .028, ez - .02]) + cheek
            if not (chin + .003 < c.z < top) or t.normal.z < -.50 or c.x < F['ear'].x + .012 + max(0, m.z - .012 - c.z) * 1.1 or t.normal.x < -.35: continue
            if ax < .029 and m.z - .0125 < c.z < m.z + .0085: continue
            T.append(([me.vertices[i].co.copy() for i in t.vertices], t.normal.copy(), t.area))
        A = np.array([a for *_, a in T]); A /= A.sum(); st = []
        for i in R.choice(len(T), n, p=A):
            (a, b, c), nn, _ = T[i]; u, w = R.random(2); u, w = (1 - u, 1 - w) if u + w > 1 else (u, w); p = a + (b - a) * u + (c - a) * w
            d = V((-.10, .28 * (1 if p.y > 0 else -1) * min(1, abs(p.y) / .03) + R.normal(0, .18), -1)); d = (d - nn * d.dot(nn)).normalized(); L = length * R.uniform(.7, 1.25)
            st.append(self.tube([p - nn * .0005, p + d * L * .5 + nn * .0022, p + d * L + nn * (.0015 + .002 * R.random())], [r, r * .8, r * .12], 3, caps=False, up=nn))
        return self.add(role, st, mat, 'head')

    def shades(self, kind='aviator', mat='frame_dark', lens='glass_dark', w=.029, h=.024, gap=.0065, wire=.0021, role='shades', dz=0.0):
        """sunglasses that sit on the nose bridge, with arms that run along the temple to the ear"""
        F = self.face(); bv = F['bv']; zc = F['L'].z - .002 + dz; cy = gap + w; N_ = 30; self.drop('eyelashes')
        def outline(a):
            c, s = math.cos(a), math.sin(a)
            if kind == 'aviator': return c * w * (1 + .06 * s), s * h * (1 if s > 0 else 1.12) - .10 * c * h * (s < 0) * abs(s)
            e = .62; f = lambda q: math.copysign(abs(q) ** e, q); return f(c) * w * (1 + .07 * f(s)), f(s) * h + .06 * f(c) * h * (s > 0)
        curve = lambda y: -1.5 * max(0, abs(y) - .012) ** 2 * 6
        need = []
        for s in (1, -1):
            for q in (.35, .7, 1.0):
                for a in np.linspace(0, 2 * math.pi, 13)[:-1]:
                    y, z = outline(a); y = s * (cy + y * q); p = self.on(bv, y, zc + z * q, 0)
                    if p: need.append(p[0].x - curve(y))
        x0 = max(np.percentile(need, 97), self.on(bv, 0, zc + h * .35, 0)[0].x) + .0035; fr, le = [], []
        for s in (1, -1):
            P = [V((x0 + curve(cy + outline(a)[0]), s * (cy + outline(a)[0]), zc + outline(a)[1])) for a in np.linspace(0, 2 * math.pi, N_ + 1)[:-1]]
            fr.append(self.tube(P, wire, 6, closed=True, up=(1, 0, 0), flat=None if kind == 'aviator' else (wire * 1.5, wire * 1.15)))
            bm = bmesh.new(); ctr = V((x0 + curve(cy) + .0035, s * cy, zc)); rows = []
            for q in (1.0, .66, .33): rows.append([bm.verts.new(ctr.lerp(p, q) + V((.0035 * (1 - q * q) * .8, 0, 0))) for p in P])
            cv = bm.verts.new(ctr + V((.0028, 0, 0)))
            for a_, b_ in zip(rows, rows[1:]):
                for i in range(N_): bm.faces.new((a_[i], a_[(i + 1) % N_], b_[(i + 1) % N_], b_[i]))
            for i in range(N_): bm.faces.new((rows[-1][i], rows[-1][(i + 1) % N_], cv))
            bmesh.ops.recalc_face_normals(bm, faces=bm.faces); f0 = max(bm.faces, key=lambda f: f.calc_center_median().x)
            if f0.normal.x < 0: bmesh.ops.reverse_faces(bm, faces=bm.faces[:])
            le.append(bm); e = F['ear']; yo = cy + w; hz = zc + h * .55; hx = x0 + curve(yo)
            pts = [V((hx, s * (yo - .001), hz)), V((hx - .005, s * (yo + .003), hz))]
            for u in (.3, .55, .8, 1.0):
                x = hx + (e.x + .004 - hx) * u; z = hz + (e.z + .020 - hz) * u; sk = bv.ray_cast(V((x, s * .3, z)), V((0, -s, 0)))
                pts.append(V((x, s * max(abs(sk[0].y) + .0022 if sk[0] else 0, yo + .003 - .004 * u), z)))
            pts.append(pts[-1] + V((-.014, 0, -.012))); fr.append(self.tube(self.spline(pts, 3), wire * .95, 6, flat=(wire * .8, wire * 1.5) if kind != 'aviator' else None))
        fr.append(self.tube(self.spline([V((x0 - .0005, gap + .001, zc + h * .30)), V((x0 + .002, 0, zc + h * .42)), V((x0 - .0005, -gap - .001, zc + h * .30))], 5), wire, 6))
        if kind == 'aviator': fr.append(self.tube([V((x0 + curve(cy * .8), cy * .72, zc + h * .97)), V((x0 + .0005, 0, zc + h * .99)), V((x0 + curve(cy * .8), -cy * .72, zc + h * .97))], wire * .9, 6))
        self.add(role + 'F', fr, mat, 'head'); self.add(role + 'L', le, lens, 'head')

    def cup(self, p, n, up, r=.036, t=.022):
        """one ear cup at p, its flat outside facing n: (shell, pad, trim)"""
        n = V(n).normalized(); u = (V(up) - n * n.dot(V(up))).normalized(); w = u.cross(n); M = Matrix((w, u, n)).transposed().to_4x4(); M.translation = V(p)
        sh = self.ell((0, 0, 0), (r, r * 1.14, t * .62), seg=28)
        for v in sh.verts: v.co.z = max(-.002, min(t * .46, v.co.z * 1.25))
        pad = self.ring((0, 0, -.007), r * .70, .0085, seg=26)
        for v in pad.verts: v.co.y *= 1.14
        tr = self.cyl((0, 0, t * .40), (0, 0, t * .52), r * .50, r * .46, 24)
        for b in (sh, pad, tr): b.transform(M)
        return sh, pad, tr

    def shell(self, role, mat, where, off=.002, bone='head'):
        """a layer over part of the skin: where = function(centre, normal) of a face"""
        me = self.o('body').data; bm = bmesh.new(); bm.from_mesh(me); near = [f for f in bm.faces if where(f.calc_center_median(), f.normal) or any(where(v.co, v.normal) for v in f.verts)]; bmesh.ops.subdivide_edges(bm, edges=list({e for f in near for e in f.edges}), cuts=2, use_grid_fill=True); bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4]); bm.normal_update(); n = {v: v.normal.copy() for v in bm.verts}
        bmesh.ops.delete(bm, geom=[f for f in bm.faces if not where(f.calc_center_median(), f.normal)], context='FACES')
        for v in bm.verts: v.co += n[v] * (off if not v.is_boundary else .0003)
        for l in list(bm.verts.layers.deform): bm.verts.layers.deform.remove(l)
        return self.add(role, [bm], mat, bone)

    def mane(self, mat, line, thick, flow, n=520, length=.075, w=.0040, t=.0022, wave=None, lift=.0016, grey=None, seed=6, keep=lambda p: True, base=None, lo=.35, dense=None, m=8):
        """a full head of hair: a smooth volume over the scalp, covered in fine tapered locks that follow a direction field.
        line(p) = metres above the hairline (negative = skin); thick(p) = depth of the volume; flow(p) = direction the hair is combed in;
        wave(p, s) = sideways swing; grey = (material, chance(p)). Replaces the pack's hair."""
        F = self.face(); O = V((F['hx'] - .008, 0, F['L'].z + .015)); bv = F['bv']; nu, nv = 112, 60; T = np.linspace(0, 2 * math.pi, nu + 1)[:-1]; Ph = np.linspace(-math.radians(78), math.pi / 2, nv); G = np.full((nv, nu), np.nan)
        D = [[V((math.cos(p) * math.cos(t), math.cos(p) * math.sin(t), math.sin(p))) for t in T] for p in Ph]     # the scalp as a round height map, so holes in the skin under the hair don't matter
        for a in range(nv):
            for b in range(nu):
                h = bv.ray_cast(O + D[a][b] * .32, -D[a][b], .29)
                if h[0] is not None and h[1].dot(D[a][b]) > .1: G[a, b] = (h[0] - O).length
        bad = np.isnan(G); G[bad] = np.nanmean(G)
        def blur(Q): P = np.vstack([Q[:1], Q, np.roll(Q[-1:], nu // 2, 1)]); return (P[:-2] + P[2:] + np.roll(Q, 1, 1) + np.roll(Q, -1, 1)) / 4
        for _ in range(600): G[bad] = blur(G)[bad]
        for _ in range(3): G = .5 * G + .5 * blur(G)
        H = np.zeros_like(G)
        for a in range(nv):
            for b in range(nu): p = O + D[a][b] * G[a, b]; h = line(p); u = max(0, min(1, h / .026)); H[a, b] = thick(p) * (1 - (1 - u) ** 2.2) if h > 0 else -.004
        for _ in range(2): H = np.where(H > 0, .5 * H + .5 * blur(H), H)
        bm = bmesh.new(); vs = [[bm.verts.new(O + D[a][b] * (G[a, b] + H[a, b])) for b in range(nu)] for a in range(nv - 1)]; tp = bm.verts.new(O + V((0, 0, 1)) * (G[-1] + H[-1]).mean()); ok = [[line(O + D[a][b] * G[a, b]) > -.006 for b in range(nu)] for a in range(nv - 1)]
        for a in range(nv - 2):
            for b in range(nu):
                c = (b + 1) % nu
                if ok[a][b] and ok[a][c] and ok[a + 1][b] and ok[a + 1][c]: bm.faces.new((vs[a][b], vs[a][c], vs[a + 1][c], vs[a + 1][b]))
        for b in range(nu): bm.faces.new((vs[-1][b], vs[-1][(b + 1) % nu], tp))
        bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
        bm.normal_update(); tree = BVHTree.FromBMesh(bm); F_ = [(f.calc_center_median(), f.normal.copy(), f.calc_area()) for f in bm.faces]; self.drop('hair'); self.add('hair', bm, base or mat, 'head')
        F_ = [q for q in F_ if line(q[0]) > .001 and keep(q[0])]; A = np.array([q[2] * (2.2 if line(q[0]) < .014 else 1) * (dense(q[0]) if dense else 1) for q in F_]); A /= A.sum(); R = np.random.default_rng(seed); out = [[], []]
        for i in R.choice(len(F_), n, p=A):
            p, nn, _ = F_[i]; L = length(p) if callable(length) else length; L *= R.uniform(.7, 1.25); P, U = [], []; s_ = 0; p = p + V(R.normal(0, .002, 3)); j_ = R.normal(0, .10)
            for c in range(m + 1):
                q, nn, _, d = tree.find_nearest(p)
                if q is None or d > .03 and c: break
                U.append(nn.copy()); P.append(q.copy()); f = V(flow(q)); f = f - nn * f.dot(nn)
                if f.length < 1e-4: break
                f.normalize(); x = nn.cross(f); a = j_ + (wave(q, s_) if wave else 0); p = q + (f * math.cos(a) + x * math.sin(a)) * L / m; s_ += L / m
                if line(p) < -.010: break
            k = len(P) - 1
            if k < min(4, m): continue
            for _ in range(2): P = P[:1] + [(a + b * 2 + c) / 4 for a, b, c in zip(P, P[1:], P[2:])] + P[-1:]
            hi = R.uniform(lo, 1.5) * lift; Q = [p + u * (hi * math.sin(math.pi * min(1, .10 + .90 * c / k)) ** .7 - t * .5 * (c == 0 or c == k)) for c, (p, u) in enumerate(zip(P, U))]; ww = w * R.uniform(.65, 1.3); b = bmesh.new(); rows = []
            for c, (p, u) in enumerate(zip(Q, U)):
                g = (Q[min(k, c + 1)] - Q[max(0, c - 1)]).normalized(); u = (u - g * u.dot(g)).normalized(); x = g.cross(u); r = c / k; e = min(1, .30 + r * 4) * (1 - .92 * max(0, (r - .45) / .55) ** 1.7)
                rows.append([b.verts.new(p + x * math.cos(a) * ww * e + u * math.sin(a) * t * (.35 + .65 * e)) for a in np.linspace(-.5, math.pi + .5, 5)])
            [b.faces.new((x[j], x[j + 1], y[j + 1], y[j])) for x, y in zip(rows, rows[1:]) for j in range(4)]; b.normal_update()        # the underside is never seen, so it is left open
            if sum(f.normal.dot(f.calc_center_median() - O) for f in b.faces) < 0: bmesh.ops.reverse_faces(b, faces=b.faces[:])
            out[1 if grey and R.random() < grey[1](Q[k // 2]) else 0].append(b)
        self.add('strands', out[0], mat, 'head')
        if out[1]: self.add('strandsGrey', out[1], grey[0], 'head')
        return tree

    def natural(self, flow, dense=None, up=1.0):
        """the same combing for everyone at the edges: up and back off the forehead, down the sideburns"""
        F = self.face(); e, ez, fx = F['ear'], F['L'].z, F['L'].x
        def f(p):
            d = V(flow(p)); u = max(0, min(1, (p.x - fx + .035) / .025)) * (p.z > ez + .035); d = d.lerp(V((-.6, d.y * .5, 1.1)), u * up); b = max(0, min(1, (ez + .034 - p.z) / .016)) * (p.x > e.x + .004); return d.lerp(V((-.15, 0, -1)), b)
        return f, lambda p: (3.5 if p.z < ez + .034 and p.x > e.x + .004 else 1.8 if p.x > fx - .035 else 1) * (dense(p) if dense else 1)

    def hairline(self, front=.058, temple=.042, burn=-.018, over=.036, nape=-.036, widow=.006):
        """metres above a natural hairline: across the forehead, round the temples, over the ears and down to the nape"""
        F = self.face(); e = F['ear']; ez = F['L'].z; xs = [-.060, -.026, -.014, .000, .013, .018, .030, .042, .054, .080]
        zs = [e.z + nape, e.z + nape, e.z + .012, e.z + over, e.z + over - .004, ez + burn, ez + burn + .008, ez + temple - .010, ez + front - .004, ez + front]
        return lambda p: p.z - float(np.interp(p.x - e.x, xs, zs)) + (widow * max(0, 1 - abs(p.y) / .018) - (.006 * max(0, 1 - abs(abs(p.y) - .040) / .016)) if p.x - e.x > .045 else 0)

    def headphones(self, neck=True, cup='trigger_red', band='camera_black', trim='case_black'):
        S, Pd, Tr = [], [], []
        if neck:                                               # round the neck: cups lie on the collar, the band rests on the shoulders behind
            nb = self.b('neck_01'); bv = self.cloth_bvh('body', 'outfit', 'jacket'); ends = []; bo = self.cloth_bvh('outfit', 'jacket')
            for s in (1, -1):
                p, n = self.on(bv, s * .066, nb.z - .030, .013); n = (n + V((.35, 0, .1))).normalized(); a, b, c = self.cup(p, n, (0, -s * .25, 1), .034, .024); S.append(a); Pd.append(b); Tr.append(c); ends.append((p, n))
            A = []
            for a in np.linspace(math.radians(100), math.radians(260), 13):
                h = bo.ray_cast(V((nb.x + math.cos(a) * .094, math.sin(a) * .096, nb.z + .09)), V((0, 0, -1)), .2); A.append(V((nb.x + math.cos(a) * .096, math.sin(a) * .098, (h[0].z if h[0] else nb.z) + .0055)))
            for _ in range(3): A = [A[0]] + [V((q.x, q.y, max(q.z, (p.z + r.z) / 2))) for p, q, r in zip(A, A[1:], A[2:])] + [A[-1]]
            tip = lambda e, s: e[0] - e[1] * .003 + V((-.004, s * .037, .010))
            m = lambda e, s, q: tip(e, s).lerp(q, .5) + V((0, s * .014, .010)); arc = self.spline([ends[0][0] - ends[0][1] * .004, tip(ends[0], 1), m(ends[0], 1, A[0])] + A + [m(ends[1], -1, A[-1]), tip(ends[1], -1), ends[1][0] - ends[1][1] * .004], 4)
            for i, p in enumerate(arc[4:-4]):                                       # never through the lapels
                q, n, _, d = bo.find_nearest(p)
                if q and d < .03 and (p - q).dot(n) < .0055: arc[i + 4] = q + n * .0055
            for _ in range(2): arc = arc[:1] + [(a + b * 2 + c) / 4 for a, b, c in zip(arc, arc[1:], arc[2:])] + arc[-1:]
            self.add('hpCups', S, cup, 'spine_03'); self.add('hpPads', Pd + [self.tube(arc, .009, 8, flat=(.0042, .0105), up=(0, 0, 1))], band, 'spine_03'); self.add('hpTrim', Tr, trim, 'spine_03'); return
        F = self.face(); e = F['ear']; hv = self.cloth_bvh('body', 'hair'); c = V((e.x + .002, 0, e.z)); r = []
        A = np.linspace(-math.pi / 2, math.pi / 2, 33); co = c + V((0, 0, .02))
        for a in A:
            d = V((-.12 * math.cos(a), math.sin(a), math.cos(a))).normalized(); m = 0
            for dx in (-.012, 0, .012):
                h = hv.ray_cast(co + V((dx, 0, 0)) + d * .4, -d, .39)
                if h[0]: m = max(m, (h[0] - co).length)
            r.append((d, m))
        x = [q for _, q in r]; x = [max(x[max(0, i - 1):i + 2]) for i in range(33)]; x = [np.mean(x[max(0, i - 2):i + 3]) + .0045 for i in range(33)]; y = e.y - .002
        for s in (1, -1):
            a, b, t = self.cup(c + V((0, s * (y + .004), 0)), (0, s, .06), (0, 0, 1), .038, .030); S.append(a); Pd.append(b); Tr.append(t)
        arc = [co + d * q for (d, _), q in zip(r, x)]; arc = [V((c.x, -y - .012, c.z + .01))] + [p for p in arc if p.z > c.z + .045] + [V((c.x, y + .012, c.z + .01))]
        self.add('hpCups', S, cup, 'head'); self.add('hpPads', Pd + [self.tube(self.spline(arc, 2), .01, 8, flat=(.0125, .0040), up=(0, -1, 0))], band, 'head'); self.add('hpTrim', Tr, trim, 'head')

    def over(self, y, a0, a1, off=.006, n=48, roles=('outfit', 'jacket'), zc=None):
        """a line that lies on the clothes from the front (angle a0) over the shoulder to the back (a1), degrees; y = function of 0..1"""
        bv = self.cloth_bvh(*roles); c0 = V((self.b('spine_03').x - .005, 0, (zc or self.b('spine_02').z))); L = []
        for i in range(n):
            u = i / (n - 1); a = math.radians(a0 + (a1 - a0) * u); d = V((math.cos(a), 0, math.sin(a))); o = c0 + V((0, y(u), 0)); r = .42; h = bv.ray_cast(o + d * r, -d, r)
            if h[0]: L.append(h[0] + d * off)
        for _ in range(4): L = [L[0]] + [(a + b * 2 + c) / 4 for a, b, c in zip(L, L[1:], L[2:])] + [L[-1]]
        for w in (1, 0):
            for i, p in enumerate(L):
                q, m, _, d = bv.find_nearest(p)
                if q and (p - q).dot(m) < off: L[i] = q + m * off
            if w: L = [L[0]] + [(a + b * 2 + c) / 4 for a, b, c in zip(L, L[1:], L[2:])] + [L[-1]]
        return L

    def trunk(self, like, arms=1.0):
        """weights copied from the clothes, but only the trunk's bones: straps don't swing with the arms"""
        src = self.o(like); kd = KDTree(len(src.data.vertices)); [kd.insert(v.co, v.index) for v in src.data.vertices]; kd.balance(); gn = {g.index: g.name for g in src.vertex_groups}; top = self.b('upperarm_l').z - (.035 if arms == 1 else 9)      # on top of the shoulder they do follow the sleeve head
        def w(co):
            d = {}
            for _, i, r in kd.find_n(co, 4):
                for g in src.data.vertices[i].groups:
                    if gn[g.group].startswith(('spine', 'pelvis', 'clavicle')) or co.z > top: d[gn[g.group]] = d.get(gn[g.group], 0) + g.weight * (1 if gn[g.group].startswith(('spine', 'pelvis', 'clavicle')) else arms) / (r + .004)
            return d or {'spine_03': 1}
        return w

    def text(self, txt, size, grid=0):
        """flat lettering in the xy plane, centred on the origin"""
        cu = bpy.data.curves.new('w', 'FONT'); cu.body = txt; cu.size = size; cu.align_x = 'CENTER'; cu.align_y = 'CENTER'; cu.resolution_u = 4; cu.font = bpy.data.fonts.load('/home/claude/art/phase0/ui/fonts/Oswald-700.ttf', check_existing=True)
        ob = bpy.data.objects.new('w', cu); bpy.context.scene.collection.objects.link(ob); bpy.context.view_layer.update(); me = bpy.data.meshes.new_from_object(ob.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(ob); bm = bmesh.new(); bm.from_mesh(me)
        if grid:
            for i in range(-30, 31):
                for no in ((1, 0, 0), (0, 1, 0)): bmesh.ops.bisect_plane(bm, geom=list(bm.verts) + list(bm.edges) + list(bm.faces), plane_co=V(no) * i * grid, plane_no=no)
        bmesh.ops.triangulate(bm, faces=bm.faces[:]); return bm

    def slab(self, pts, t, bev=.006, y=0.0):
        """a flat outline [(x, z)] with thickness t along y and softened edges"""
        bm = bmesh.new(); a = [bm.verts.new((x, y - t / 2, z)) for x, z in pts]; b = [bm.verts.new((x, y + t / 2, z)) for x, z in pts]; n = len(pts)
        f1, f2 = bm.faces.new(a), bm.faces.new(b[::-1]); [bm.faces.new((a[i], b[i], b[(i + 1) % n], a[(i + 1) % n])) for i in range(n)]
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        if bev: bmesh.ops.bevel(bm, geom=list(f1.edges) + list(f2.edges), offset=bev, segments=3, profile=.5, affect='EDGES')
        return bm

    def held(self, parts, palm=False):
        """what the left hand holds: parts modelled upright round the grip point (0, 0, 0), x = away from the holder; bag.py puts it in the hand"""
        obs = []
        for i, (b, m) in enumerate(parts):
            o = self.raw(f'{self.NAME}_h{i}', b); self.paint(o, m); obs.append(o)
            for p in o.data.polygons: p.use_smooth = True
            o.data.set_sharp_from_angle(angle=math.radians(40))
        bpy.ops.object.select_all(action='DESELECT')
        for o in obs: o.select_set(True)
        bpy.context.view_layer.objects.active = obs[0]; bpy.ops.object.join(); o = obs[0]; o.name = f'{self.NAME}_HeldL'; o.parent = self.arm; o.modifiers.new('Armature', 'ARMATURE').object = self.arm
        o.vertex_groups.new(name='hand_l').add(list(range(len(o.data.vertices))), 1.0, 'REPLACE'); o['palm'] = palm; return o

    def fuzz(self, role, n, mat, length=.012, w=.0032, seed=2, skip=None, comb=(-.35, 0, -1)):
        """short fur: single leaning blades that borrow the normal of the surface under them, so they soften the outline without glittering"""
        o = self.o(role); me = o.data; me.calc_loop_triangles(); R = np.random.default_rng(seed); T = [t for t in me.loop_triangles if not (skip and skip(sum((me.vertices[i].co for i in t.vertices), V()) / 3))]
        A = np.array([t.area for t in T]); A /= A.sum(); bm = bmesh.new(); NR = []
        for i in R.choice(len(T), n, p=A):
            t = T[i]; a, b, c = (me.vertices[j].co for j in t.vertices); u, v = R.random(2); u, v = (1 - u, 1 - v) if u + v > 1 else (u, v); p = a + (b - a) * u + (c - a) * v; nn = t.normal
            d = V(comb) + V(R.normal(0, .35, 3)); d = (d - nn * d.dot(nn)).normalized(); s = d.cross(nn).normalized(); L = length * R.uniform(.7, 1.3); q = [bm.verts.new(x) for x in (p - s * w - nn * .001, p + s * w - nn * .001, p + d * L + nn * L * .13)]
            f = bm.faces.new(q); f.normal_update()
            if f.normal.dot(nn) < 0: f.normal_flip()
            NR += [nn.copy()] * 3
        ob = self.add(role + 'Fuzz', bm, mat, like=role); ob.data.normals_split_custom_set_from_vertices(NR); return ob


# ---------------------------------------------------------------- the seven
def sil(name_pts, n=6):
    """closed smooth outline through (x, z) points"""
    P = [V((x, 0, z)) for x, z in name_pts]; P = [P[-1]] + P + [P[0], P[1]]; out = []
    for i in range(1, len(P) - 2):
        a, b, c, d = P[i - 1:i + 3]
        for k in range(n): t = k / n; q = .5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3); out.append((q.x, q.z))
    return out


def rusty(k):
    F = k.face(); e = F['ear']; part = .030; top = F['top']                       # combed back from a side parting, greying at the temples
    def flow(p):
        b = max(0, min(1, (e.x + .02 - p.x) / .07)); s = math.tanh((p.y - part) / .018); sd = min(1, abs(p.y) / .07); return (-1 + .5 * b, s * (.55 if p.z > F['L'].z + .07 else .05), -.15 - .55 * sd - 1.6 * b)
    k.mane('fabric_cotton__7F411D', k.hairline(), lambda p: .009 + .017 * max(0, min(1, (p.z - F['L'].z - .040) / .05)) * (1 if p.x > e.x - .03 else .6) - .006 * max(0, 1 - abs(p.y - part) / .010) * (p.x > e.x - .02 and p.z > F['L'].z + .06) - .0060 * (p.z < F['L'].z + .030 and p.x > e.x + .004) - .006 * max(0, min(1, (e.z + .03 - p.z) / .06)),
           k.natural(flow)[0], n=900, length=lambda p: .080 if p.z > F['L'].z + .034 or p.x < e.x else .035, w=.0046, t=.0024, lift=.0024, base='fabric_cotton__74391A', grey=('fabric_cotton__84502F', lambda p: .55 * max(0, min(1, (F['L'].z + .064 - p.z) / .040)) * max(0, min(1, (p.x - e.x + .050) / .040))), dense=k.natural(flow, lambda p: 2.5 if abs(p.y - part) < .02 and p.z > F['L'].z + .05 else 1)[1])
    k.brows('fabric_cotton__7A3E1C', guide=((.016, .0195), (.026, .0265), (.037, .0290), (.050, .0260))); k.vest(); k.drop('eyelashes')
    k.tufts([(-.004, .0106), (.012, .0108), (.024, .0075), (.035, .0035), (.045, .0060), (.054, .0150)], [.0062, .0070, .0066, .0048, .0026, .0010], 'fabric_cotton__7A3E1C', n=85, r=.0016, thick=.0058)
    k.headphones(True, cup='trigger_red')
    k.held([([k.cyl((0, 0, -.075), (0, 0, .062), .0115, .015, 16), k.cyl((0, 0, .060), (0, 0, .072), .021, .021, 18)], 'case_black'),                         # an outside-broadcast microphone with a station cube
            ([k.box((0, 0, .046), (.050, .050, .044), .005)], 'trigger_red'), ([k.box((sx * .0252, 0, .046 + dz), (.0012, .034, .006), .0004) for sx in (1, -1) for dz in (-.009, .009)] + [k.box((0, sy * .0252, .046 + dz), (.034, .0012, .006), .0004) for sy in (1, -1) for dz in (-.009, .009)], 'cream'),
            ([k.ell((0, 0, .100), (.027, .027, .031), seg=22)], 'rubber_grey'), ([k.ring((0, 0, .098), .0272, .0022, seg=24)], 'camera_chrome')])
    c = H0 + V((0, 0, -.215)); g = 'plastic_char__D8CDB4'                       # boombox
    k.prop([([k.box(c, (.46, .13, .25), .018)], 'case_black'), ([k.box(c + V((0, -.066, .075)), (.40, .008, .06), .003), k.box(c + V((0, -.067, -.03)), (.13, .01, .11), .004)], g),
            ([k.cyl(c + V((s * .15, -.06, -.03)), c + V((s * .15, -.074, -.03)), .075, .07, 28) for s in (1, -1)], 'camera_chrome'),
            ([k.cyl(c + V((s * .15, -.072, -.03)), c + V((s * .15, -.077, -.03)), .06, .05, 28) for s in (1, -1)] + [k.box(c + V((0, -.073, -.03)), (.10, .004, .05), .002)], 'glass_dark'),
            ([k.box(c + V((-.15 + .05 * i, 0, .13)), (.032, .03, .016), .003) for i in range(7)] + [k.cyl(c + V((.17, -.066, .075)), c + V((.17, -.084, .075)), .016, seg=16)], 'trigger_red'),
            ([k.tube(k.spline([c + V((-.19, 0, .11)), H0 + V((-.17, 0, -.02)), H0 + V((-.13, 0, 0)), H0, H0 + V((.13, 0, 0)), H0 + V((.17, 0, -.02)), c + V((.19, 0, .11))], 5), .0115), k.cyl(c + V((.2, .046, .131)), c + V((-.16, .046, .131)), .003, .0026, 8), k.ell(c + V((-.165, .046, .131)), .0045, seg=8)], 'camera_chrome')])


def skirt_follow(k, keep=.10, smooth=16):
    """the skirt moves with the thigh under it (or the leg comes through the cloth), and the leg inside it is removed"""
    o, bd = k.o('outfit'), k.o('body'); me = o.data; zp = k.b('pelvis').z; bm = bmesh.new(); bm.from_mesh(me)      # the skirt is coarse: a finer one bends instead of folding
    es = [e for e in bm.edges if all(v.co.z < zp + .06 and abs(v.co.y) < .27 for v in e.verts)]; bmesh.ops.subdivide_edges(bm, edges=es, cuts=2, use_grid_fill=True, smooth=.6); bm.to_mesh(me); bm.free(); kd = KDTree(len(bd.data.vertices)); [kd.insert(v.co, v.index) for v in bd.data.vertices]; kd.balance()
    gb = {g.index: g.name for g in bd.vertex_groups}; go = {g.index: g.name for g in o.vertex_groups}; leg = lambda n: n.startswith(('thigh', 'calf', 'pelvis'))
    arm = lambda v: any(go[g.group].startswith(('upperarm', 'lowerarm', 'hand')) and g.weight > .05 for g in v.groups)
    sk = [v.index for v in me.vertices if v.co.z < zp + .02 and not arm(v)]; hem = min(me.vertices[i].co.z for i in sk); S = set(sk)
    W = {i: {go[g.group]: g.weight for g in me.vertices[i].groups} for i in sk}; new = {}
    for i in sk:
        d = {}
        for _, j, r in kd.find_n(me.vertices[i].co, 6):
            for g in bd.data.vertices[j].groups:
                if leg(gb[g.group]): n_ = gb[g.group].replace('calf', 'thigh'); d[n_] = d.get(n_, 0) + g.weight / (r + .004)           # the hem hangs from the thigh, never from the shin
        t = sum(d.values()) or 1; f = max(0, min(1, (zp - .10 - me.vertices[i].co.z) / .12)); new[i] = {n: f * d.get(n, 0) / t + (1 - f) * W[i].get(n, 0) for n in set(d) | set(W[i])}
    nb = {i: [] for i in sk}
    for e in me.edges:
        a, b = e.vertices
        if a in S and b in S: nb[a].append(b); nb[b].append(a)
    for _ in range(smooth):
        q = {}
        for i in sk:
            d = {n: x * .5 for n, x in new[i].items()}
            for j in nb[i]:
                for n, x in new[j].items(): d[n] = d.get(n, 0) + x * .5 / len(nb[i])
            q[i] = d if nb[i] else new[i]
        new = q
    for i, d in new.items():                                                       # near the middle both legs pull equally, so the back vent stays shut and the front doesn't step
        m = max(0, 1 - abs(me.vertices[i].co.y) / (.10 if me.vertices[i].normal.x < 0 else .03)); t = d.get('thigh_l', 0) + d.get('thigh_r', 0)
        if m and t: d['thigh_l'] = d.get('thigh_l', 0) * (1 - m) + t * .5 * m; d['thigh_r'] = t - d['thigh_l']
    for i in sk:
        v = me.vertices[i]; v.co += v.normal * .008 * max(0, min(1, (zp - .10 - v.co.z) / .12)) * (1 if v.normal.x > -.2 else .5)
    for i, d in new.items():
        d = dict(sorted(d.items(), key=lambda q: -q[1])[:4]); t = sum(d.values())
        for g in o.vertex_groups: g.remove([i])
        for n, x in d.items(): (o.vertex_groups.get(n) or o.vertex_groups.new(name=n)).add([i], x / t, 'REPLACE')
    for v in me.vertices:                                                          # at most four bones a vertex, also where the finer mesh blended them
        gs = sorted(((g.group, g.weight) for g in v.groups), key=lambda q: -q[1])
        if len(gs) > 4: t = sum(w for _, w in gs[:4]); [o.vertex_groups[g].remove([v.index]) for g, _ in gs[4:]]; [o.vertex_groups[g].add([v.index], w / t, 'REPLACE') for g, w in gs[:4]]
    bm = bmesh.new(); bm.from_mesh(bd.data); lim = zp - .02
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if hem + keep < f.calc_center_median().z < lim and abs(f.calc_center_median().y) < .26 and all(gb[g] .startswith(('thigh', 'calf', 'pelvis', 'spine')) for v in f.verts for g in v[bm.verts.layers.deform.active].keys())], context='FACES')
    bm.normal_update()
    for v in bm.verts:                                                                # the leg slims a little just inside the hem
        if hem - .04 < v.co.z < lim and abs(v.co.y) < .26: v.co -= v.normal * .020 * min(1, (v.co.z - hem + .04) / .05)
    bm.to_mesh(bd.data); bm.free()


def apron(k, hem=.10, cell=.0185, red='C2493C', mid='E0A296', pale='F4EADA'):
    """a gingham pinafore apron laid over the front of the clothes, with straps, a waistband and a bow"""
    bv = k.cloth_bvh('outfit', 'jacket') if k.o('jacket') else k.cloth_bvh('outfit'); s1, s3, pel, nk = k.b('spine_01'), k.b('spine_03'), k.b('pelvis'), k.b('neck_01'); cx = pel.x; wz = s1.z + .015
    z0 = min(v.co.z for v in k.o('outfit').data.vertices) + hem; z1 = s3.z + .085; nz = int((z1 - z0) / cell); da = cell / .185; na = int(1.12 / da); R = np.zeros((nz + 1, 2 * na + 1)); Z = [z0 + (z1 - z0) * i / nz for i in range(nz + 1)]
    for i, z in enumerate(Z):
        for j in range(-na, na + 1):
            d = V((math.cos(j * da), math.sin(j * da), 0)); h = bv.ray_cast(V((cx, 0, z)) + d * .29, -d, .29); R[i, j + na] = (h[0] - V((cx, 0, z))).length if h[0] else np.nan
    R = np.where(np.isnan(R), np.nanmedian(R, 1, keepdims=True), R); P = np.pad(R, 1, 'edge'); R = np.max([P[1 + a:nz + 2 + a, 1 + b:2 * na + 2 + b] for a in (-1, 0, 1) for b in (-1, 0, 1)], 0)
    for _ in range(3): P = np.pad(R, 1, 'edge'); R = (P[:-2, 1:-1] + P[2:, 1:-1] + P[1:-1, :-2] + P[1:-1, 2:] + 4 * P[1:-1, 1:-1]) / 8
    R += .007; pt = lambda i, j: V((cx + math.cos(j * da) * R[i, j + na], math.sin(j * da) * R[i, j + na], Z[i])); bib = max(4, int(.108 / cell))
    sides = {}
    for i in range(nz):
        for j in range(-na, na):
            if Z[i] > wz and not -bib <= j < bib: continue
            m = (i % 2) + (j % 2); bm = sides.setdefault(m, bmesh.new()); bm.faces.new([bm.verts.new(pt(a, b)) for a, b in ((i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j))])
    for m, h in ((0, pale), (1, mid), (2, red)):
        bmesh.ops.remove_doubles(sides[m], verts=sides[m].verts[:], dist=1e-5); sides[m].normal_update()
        k.add(f'apron{m}', sides[m], f'fabric_cotton__{h}', like='outfit')
    ring = []
    for a in np.linspace(0, 2 * math.pi, 49)[:-1]: d = V((math.cos(a), math.sin(a), 0)); h = bv.ray_cast(V((cx, 0, wz)) + d * .29, -d, .29); ring.append((h[0] - V((cx, 0, wz))).length if h[0] else .15)
    ring = [sorted((ring[i - 1], ring[i], ring[(i + 1) % 48]))[1] for i in range(48)]; iw = int(round((wz - z0) / (z1 - z0) * nz)); ring = [max(r, float(R[iw, int(round(a / da)) + na]) + .001) if abs(a) < na * da else r for r, a in zip(ring, [(t + math.pi) % (2 * math.pi) - math.pi for t in np.linspace(0, 2 * math.pi, 49)[:-1]])]; ring = [(ring[i - 1] + ring[i] + ring[(i + 1) % 48]) / 3 + .0045 for i in range(48)]; B = [V((cx + math.cos(a) * r, math.sin(a) * r, wz)) for a, r in zip(np.linspace(0, 2 * math.pi, 49)[:-1], ring)]
    ed = []; tr = [k.tube(B, .02, 8, closed=True, flat=(.0035, .017), up=(0, 0, 1))]; bk = B[24] + V((-.012, 0, 0))
    tr += [k.ell(bk, (.012, .016, .015), seg=12)] + [k.tube(k.spline([bk, bk + V((-.014, s * .045, .030)), bk + V((-.010, s * .082, .004)), bk + V((-.012, s * .045, -.022)), bk], 6), .012, 8, flat=(.003, .013), up=(1, 0, 0)) for s in (1, -1)]
    tr += [k.tube(k.spline([bk, bk + V((-.010, s * .022, -.07)), bk + V((-.006, s * .045, -.16))], 5), .012, 8, flat=(.0025, .013), up=(1, 0, 0)) for s in (1, -1)]
    lift = lambda p: p + (p - V((cx, 0, p.z))).normalized() * .0025; edge = [pt(i, -na) for i in range(nz, 0, -1) if Z[i] <= wz] + [pt(0, j) for j in range(-na, na + 1)] + [pt(i, na) for i in range(1, nz + 1) if Z[i] <= wz]; ed.append(k.tube([lift(p) for p in edge], .007, 8, flat=(.0072, .0022), up=(0, 0, 1)))
    for s in (1, -1): tr.append(k.tube([lift(pt(i, s * bib)) for i in range(nz + 1) if Z[i] > wz], .006, 8, flat=(.0062, .0022), up=(0, 1, 0)))
    it = nz; top = [pt(it, j) for j in range(-bib, bib + 1)]; tr.append(k.tube([p + V((.002, 0, 0)) for p in top], .01, 8, flat=(.003, .010), up=(0, 0, 1)))
    zc = k.b('spine_02').z; p = pt(it, bib - 1); a0 = math.degrees(math.atan2(p.z - zc, p.x - k.b('spine_03').x + .005)); a1 = 180 + math.degrees(math.atan2(zc - wz, .11))
    for s in (1, -1):                                                          # straps over the shoulders, crossed behind, into the waistband
        L = k.over(lambda u: s * (p.y + (.088 - p.y) * min(1, u / .35) if u < .35 else .088 if u < .52 else .088 - .135 * min(1, (u - .52) / .40)), a0, a1, .0055); L[0] = V((p.x + .002, s * p.y, p.z)); tr.append(k.tube(L, .01, 8, flat=(.0105, .0024), up=(1, 0, .2)))
    k.add('apronEdge', ed, f'fabric_cotton__{red}', like='apron0'); k.add('apronTrim', tr, f'fabric_cotton__{red}', weights=k.trunk('outfit')); return z1


def marge(k):
    skirt_follow(k); k.drop('earrings', 'eyelashes'); z1 = apron(k)
    bv = k.cloth_bvh('outfit', 'jacket', 'body', 'apron0', 'apron1', 'apron2'); p, n = k.on(bv, .094, z1 + .022, .006); n = (n + V((.8, 0, 0))).normalized()
    q = V((1, 0, 0)).rotation_difference(n).to_matrix().to_4x4(); M = Matrix.Translation(p) @ q; pet = []
    for i in range(18):
        a = 2 * math.pi * i / 18; pet.append(k.ell((0, math.cos(a) * .029, math.sin(a) * .029), (.0045, .0085, .0075), (a, 0, 0), 10))
    inner = [k.ring((.003, 0, 0), .020, .0032, axis=(1, 0, 0), start=(0, 1, 0))]; mid = [k.cyl((.0, 0, 0), (.009, 0, 0), .0185, .017, 22)]
    one = [k.box((.0100, 0, 0), (.0025, .0045, .019), .001), k.box((.0100, 0, -.0095), (.0025, .011, .0035), .001), k.box((.0100, -.0035, .0068), (.0025, .0062, .0035), .001)]
    tails = [k.tube([V((0, s * .004, -.020)), V((.002, s * .011, -.050)), V((-.001, s * .019, -.082))], .009, 8, flat=(.0095, .0016), up=(1, 0, 0)) for s in (1, -1)]
    for b in pet + inner + mid + one + tails: b.transform(M)
    k.add('ribbon', pet + tails, 'plastic_char__1F4FA8', 'spine_03'); k.add('ribbonIn', inner + mid, 'cream', 'spine_03'); k.add('ribbonOne', one, 'gold', 'spine_03')
    def pie(c, R):
        tin = [k.cyl(c + V((0, 0, -.030)), c, R * .80, R * .985, 32), k.ring(c + V((0, 0, .001)), R * 1.005, .0032, seg=36)]; fil = k.ell(c + V((0, 0, .002)), (R * .92, R * .92, .014), seg=30); hz = lambda x, y: .0135 * math.sqrt(max(0, 1 - (x * x + y * y) / (R * .92) ** 2)); L = []
        for u in (-.62, -.31, 0, .31, .62):
            for ax in (0, 1):
                w = math.sqrt(1 - u * u) * R * .92; T = np.linspace(-w, w, 15); lift = lambda i, ax=ax, u=u: .0028 + .0013 * math.cos(i * 1.75 + (math.pi if ax else 0) + round(u / .31) * math.pi)
                L.append(k.tube([c + (V((u * R, t, 0)) if ax else V((t, u * R, 0))) + V((0, 0, hz(u * R, t) + lift(i))) for i, t in enumerate(T)], .006, 6, flat=(.0078, .0024), up=(0, 0, 1)))
        cr = [k.ell(c + V((math.cos(a) * R * .965, math.sin(a) * R * .965, .005)), (.0095, .0125, .0075), (0, 0, a), 10) for a in np.linspace(0, 2 * math.pi, 31)[:-1]]
        return [(tin, 'camera_chrome'), ([fil], 'plastic_char__8E2A2E'), (L + cr, 'plastic_char__D9A45C')]
    F = k.face(); k.brows('fabric_cotton__9A928A', h=(.0026, .0031, .0026, .0008), r=.0009); k.vest('cream');
    e = F['ear']; O = V((F['hx'], 0, F['L'].z + .02)); ez = F['L'].z                     # a fresh set: short, full, brushed back in soft waves that line up
    bump = lambda p: .0042 * math.sin((p.x - e.x) * 150 + 9 * abs(p.y) + 1.2 * math.sin(p.y * 60)) if p.z > ez + .03 else .0042 * math.sin(p.z * 165 + p.x * 40)
    fl = k.natural(lambda p: (-.45 if p.x > e.x - .03 else -.3, 1.5 * math.tanh((p.y - .022) / .016) if p.x > e.x + .02 else 1.1 * p.y / .07, -.2 - 1.3 * max(0, min(1, (e.x + .01 - p.x) / .06)) - .6 * abs(p.y) / .07), lambda p: 2.2 if abs(p.y - .022) < .016 and p.x > e.x else 1, up=0)
    k.mane('fabric_cotton__DCD6CC', k.hairline(front=.050, burn=-.022, over=.010, nape=-.044, widow=0), lambda p: .024 + .006 * max(0, min(1, (p.z - ez - .03) / .05)) + .005 * min(1, abs(p.y) / .07) + bump(p) - .012 * max(0, min(1, (e.z + .010 - p.z) / .05)) - .012 * max(0, min(1, (ez + .030 - p.z) / .03)) * (p.x > e.x + .004),
           fl[0], n=1050, length=lambda p: .050 if p.z > ez + .034 or p.x < e.x else .032, w=.0040, t=.0024, lift=.0030, lo=.3,
           wave=lambda p, s: .62 * math.sin((p.x - e.x) * 150 + 9 * abs(p.y) + 1.0 + p.z * 30), base='fabric_cotton__CFC8BD', grey=('fabric_cotton__C6BFB4', lambda p: .22), dense=fl[1])
    hl = k.hairline(front=.052, burn=-.018, over=.036, nape=-.040, widow=0); nz_ = k.b('neck_01').z; k.shell('under', 'fabric_cotton__BDB6AB', lambda c, n: hl(c) > .002 and c.z > nz_ + .02, .0025)
    k.add('pearls', [k.ell((e.x + .004, sg * (abs(e.y) - .0045), e.z - .031), .0052, seg=14) for sg in (1, -1)], 'cream', 'head')
    k.held(pie(V((.018, -.030, .0435)), .098), palm=True)
    c = H0 + V((0, 0, -.30))                                                     # wicker basket under a folded cloth
    weave = [k.tube([c + V((math.cos(a) * (.17 + .0035 * (j % 2) + .008 * j / 6) , math.sin(a) * (.092 + .0035 * (j % 2) + .008 * j / 6), -.075 + .026 * j)) for a in np.linspace(0, 2 * math.pi, 33)[:-1]], .0145, 6, closed=True) for j in range(6)]
    base = k.cyl(c + V((0, 0, -.085)), c + V((0, 0, .05)), 1, 1.03, 24); base.transform(Matrix.Translation(c) @ Matrix.Diagonal((.16, .083, 1, 1)) @ Matrix.Translation(-c))
    rim = k.tube([c + V((math.cos(a) * .183, math.sin(a) * .104, .072)) for a in np.linspace(0, 2 * math.pi, 33)[:-1]], .013, 8, closed=True)
    hdl = k.tube(k.spline([c + V((-.17, 0, .05)), c + V((-.165, 0, .16)), H0 + V((-.10, 0, -.02)), H0 + V((-.05, 0, 0)), H0 + V((.05, 0, 0)), H0 + V((.10, 0, -.02)), c + V((.165, 0, .16)), c + V((.17, 0, .05))], 5), .0115)
    cl = k.ell(c + V((0, 0, .070)), (.165, .090, .032), seg=30); dr = [k.slab([(x - .05, .078), (x + .05, .078), (x, .012)], .003, 0, y=0) for x in (-.06, .06)]
    for b in dr: b.transform(Matrix.Translation(c + V((0, -.112, 0))))
    k.prop([(weave + [rim, hdl], 'leather__B98A52'), ([base], 'leather__8A5F34'), ([cl], 'fabric_cotton__F4EADA'), (dr, 'fabric_cotton__C2493C')])


def buck(k):
    b, t = k.b, k.t; k.drop('body', 'eyebrows', 'eyelashes', 'hair', 'scalp', 'outfit', 'jacket', 'shoes', 'eyes', 'hat', 'glasses', 'earrings')
    pel, sp3, nk, hd = b('pelvis'), b('spine_03'), b('neck_01'), b('head'); fur, light, dark, teal, orange, cream = 'fabric_cotton__A9794A', 'fabric_cotton__EBD8B6', 'fabric_cotton__6B4726', 'fabric_twill__2F7F86', 'fabric_cotton__D2682F', 'fabric_twill__EFE6D2'
    tuft = 'fabric_cotton__A97B4C'; ch = sp3.lerp(nk, .45); ch.x = (sp3.x + pel.x) / 2 + .01
    def limb(p, q, r1, r2, n=9): return [k.ell(p.lerp(q, i / (n - 1)), r1 + (r2 - r1) * i / (n - 1), seg=18) for i in range(n)]
    def cutz(bm, z, up):
        bmesh.ops.bisect_plane(bm, geom=list(bm.verts) + list(bm.edges) + list(bm.faces), plane_co=(0, 0, z), plane_no=(0, 0, 1 if up else -1), clear_outer=True); return bm
    names = [n for n in ('pelvis', 'spine_01', 'spine_02', 'spine_03', 'neck_01') + tuple(f'{a}_{s}' for s in 'lr' for a in ('clavicle', 'upperarm', 'lowerarm', 'hand', 'thigh', 'calf', 'foot'))]
    R = {'pelvis': .15, 'spine_01': .15, 'spine_02': .15, 'spine_03': .14, 'neck_01': .08, 'clavicle': .06, 'upperarm': .08, 'lowerarm': .07, 'hand': .05, 'thigh': .105, 'calf': .088, 'foot': .06}
    S = [(n, b(n), t(n), R.get(n, R.get(n[:-2], .06))) for n in names]
    def bw(co):
        d = {}
        for n, p, q, r in S:
            if n.endswith('_l') and co.y < -.01 or n.endswith('_r') and co.y > .01: continue
            u = q - p; f = max(0, min(1, (co - p).dot(u) / u.length_squared)); d[n] = max(.004, (co - p - u * f).length / r)
        m = min(d.values()); return {n: (m / x) ** 9 for n, x in d.items() if x < m * 2.2}
    # fur: arms and neck only; everything else is dressed
    suit = [k.ell(nk + V((0, 0, .01)), (.10, .11, .10)), k.ell(ch, (.13, .17, .15))]
    for s in 'lr': suit += limb(b(f'upperarm_{s}').lerp(b(f'lowerarm_{s}'), .4), b(f'lowerarm_{s}'), .080, .074) + limb(b(f'lowerarm_{s}'), b(f'hand_{s}'), .074, .062)
    k.add('body', k.fuse(suit, .010, 8, 4200), fur, weights=bw)
    # baseball trousers to below the knee, then striped stockings
    kz = b('calf_l').z - .10; tr = [k.ell(pel + V((0, 0, .02)), (.146, .172, .14))]
    for s in 'lr': tr += limb(b(f'thigh_{s}'), b(f'calf_{s}'), .104, .099) + limb(b(f'calf_{s}'), b(f'calf_{s}').lerp(b(f'foot_{s}'), .42), .101, .098)
    T = cutz(cutz(k.fuse(tr, .010, 10, 5200), kz, False), pel.z + .02, True); k.add('jacket', T, cream, weights=bw); tv = k.cloth_bvh('jacket')
    so = [], [], []
    for s in 'lr':
        c0, f0 = b(f'calf_{s}'), b(f'foot_{s}') + V((0, 0, .03)); zz = np.linspace(kz + .035, f0.z, 13)
        for i, (z0, z1) in enumerate(zip(zz, zz[1:])):
            p, q = (c0.lerp(f0, (c0.z - z) / (c0.z - f0.z)) for z in (z0, z1)); r = lambda z: .082 - .012 * (kz - z) / (kz - f0.z); so[1 if i in (3, 5) else 0].append(k.cyl(p, q, r(z0), r(z1), 26))
        e = c0.lerp(f0, (c0.z - kz) / (c0.z - f0.z)); so[2].append(k.ring(e, .0925, .011, seg=28))
        P = [k.on(k.cloth_bvh('jacket'), 0, 1, 0)] if False else []
        for z in np.linspace(kz + .02, pel.z - .02, 16):                       # piping down the outside seam
            sg = 1 if s == 'l' else -1; h = tv.ray_cast(V((b(f'thigh_{s}').x, sg * .29, z)), V((0, -sg, 0)))
            if h[0]: P.append(h[0] + V((0, sg * .002, 0)))
        so[1].append(k.tube(P, .006, 6, flat=(.0085, .0025), up=(0, 1, 0)))
    k.add('socks', so[0], teal, weights=bw); k.add('sockStripe', so[1], orange, weights=bw); k.add('cuffs', so[2], cream, weights=bw)
    # jersey: longer than before, with collar, cuffs, front trim, team name and number
    je = [k.ell(V((pel.x + .015, 0, (pel.z + sp3.z) / 2 + .03)), (.20, .222, .205)), k.ell(ch, (.170, .205, .175)), k.ell(sp3.lerp(pel, .25), (.19, .215, .19)), k.ell(pel + V((.0, 0, -.03)), (.204, .238, .20))]
    for s in 'lr':
        p, q = b(f'upperarm_{s}'), b(f'lowerarm_{s}'); je += [k.ell(V((ch.x, 0, p.z - .035)).lerp(p, f), .108 - .008 * f, seg=16) for f in (.35, .5, .65, .8, .95)]; je += [k.ell(p.lerp(q, f), .104 - .004 * f, seg=16) for f in (0, .12, .24, .36, .48, .60, .72)]
    J = k.fuse(je, .010, 22, 5200); zc = pel.z - .055; cutz(J, zc, False)
    for s in 'lr':                                                             # sleeve ends cut square across the arm
        p, q = b(f'upperarm_{s}'), b(f'lowerarm_{s}'); d = (q - p).normalized(); o_ = p.lerp(q, .76); fs = [f for f in J.faces if (f.calc_center_median() - p).dot(d) > .05 and (f.calc_center_median().y > 0) == (s == 'l') and ((f.calc_center_median() - p) - d * (f.calc_center_median() - p).dot(d)).length < .125]
        bmesh.ops.bisect_plane(J, geom=list({v for f in fs for v in f.verts} | {e for f in fs for e in f.edges}) + fs, plane_co=o_, plane_no=d, clear_outer=True)
    k.add('outfit', J, teal, weights=bw); jv = k.cloth_bvh('outfit'); tri = []
    for s in 'lr':
        p, q = b(f'upperarm_{s}'), b(f'lowerarm_{s}'); d = (q - p).normalized(); o_ = p.lerp(q, .745); u = d.orthogonal().normalized(); w = d.cross(u); P = []
        for a in np.linspace(0, 2 * math.pi, 29)[:-1]:
            e = u * math.cos(a) + w * math.sin(a); h = jv.ray_cast(o_ + e * .122, -e, .12); P.append((h[0] if h[0] else o_ + e * .1) + e * .001)
        tri.append(k.tube(P, .01, 8, closed=True, flat=(.0055, .012), up=d))
    P = [];
    for a in np.linspace(0, 2 * math.pi, 41)[:-1]:
        r = .118; q = V((nk.x + .012 + math.cos(a) * r, math.sin(a) * r * 1.02, 0)); h = jv.ray_cast(V((q.x, q.y, nk.z + .3)), V((0, 0, -1)), .7); P.append(V((q.x, q.y, (h[0].z if h[0] else nk.z) + .004)))
    tri.append(k.tube(P, .012, 8, closed=True, flat=(.013, .007), up=(0, 0, 1)))
    P0z = P[0].z - .004; P = []
    for a in np.linspace(0, 2 * math.pi, 49)[:-1]:
        e = V((math.cos(a), math.sin(a), 0)); h = jv.ray_cast(V((pel.x, 0, zc + .012)) + e * .29, -e, .29); P.append((h[0] if h[0] else V((pel.x, 0, zc)) + e * .2) + e * .001)
    tri.append(k.tube(P, .01, 8, closed=True, flat=(.0045, .011), up=(0, 0, 1)))
    front = [p[0] for p in (k.on(jv, 0, z, .002) for z in np.linspace(zc + .01, P0z, 24)) if p]; tri.append(k.tube(front, .009, 6, flat=(.0095, .003), up=(1, 0, 0)))
    k.add('trim', tri, orange, weights=bw); k.add('buttons', [k.ell(p[0], (.004, .0085, .0085), seg=12) for p in (k.on(jv, 0, z, .0055) for z in list(np.linspace(zc + .05, ch.z - .085, 4)) + [ch.z + .072]) if p], 'cream', weights=bw)
    def word(txt, size, yc, zc_, arch=0.0, off=.0090):
        bm = k.text(txt, size, .012); wide = max(abs(v.co.x) for v in bm.verts)
        for v in bm.verts: x, y = v.co.x, v.co.y; h = k.on(jv, yc + x, zc_ + y + arch * (1 - (x / wide) ** 2), off); v.co = h[0] if h else V((0, 0, 0))
        bm.normal_update()
        if sum(f.normal.x * f.calc_area() for f in bm.faces) < 0: bmesh.ops.reverse_faces(bm, faces=bm.faces[:])
        return bm
    k.add('name', [word('JACKS', .105, 0, ch.z - .012, .012)], 'cream', weights=bw); bk_ = k.text('8', .27, .012)
    for v in bk_.verts: h = jv.ray_cast(V((-1, -v.co.x, ch.z - .045 + v.co.y)), V((1, 0, 0))); v.co = h[0] + h[1] * .006 if h[0] else V((0, 0, ch.z))
    bk_.normal_update()
    if sum(f.normal.x * f.calc_area() for f in bk_.faces) > 0: bmesh.ops.reverse_faces(bk_, faces=bk_.faces[:])
    k.add('number', [word('8', .115, .098, ch.z - .125), bk_], 'cream', weights=bw)
    for s in 'lr':                                                             # mascot gloves: three fat fingers and a thumb
        bones_ = ('index', 'middle', 'ring', 'thumb'); bm = [k.ell(b(f'hand_{s}').lerp(b(f'middle_01_{s}'), .55), .053, seg=16), k.ell(b(f'hand_{s}').lerp(b(f'middle_01_{s}'), .05), .056, seg=16)]
        for f in bones_:
            P = [b(f'{f}_0{j}_{s}') for j in (1, 2, 3)] + [t(f'{f}_03_{s}')]
            for p_, q_ in zip(P, P[1:]): bm += [k.ell(p_.lerp(q_, x), .0205 if f != 'thumb' else .0235, seg=12) for x in (0, .5, 1)]
        fb = [(n, b(n), t(n)) for n in [f'hand_{s}'] + [f'{f}_0{j}_{s}' for f in bones_ for j in (1, 2, 3)]]
        def pw(co, fb=fb):
            d = {}
            for n, p, q in fb:
                u = q - p; f = max(0, min(1, (co - p).dot(u) / u.length_squared)); d[n] = max(.002, (co - p - u * f).length / (2. if n.startswith('hand') else 1))
            m = min(d.values()); return {n: (m / x) ** 6 for n, x in d.items() if x < m * 2.5}
        k.add(f'paw_{s}', k.fuse(bm, .0045, 7, 2800), light, weights=pw)
    feet, pads = [], []                                                         # big soft feet in one piece, with stitched toes
    for s in 'lr':
        f0, f1 = b(f'foot_{s}'), b(f'ball_{s}'); y = f0.y; x0, x1 = f0.x - .060, f1.x + .135
        F = k.fuse([k.ell((x0 + (x1 - x0) * u, y, .058 + .012 * (1 - u)), (.075, .066 + .022 * u, .060 + .010 * math.sin(3 * u)), seg=22) for u in np.linspace(0, 1, 9)] + [k.ell((f0.x - .005, y, .115), (.074, .076, .065), seg=20)], .0075, 8, 1900)
        for v in F.verts: v.co.z = max(0, v.co.z - .006)
        me = bpy.data.meshes.new('f'); F.to_mesh(me); fv = BVHTree.FromPolygons([v.co.copy() for v in me.vertices], [list(p.vertices) for p in me.polygons]); bpy.data.meshes.remove(me); feet.append(F)
        for d in (-.030, .030):
            P = [];
            for a in np.linspace(.25, 1.35, 9):
                e = V((math.cos(a), 0, math.sin(a))); q = V((x1 + .005, y + d, .045)); h = fv.ray_cast(q + e * .3, -e, .3)
                if h[0]: P.append(h[0] + e * .0002)
            pads.append(k.tube(P, .0035, 6))
    mid = b('ball_l').x
    def fw(co):
        s = 'l' if co.y > 0 else 'r'; x = max(0, min(1, (co.x - mid + .06) / .14)) * .75; return {f'foot_{s}': 1 - x, f'ball_{s}': x}
    k.add('shoes', feet, dark, weights=fw); k.add('toes', pads, 'hat_brown', weights=fw)
    # head: skull, cheeks, muzzle and open grin, ears, antlers
    H = hd + V((.03, 0, .115)); q = lambda *a: H + V(a)
    k.add('head', k.fuse([k.ell(H, (.165, .175, .165), seg=30), k.ell(q(.045, 0, -.075), (.145, .172, .108), seg=26), k.ell(q(-.01, 0, -.13), (.115, .125, .07), seg=22)] + [k.ell(q(.105, s * .092, -.062), (.062, .062, .055), seg=20) for s in (1, -1)], .009, 9, 4200), fur, 'head')
    k.add('mouth', [k.ell(q(.150, 0, -.118), (.040, .064, .044), (0, .25, 0), 26)], 'mouth_dark', 'head'); k.add('tongue', [k.ell(q(.170, 0, -.144), (.024, .037, .016), (0, .30, 0), 20)], 'scarf_red', 'head')
    k.add('muzzle', k.fuse([k.ell(q(.158, s * .046, -.066), (.058, .062, .046), seg=24) for s in (1, -1)] + [k.ell(q(.150, 0, -.052), (.050, .04, .034), seg=20)], .0055, 6, 2000), light, 'head')
    k.add('chin', k.fuse([k.ell(q(.120, 0, -.168), (.055, .062, .022), (0, .2, 0), 22)] + [k.ell(q(.140 - .012 * abs(u), u * .066, -.160 + .030 * u * u), .0175, seg=14) for u in np.linspace(-1, 1, 11)], .0055, 5, 1100), light, 'head')
    k.add('nose', [k.ell(q(.214, 0, -.030), (.022, .036, .024), seg=22)], 'plastic_char__B4565A', 'head'); k.add('noseGl', [k.ell(q(.2300, .012, -.018), (.004, .009, .005), seg=10)], 'cream', 'head')
    k.add('teeth', [k.box(q(.186, s * .0158, -.112), (.013, .029, .036), .005, (0, .10, 0), 3) for s in (1, -1)], 'teeth', 'head')
    E = [(q(.128, s * .067, .038), (.044, .046, .058), s) for s in (1, -1)]; k.add('eyes', [k.ell(c, r, (0, 0, s * .26), 30) for c, r, s in E], 'teeth', 'head'); pu, ir, gl = [], [], []
    for c, r, s in E:                                                          # iris and pupil are caps of the eyeball itself, so they keep a clean round edge
        Mz = Matrix.Rotation(s * .26, 3, 'Z')
        def cap(rad, off, dy=0, dz=0):
            bm = bmesh.new(); n = 32; rows = []
            pt = lambda y, z: c + Mz @ V((r[0] * math.sqrt(max(0, 1 - (y / r[1]) ** 2 - (z / r[2]) ** 2)) * off, y * off, z * off)); cy, cz = -s * .008 + dy, -.004 + dz
            for q_ in (1, .7, .35): rows.append([bm.verts.new(pt(cy + math.cos(a) * rad * q_, cz + math.sin(a) * rad * 1.15 * q_)) for a in np.linspace(0, 2 * math.pi, n + 1)[:-1]])
            cv = bm.verts.new(pt(cy, cz))
            for A_, B_ in zip(rows, rows[1:]): [bm.faces.new((A_[i], A_[(i + 1) % n], B_[(i + 1) % n], B_[i])) for i in range(n)]
            [bm.faces.new((rows[-1][i], rows[-1][(i + 1) % n], cv)) for i in range(n)]; bm.normal_update()
            if sum(f.normal.x for f in bm.faces) < 0: bmesh.ops.reverse_faces(bm, faces=bm.faces[:])
            return bm
        ir.append(cap(.0255, 1.012)); pu.append(cap(.0170, 1.022)); gl += [cap(.0062, 1.034, .008, .011), cap(.0032, 1.034, -.007, -.010)]
    k.add('iris', ir, 'leather__8A5A24', 'head'); k.add('pupils', pu, 'camera_black', 'head'); k.add('glint', gl, 'teeth', 'head')
    hv = k.cloth_bvh('head'); br = []
    for s in (1, -1):
        P = [k.on(hv, s * y, H.z + z, .003)[0] for y, z in ((.034, .112), (.052, .124), (.074, .126), (.096, .114), (.112, .096))]; P = k.spline(P, 4); n = len(P); br.append(k.tube(P, [.006 + .0065 * math.sin(math.pi * (.12 + .80 * i / (n - 1))) for i in range(n)], 10))
    k.add('brows', br, dark, 'head'); ears, inn, ant = [], [], []
    for s in (1, -1):
        base = q(-.045, s * .112, .110); up = V((-.12, s * .44, .89)).normalized(); fr = V((1, s * .10, .10)).normalized(); fr = (fr - up * fr.dot(up)).normalized(); w = up.cross(fr); Mx = Matrix((fr, w, up)).transposed().to_4x4()
        def blade(u, a, b_, c_, dx=0): m = k.ell((0, 0, 0), (a, b_, c_), seg=16); m.transform(Matrix.Translation(base + up * (.285 * u) + fr * dx) @ Mx); return m
        ears += [blade(u, .026, .050 * math.sin(.50 + 2.25 * u) + .010, .05) for u in np.linspace(0, 1, 13)]; inn += [blade(u, .011, .032 * math.sin(.50 + 2.25 * u) + .003, .04, .0205) for u in np.linspace(.14, .90, 11)]
        a0 = q(.022, s * .042, .146); main = k.spline([a0, a0 + V((-.005, s * .012, .075)), a0 + V((-.025, s * .050, .150)), a0 + V((-.015, s * .060, .235))], 7); n = len(main); ant.append(k.tube(main, [.0245 - .015 * (i / n) ** 1.2 for i in range(n)], 14)); ant.append(k.ell(main[-1], .0098, seg=12))
        for i, d in ((8, V((.085, s * .004, .045))), (14, V((.060, -s * .012, .070)))):
            tn = k.spline([main[i], main[i] + d * .55, main[i] + d + V((0, 0, .025))], 5); ant.append(k.tube(tn, [.0170 - .0095 * j / len(tn) for j in range(len(tn))], 12)); ant.append(k.ell(tn[-1], .0078, seg=10))
        ant.append(k.ring(a0 + V((-.001, s * .003, .012)), .0265, .0065, axis=main[3] - main[0], seg=20))
    k.add('ears', k.fuse(ears, .006, 7, 2400), fur, 'head'); k.add('earsIn', k.fuse(inn, .0055, 5, 1100), 'fabric_cotton__D9A08A', 'head'); k.add('antlers', ant, 'fabric_cotton__8A6A42', 'head')
    k.add('tail', k.fuse([k.ell(pel + V((-.215, 0, .02)), .058, seg=18)] + [k.ell(pel + V((-.225, .03 * math.cos(a), .02 + .03 * math.sin(a))), .036, seg=12) for a in np.linspace(0, 6.28, 7)[:-1]], .008, 2, 700), light, 'pelvis')
    k.fuzz('head', 14000, tuft, .013, .0024, skip=lambda c: c.x > H.x + .118 and c.z < H.z - .02 and abs(c.y) < .07, comb=(-.7, 0, -.45)); k.fuzz('ears', 2400, tuft, .010, .0019, comb=(0, 0, 1)); k.fuzz('muzzle', 2400, light, .007, .0016, comb=(-.4, 0, -.6)); k.fuzz('body', 13000, tuft, .012, .0024, skip=lambda c: abs(c.y) < abs(b('lowerarm_l').y) - .10 and c.z < nk.z - .03); k.fuzz('tail', 500, light, .018, .0034)
    c = H0 + V((0, 0, -.32))                                                    # tin bucket of baseballs
    R3 = [(0, 0, .13), (.055, .03, .115), (-.055, .03, .115), (0, -.055, .115), (.09, -.03, .095), (-.09, -.03, .095), (.0, .078, .095), (.06, .075, .085), (-.06, .075, .085), (.05, -.085, .085), (-.05, -.085, .085)]
    balls = [k.ell(c + V(q_) * .92, .036, seg=14) for q_ in R3]; seams = [k.ring(c + V(q_) * .92 + V((.012, 0, .008)), .0338, .0018, axis=(1, .3, .7), seg=16) for q_ in R3[:6]]
    k.prop([([k.cyl(c + V((0, 0, -.12)), c + V((0, 0, .085)), .10, .128, 28), k.ring(c + V((0, 0, .085)), .128, .0065), k.ring(c + V((0, 0, -.115)), .102, .006)], 'camera_chrome'), ([k.cyl(c + V((0, 0, -.045)), c + V((0, 0, .035)), .1125, .1235, 28)], 'fabric_cotton__D2682F'), (balls, 'cream'), (seams, 'trigger_red'),
            ([k.tube(k.spline([c + V((-.13, 0, .07)), c + V((-.125, 0, .17)), H0 + V((-.07, 0, -.02)), H0, H0 + V((.07, 0, -.02)), c + V((.125, 0, .17)), c + V((.13, 0, .07))], 5), .006), k.cyl(H0 + V((-.05, 0, -.002)), H0 + V((.05, 0, -.002)), .0125)], 'rubber_grey')])


def saint(k):
    nk = k.b('neck_01'); F = k.face(); zb = F['L'].z + .050
    B = k.band(zb, .0150, tilt=-.10, roles=('body',), smooth=3, snug=0); rad = [((p.xy - V((F['hx'], 0))).length, math.atan2(p.y, p.x - F['hx'])) for p in B]
    e_ = F['ear']; bz = lambda p: zb + .1 * (p.x - F['hx'])                               # above the band: long hair parted in the middle and held flat by the band
    k.mane('fabric_cotton__3A312A', lambda p: p.z - bz(p) + .010, lambda p: .0110 + .0070 * max(0, min(1, (p.z - bz(p) - .010) / .035)) - .0015 * max(0, 1 - abs(p.y) / .005) * (p.x > e_.x - .04),
           lambda p: (-.30 if p.x > e_.x else -.1, (1 if p.y > 0 else -1) * (1.0 if p.x > e_.x - .05 else .35), -.35 - .8 * min(1, abs(p.y) / .06) - max(0, min(1, (e_.x - .02 - p.x) / .05))), n=1000, length=.100, m=6, w=.0036, t=.0021, lift=.0022, base='fabric_cotton__332A24', grey=('fabric_cotton__4E443C', lambda p: .16), dense=lambda p: 4 if abs(p.y) < .014 else 1)
    k.shell('under', 'fabric_cotton__332A24', lambda c, n: nk.z - .030 < c.z < zb + .03 and (c.x < F['ear'].x - .016 or (c.x < F['ear'].x + .016 and c.z > F['ear'].z + .036)) and abs(c.y) < F['ear'].y - .004, .0025)
    bv = k.cloth_bvh('body', 'outfit', 'jacket', 'under'); rn = np.random.default_rng(8); lk = []
    for ly, (m, out, w_) in enumerate(((86, -.002, .0066), (92, .004, .0056), (74, .010, .0044))):
        for i in range(m):
            a = math.radians(94 + 172 * (i + rn.uniform(.2, .8)) / m); fr = max(0, math.cos(a)); ext = rn.uniform(-.022, .036) + (0 if ly else .012); q = min(B, key=lambda p: (p.xy - V((F['hx'] + math.cos(a) * .1, math.sin(a) * .1))).length); d = V((q.x - F['hx'], q.y, 0)).normalized(); p0 = V((F['hx'], 0, q.z + (.014 if fr > 0 else .008))) + d * ((q.xy - V((F['hx'], 0))).length - (.0085 if fr > 0 else .008))
            z1 = nk.z + (.000 if abs(math.sin(a)) > .6 else -.045) + ext; n = 13; P = []; ph = rn.uniform(0, 6.28); sw = rn.uniform(.006, .016); tz = rn.normal(0, .13)
            for t in np.linspace(0, 1, n):
                r_ = (p0.xy - V((F['hx'], 0))).length + (out + .004) * max(0, min(1, ((p0.z - z1) * t - .026) / .03)) + .004 * math.sin(math.pi * t) - .010 * t * (1 - fr); aa = a + tz * t + sw * 6 * math.sin(ph + t * 5) * t; e = V((math.cos(aa), math.sin(aa), 0)); P.append(V((F['hx'] - .012 * t * (1 - fr), 0, p0.z + (z1 - p0.z) * t)) + e * r_ if t else p0)
            for _ in range(5):
                for c_, p in enumerate(P):
                    if c_ < 1: continue
                    g, nn, _, dd = bv.find_nearest(p); need = .001 + (.005 + out * .5) * max(0, min(1, (p0.z - .012 - p.z) / .022))
                    if g and dd < .09 and (p - g).dot(nn) < need: P[c_] = g + nn * need
                P = P[:1] + [(x + y * 2 + z) / 4 for x, y, z in zip(P, P[1:], P[2:])] + P[-1:]
            for c_ in range(2, len(P)):
                g, nn, _, dd = bv.find_nearest(P[c_])
                if g and dd < .09 and (P[c_] - g).dot(nn) < -.006: P = P[:c_]; break
                if g and dd < .09 and (P[c_] - g).dot(nn) < .0065: P[c_] = g + nn * .0065
            if len(P) < 5: continue
            m_ = len(P) - 1; T = [(P[min(m_, c_ + 1)] - P[max(0, c_ - 1)]).normalized() for c_ in range(m_ + 1)]; b_ = bmesh.new(); rows = []
            for c_, (p, t) in enumerate(zip(P, T)):
                u = V((p.x - F['hx'], p.y, 0)); u = (u - t * u.dot(t)).normalized(); w = t.cross(u); s_ = c_ / m_; f = (.85 + .15 * min(1, s_ * 5)) * (1 - .92 * max(0, (s_ - .30) / .70) ** 1.3); rows.append([b_.verts.new(p + w * math.cos(x) * w_ * f + u * math.sin(x) * (.0038 * f + .0003) * min(1, .30 + s_ * 4.5) * (1 + .15 * math.cos(3 * x))) for x in np.linspace(0, 2 * math.pi, 7)[:-1]])
            [b_.faces.new((x[j_], x[(j_ + 1) % 6], y[(j_ + 1) % 6], y[j_])) for x, y in zip(rows, rows[1:]) for j_ in range(6)]; b_.faces.new(rows[-1]); bmesh.ops.recalc_face_normals(b_, faces=b_.faces); lk.append((b_, i % 4 == 1 and ly > 0))
    k.add('locks', [b_ for b_, g in lk if not g], 'fabric_cotton__3A312A', weights=lambda co: {'head': min(1, max(0, (co.z - nk.z - .02) / .07)), 'neck_01': 1 - min(1, max(0, (co.z - nk.z - .02) / .07))}); k.add('locksGrey', [b_ for b_, g in lk if g], 'fabric_cotton__4E443C', weights=lambda co: {'head': min(1, max(0, (co.z - nk.z - .02) / .07)), 'neck_01': 1 - min(1, max(0, (co.z - nk.z - .02) / .07))})
    kn = B[24] + V((-.012, 0, 0)); k.add('bandana', [k.tube(B, .014, 12, closed=True, flat=(.0030, .0145), up=(0, 0, 1)), k.tube([p + V((0, 0, .0055)) + (p - V((B[12].x, 0, p.z))).normalized() * .0012 for p in B], .01, 8, closed=True, flat=(.0030, .0062), up=(0, 0, 1)), k.ell(kn, (.011, .015, .013), seg=14)]
          + [k.tube(k.spline([kn, kn + V((-.022, s_ * .016, -.035)), kn + V((-.032, s_ * .028, -.085)), kn + V((-.044, s_ * .036, -.130))], 5), [.010] * 16, 8, flat=(.0125, .0018), up=(1, 0, 0)) for s_ in (1, -1)], 'fabric_cotton__A8322A', 'head')
    jk = k.cloth_bvh('outfit', 'jacket'); sh = k.b('upperarm_l'); fg = []                 # suede fringe along the yoke and down the backs of the sleeves
    def strip(p, n, d, L): w = d.cross(n).normalized(); p = p + n * .004; fg.append(k.tube([p - n * .004, p + d * L * .5 + n * .005, p + d * L + n * .006], [.0034, .0036, .0024], 5))
    for sg in (1, -1):
        for y in np.arange(.062, .165, .0072):
            for x0, dx in ((1, -1), (-1, 1)):
                h_ = jk.ray_cast(V((x0, sg * y, sh.z - .095 - .10 * (.165 - y) * (x0 > 0))), V((dx, 0, 0)))
                if h_[0]: strip(h_[0] + h_[1] * .0022, h_[1], V((0, 0, -1)), .062 + .010 * math.sin(y * 900))
        for y in np.arange(.004, .062, .0072):
            h_ = jk.ray_cast(V((-1, sg * y, sh.z - .095)), V((1, 0, 0)))
            if h_[0]: strip(h_[0] + h_[1] * .0022, h_[1], V((0, 0, -1)), .062 + .010 * math.sin(y * 900))
    for sd in 'lr':
        pa, pb, pc = k.b(f'upperarm_{sd}'), k.b(f'lowerarm_{sd}'), k.b(f'hand_{sd}')
        for i in range(44):
            u = .26 + 1.60 * i / 43; o_, ax = (pa.lerp(pb, u), (pb - pa).normalized()) if u < 1 else (pb.lerp(pc, u - 1), (pc - pb).normalized()); e = (V((-1, 0, 0)) - ax * (-ax.x)).normalized(); h_ = jk.ray_cast(o_ + e * .16, -e, .16)
            if h_[0]: strip(h_[0] + e * .002, e, (ax * .93 + e * .36).normalized(), .055 + .010 * math.sin(i * 2.1))
    k.add('fringe', fg, 'leather__9A7048', like='outfit')
    k.brows('fabric_cotton__4A3F38'); k.vest('tee_grey'); k.shades('aviator', mat='frame_wire', lens='glass_dark', w=.029, h=.0235)
    k.tufts([(-.004, .0102), (.014, .0100), (.026, .005), (.0345, -.006), (.0370, -.022), (.0365, -.040)], [.0050, .0058, .0055, .0048, .0042, .0025], 'fabric_cotton__6E6259', n=100, r=.0014, thick=.0046, run=.32)
    bv = k.cloth_bvh('outfit', 'jacket', 'body'); z = nk.z; pts = []
    for a in np.linspace(-1, 1, 25): p = k.on(bv, a * .058, z - .135 + .115 * abs(a) ** 1.6, .0045); pts.append(p[0]) if p else 0
    for _ in range(3): pts = [pts[0]] + [V((max(b.x, (a.x + c.x) / 2), b.y, b.z)) for a, b, c in zip(pts, pts[1:], pts[2:])] + [pts[-1]]
    k.add('chain', [k.tube(pts, .0022, 6)], 'silver', 'spine_03'); m = pts[len(pts) // 2]; k.add('pendant', [k.slab([(q_[0] * .5, q_[1] * .5) for q_ in sil([(0, -.030), (.021, .004), (.016, .020), (-.016, .020), (-.021, .004)], 4)], .003, .0008)], 'silver', 'spine_03')
    k.o('pendant').data.transform(Matrix.Translation(m + V((.004, 0, -.012))) @ Matrix.Rotation(math.pi / 2, 4, 'Z'))
    c = H0 + V((0, 0, -.215)); O = sil([(.345, .0), (.325, .115), (.235, .165), (.135, .130), (.060, .105), (-.030, .122), (-.110, .088), (-.180, .052), (-.420, .046), (-.500, .060), (-.560, .050), (-.560, -.050), (-.500, -.060), (-.420, -.046), (-.180, -.052), (-.110, -.095), (-.030, -.128), (.060, -.110), (.135, -.135), (.235, -.170), (.325, -.120)], 4)   # hard guitar case
    off = lambda O, d: [(x * (1 + d / .45), z * (1 + d / .13)) for x, z in O]
    mv = lambda b: (b.transform(Matrix.Translation(c)), b)[1]
    st = [k.slab(sil([(.13, -.03), (.26, -.05), (.27, .03), (.14, .05)], 3), .003, 0), k.box((0, 0, 0), (.075, .003, .062), .001), k.cyl((0, -.0015, 0), (0, .0015, 0), .034, .034, 24)]
    st[0].transform(Matrix.Translation(c + V((-.02, -.0555, .01)))); st[1].transform(Matrix.Translation(c + V((.015, -.0555, -.035))) @ Matrix.Rotation(-.35, 4, 'Y')); st[2].transform(Matrix.Translation(c + V((-.075, -.0555, .035))))
    lat = [k.box(c + V((x, -.054, z_)), (.030, .010, .030), .003) for x, z_ in ((.24, .145), (.0, .103), (-.30, .036), (.10, -.112), (-.30, -.036))]
    k.prop([([mv(k.slab(O, .108, .014))], 'case_black'), ([mv(k.slab(off(O, .003), .010, .003))], 'camera_chrome'), (st[:1], 'trigger_red'), (st[1:2], 'tee_mustard'), (st[2:], 'cream'), (lat, 'brass'),
            ([k.tube(k.spline([c + V((-.095, 0, .085)), H0 + V((-.075, 0, -.018)), H0 + V((-.05, 0, 0)), H0 + V((.05, 0, 0)), H0 + V((.075, 0, -.018)), c + V((.095, 0, .105))], 5), .0110)], 'strap_black')])


def pip(k):
    F = k.face(); bv = k.cloth_bvh('body', 'outfit', 'jacket'); s3, nk = k.b('spine_03'), k.b('neck_01'); bk = bv.ray_cast(V((-1, 0, s3.z)), V((1, 0, 0)))[0]; c = V((bk.x - .082, 0, s3.z - .095)); pack = 'fabric_twill__2F7F86'
    k.add('pack', [k.box(c, (.145, .285, .39), .055, seg=5), k.box(c + V((-.078, 0, -.075)), (.055, .225, .17), .022, seg=4)], pack, 'spine_03')
    k.add('packTrim', [k.tube([c + V((-.040, math.cos(a) * .1435, .010 + math.sin(a) * .196)) for a in np.linspace(.12, math.pi - .12, 25)], .0035, 6), k.box(c + V((-.1062, 0, -.015)), (.004, .17, .008), .001), k.tube(k.spline([c + V((.01, .035, .188)), c + V((.01, .025, .225)), c + V((.01, -.025, .225)), c + V((.01, -.035, .188))], 5), .0055, 8)], 'case_yellow', 'spine_03')
    st = []; tv = k.cloth_bvh('jacket', 'outfit'); zl = s3.z - .075
    for s in (1, -1):                                                          # over the shoulder, down the chest, then round the side under the arm to the pack
        L = k.over(lambda u: s * (.088 + .012 * min(1, u / .4)) if u < .75 else s * (.100 - .012 * (u - .75) / .25), 143, 6, .0065); L = [p for p in L if p.z > zl + .055]; c0 = V((s3.x, 0, 0)); y1 = L[-1].y * s; r0 = math.atan2(y1, L[-1].x - c0.x); W = []
        for i, a in enumerate(np.linspace(r0 + .34, math.radians(158), 12)):
            d = V((math.cos(a), s * math.sin(a), 0)); o = V((c0.x, 0, zl - .035 * i / 11)); h = tv.ray_cast(o + d * .185, -d, .185); W.append((h[0] if h[0] else o + d * .14) + d * .0065)
        L = k.spline(L[::3] + W, 3)
        for _ in range(14): L = [L[0]] + [(a + b_ * 2 + d) / 4 for a, b_, d in zip(L, L[1:], L[2:])] + [L[-1]]
        for i, p in enumerate(L):
            q, n, _, d = tv.find_nearest(p)
            if q and (p - q).dot(n) < .0065: L[i] = q + n * .0065
        L = [L[0]] + [(a + b_ * 2 + d) / 4 for a, b_, d in zip(L, L[1:], L[2:])] + [L[-1]]
        for i, p in enumerate(L):
            q, n, _, d = tv.find_nearest(p)
            if q and (p - q).dot(n) < .0085: L[i] = q + n * .0085
        m = min(range(len(L)), key=lambda i: abs(L[i].z - zl - .03) + (0 if L[i].x > s3.x else 9)); n_ = len(L); fl = lambda i: .0190 - .0085 * max(0, min(1, (i - m) / 8))
        pr = V((1, 0, .3)); bm = bmesh.new(); rows = []
        for i, p in enumerate(L):
            t = (L[min(n_ - 1, i + 1)] - L[max(0, i - 1)]).normalized(); q, n, _, d = tv.find_nearest(p); u = (n - t * n.dot(t)).normalized() * .6 + pr * .4; u = (u - t * u.dot(t)).normalized(); pr = u; w = t.cross(u); rows.append([bm.verts.new(p + w * math.cos(a) * fl(i) + u * math.sin(a) * .0062) for a in np.linspace(0, 2 * math.pi, 9)[:-1]])
        [bm.faces.new((a[j], a[(j + 1) % 8], b_[(j + 1) % 8], b_[j])) for a, b_ in zip(rows, rows[1:]) for j in range(8)]; bmesh.ops.recalc_face_normals(bm, faces=bm.faces); st.append(bm)
    k.add('straps', st, 'canvas_navy', weights=k.trunk('jacket')); jh = min(v.co.z for v in k.o('jacket').data.vertices if abs(v.co.y) < .2)
    for v in k.o('outfit').data.vertices:                                     # the jeans stay under the sweater
        if v.co.z > jh + .012: v.co -= v.normal * .012
    lx, lz = F['lip'].x, F['lip'].z; k.brows('fabric_cotton__2C2022', h=(.0024, .0030, .0024, .0007), r=.0008, guide=((.015, .0215), (.026, .0285), (.037, .0300), (.050, .0240)))
    k.add('smile', [k.tube([V((lx - .0085 - 26 * y * y, y, lz - .0052 + 9 * y * y)) for y in np.linspace(-.0165, .0165, 13)], .004, 8, flat=(.0022, .0048), up=(0, 0, 1))], 'teeth', 'head'); k.add('mouthIn', [k.ell((lx - .030, 0, lz - .010), (.016, .026, .016), seg=18)], 'mouth_dark', 'head')
    k.held([([k.cyl((0, 0, -.085), (0, 0, .040), .0125, .0135, 16), k.cyl((0, 0, .040), (0, 0, .062), .008, .008, 12), k.box((0, 0, .066), (.022, .060, .010), .003), k.box((0, 0, .222), (.022, .034, .009), .003)], 'rubber_grey'),   # phone on a hand grip with a clip-on light
            ([k.box((0, 0, .144), (.0085, .074, .150), .0035, seg=3)], 'camera_black'), ([k.box((-.0046, 0, .144), (.001, .067, .140), .0003)], 'glass_dark'), ([k.cyl((.0040, .020 - .017 * i, .202), (.0070, .020 - .017 * i, .202), .0062, .0056, 14) for i in range(2)], 'camera_chrome'),
            ([k.box((.006, 0, .238), (.012, .062, .026), .003)], 'plastic_char__FFF4DC')])
    h = k.o('hair'); hz = F['L'].z + .056; B = k.band(hz, .0025, tilt=-.10); B = [B[i // 3].lerp(B[(i // 3 + 1) % 48], (i % 3) / 3) for i in range(144)]; m = V((sum((p.x for p in B)) / 144, 0, 0)); top = max(v.co.z for v in h.data.vertices) + .012; bm = bmesh.new(); rows = []   # ribbed knit beanie
    rib = lambda i, a: 1 + a * math.cos(2 * math.pi * i / 4)
    for j, u in enumerate(np.linspace(0, 1, 15)):
        q = []
        for i, p in enumerate(B):
            r = (1 - u ** 2.4) ** .5 if u < 1 else 0; z = p.z + (top - p.z) * (1.05 * u if u < .5 else .525 + .475 * (1 - (1 - (u - .5) / .5) ** 1.35)); q.append(V((m.x + (p.x - m.x) * r * rib(i, .014) * 1.01 - .016 * u, p.y * r * rib(i, .014) * 1.01, z)))
        rows.append([bm.verts.new(x) for x in q])
    [bm.faces.new((a[i], a[(i + 1) % 144], b_[(i + 1) % 144], b_[i])) for a, b_ in zip(rows, rows[1:]) for i in range(144)]; bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=2e-4); bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    k.add('hat', bm, 'fabric_cotton__C2493C', 'head'); bm = bmesh.new(); rows = []; prof = [(.001, -.014), (.0040, -.0155), (.0062, -.009), (.0066, .002), (.0058, .011), (.0036, .0155), (.001, .014)]
    for d, dz in prof: rows.append([bm.verts.new(V((m.x + (p.x - m.x) * (1 + (d + .0018 * math.cos(2 * math.pi * i / 4) * (d > .002)) / .09), p.y * (1 + (d + .0018 * math.cos(2 * math.pi * i / 4) * (d > .002)) / .09), p.z + dz))) for i, p in enumerate(B)])
    [bm.faces.new((a[i], a[(i + 1) % 144], b_[(i + 1) % 144], b_[i])) for a, b_ in zip(rows, rows[1:]) for i in range(144)]; bmesh.ops.recalc_face_normals(bm, faces=bm.faces); k.add('hatBand', bm, 'fabric_cotton__A83A30', 'head')
    c = H0; k.prop([([k.cyl(c + V((-.20, dy, dz)), c + V((.13, dy, dz)), .0088, .0088, 12) for dy, dz in ((0, .008), (-.008, -.006), (.008, -.006))] + [k.box(c + V((.145, 0, 0)), (.040, .038, .038), .006), k.box(c + V((.185, 0, .012)), (.046, .034, .012), .003)], 'rubber_grey'),   # folded tripod
        ([k.cyl(c + V((-.225, dy, dz)), c + V((-.20, dy, dz)), .0070, .0100, 12) for dy, dz in ((0, .008), (-.008, -.006), (.008, -.006))] + [k.cyl(c + V((x, 0, 0)), c + V((x + .016, 0, 0)), .0205, .0205, 16) for x in (-.13, .085)], 'trigger_red'), ([k.cyl(c + V((.145, -.018, 0)), c + V((.145, -.034, 0)), .010, .012, 14), k.cyl(c + V((.170, 0, -.008)), c + V((.235, 0, -.055)), .0048, .0062, 10)], 'camera_chrome')])


def ghost(k):
    k.headphones(False, cup='rubber_grey', trim='case_yellow'); F = k.face(); hb = 'fabric_cotton__22252A'
    k.brows(hb); k.vest('tee_grey'); k.beard(hb, n=1500, length=.0085, r=.0011); m_ = F['mouth']; k.shell('beardUnder', 'fabric_cotton__1B1D21', lambda c, n: c.x > F['ear'].x + .015 + max(0, m_.z - .012 - c.z) * 1.1 and n.z > -.6 and n.x > -.3 and m_.z - .052 < c.z < np.interp(abs(c.y), [0, .03, .05, .066, .09], [m_.z + .006, m_.z + .006, m_.z + .018, F['L'].z - .042, F['L'].z - .034]) and not (abs(c.y) < .031 and c.z > m_.z - .0145), .0012); k.tufts([(0, .0105), (.013, .0100), (.025, .005), (.034, -.004), (.037, -.014)], [.0042, .0048, .0046, .0040, .0025], hb, n=70, r=.0013, thick=.0035)
    y = .033; zt = F['L'].z + .060; B = k.band(zt, .0062, tilt=-.16); x = max(p.x for p in B); c = V((x + .013, 0, zt + .006)); R_ = Matrix.Translation(c) @ Matrix.Rotation(-.22, 4, 'Y')      # night-vision goggles pushed up on the forehead
    def g(b_): b_.transform(R_); return b_
    k.add('goggles', [g(k.box((0, 0, 0), (.030, .112, .038), .009, seg=3)), g(k.box((.010, 0, .021), (.020, .030, .010), .003))], 'camera_black', 'head'); k.add('tubes', [g(k.cyl((.008, s * y, 0), (.044, s * y, 0), .0195, .0215, 28)) for s in (1, -1)], 'rubber_grey', 'head'); k.add('tubeRing', [g(k.ring((.044, s * y, 0), .0200, .0030, axis=(1, 0, 0), start=(0, 1, 0))) for s in (1, -1)], 'camera_black', 'head')
    k.add('nvLens', [g(k.ell((.0425, s * y, 0), (.005, .0185, .0185), seg=24)) for s in (1, -1)], 'glass_dark', 'head'); k.add('nvGlow', [g(k.ring((.0475, s * y, 0), .0105, .0016, axis=(1, 0, 0), start=(0, 1, 0))) for s in (1, -1)], 'plastic_char__58C46A', 'head'); k.add('gStrap', [k.tube(B, .012, 8, closed=True, flat=(.0024, .0115), up=(0, 0, 1))], 'rubber_grey', 'head')
    k.held([([k.box((0, 0, .082), (.030, .064, .092), .008, seg=3)], 'case_yellow'), ([k.box((0, 0, -.010), (.023, .030, .110), .008, seg=3)], 'rubber_grey'), ([k.box((s * .0152, 0, .084), (.0014, .048, .062), .0005) for s in (1, -1)], 'camera_black'),                                             # field meter, lit on both sides
            ([k.ell((s * .0165, -.0165 + .0083 * i, .066 + .0010 * i), .0034, seg=10) for s in (1, -1) for i in range(5)] + [k.box((s * .0162, 0, .094), (.001, .034, .017), .0003) for s in (1, -1)], 'plastic_char__58C46A'), ([k.cyl((0, s * .022, .125), (0, s * .040, .195), .0022, .0016, 8) for s in (1, -1)] + [k.ell((0, s * .040, .197), .0046, seg=10) for s in (1, -1)], 'camera_chrome')])
    q = H0 + V((0, 0, -.235))                                               # aluminium gear case with a shotgun mic strapped on
    ed = [k.box(q + V((sx * .225, sy * .078, 0)), (.022, .022, .31), .004) for sx in (1, -1) for sy in (1, -1)] + [k.box(q + V((0, sy * .078, sz * .148)), (.46, .022, .022), .004) for sy in (1, -1) for sz in (1, -1)]
    mic = k.fuse([k.cyl(q + V((-.17, -.115, .03)), q + V((.12, -.115, .03)), .036, .036, 20), k.ell(q + V((.12, -.115, .03)), .036), k.ell(q + V((-.17, -.115, .03)), .036)], .008, 2, 900)
    k.prop([([k.box(q, (.45, .16, .30), .012)], 'silver'), (ed, 'rubber_grey'), ([mic], 'fabric_cotton__3A3A3E'), ([k.box(q + V((x_, -.09, .03)), (.022, .075, .085), .006) for x_ in (-.11, .05)], 'strap_black'),
            ([k.tube(k.spline([q + V((-.09, 0, .15)), H0 + V((-.075, 0, -.012)), H0 + V((-.05, 0, 0)), H0 + V((.05, 0, 0)), H0 + V((.075, 0, -.012)), q + V((.09, 0, .15))], 5), .0115)], 'camera_black')])


def jacket_hem(k):
    """the jacket's front corners swing together: near the opening both thighs pull less and more equally, so the hem has no step"""
    o = k.o('outfit'); me = o.data; pz = k.b('pelvis').z; n = len(me.vertices); nb = [[] for _ in range(n)]; name = {g.index: g.name for g in o.vertex_groups}
    for e in me.edges: a, b = e.vertices; nb[a].append(b); nb[b].append(a)
    todo = set(range(n)); J = []
    while todo:
        st = [todo.pop()]; c = []
        while st:
            x = st.pop(); c.append(x)
            for y in nb[x]:
                if y in todo: todo.discard(y); st.append(y)
        zs = [me.vertices[i].co.z for i in c]
        if max(zs) > pz + .3 and min(zs) < pz: J += c
    for i in J:
        v = me.vertices[i]; y = abs(v.co.y)
        if v.co.z > pz or v.co.x < .04 or y > .12: continue
        d = {name[g.group]: g.weight for g in v.groups}; f = max(0, min(1, (pz - v.co.z) / .09)); f *= f * (3 - 2 * f); u = min(1, y / .11); u *= u * (3 - 2 * u); th = .55 + .37 * u; side = .5 + .5 * u; q = {'thigh_l' if v.co.y > 0 else 'thigh_r': th * side, 'thigh_r' if v.co.y > 0 else 'thigh_l': th * (1 - side), 'pelvis': 1 - th}
        w = {b: d.get(b, 0) * (1 - f) + q.get(b, 0) * f for b in set(d) | set(q)}; w = dict(sorted(w.items(), key=lambda t: -t[1])[:4]); t = sum(w.values())
        for g in o.vertex_groups: g.remove([i])
        for b, x in w.items():
            if x > 1e-4: (o.vertex_groups.get(b) or o.vertex_groups.new(name=b)).add([i], x / t, 'REPLACE')


def lorenzo(k):
    jacket_hem(k)
    F = k.face(); hl = k.hairline(front=.064, temple=.050, burn=.002); nz_ = k.b('neck_01').z; e = F['ear']; ez = F['L'].z                      # slicked straight back, close at the sides
    def flow(p): b = max(0, min(1, (e.x + .01 - p.x) / .07)); return (-1 + .6 * b, .25 * p.y / .07, -.12 - .75 * min(1, abs(p.y) / .07) - 1.6 * b)
    fl = k.natural(flow, up=.6)
    k.drop('scalp')
    k.mane('fabric_cotton__2B201A', hl, lambda p: .008 + .013 * max(0, min(1, (p.z - ez - .040) / .05)) * (1 if p.x > e.x - .03 else .6) - .0055 * (p.z < ez + .030 and p.x > e.x + .004) - .005 * max(0, min(1, (e.z + .03 - p.z) / .06)),
           fl[0], n=1000, length=lambda p: .085 if p.z > ez + .034 or p.x < e.x else .034, w=.0040, t=.0021, lift=.0019, base='fabric_cotton__251B16', seed=11, dense=fl[1])
    k.shades('way', mat='frame_tort', lens='glass_dark', w=.0305, h=.0235, gap=.0060, wire=.0030)
    k.brows('fabric_cotton__2A1F19'); k.tufts([(-.004, .0092), (.013, .0092), (.025, .0060), (.034, .0010), (.041, .0045)], [.0038, .0045, .0040, .0027, .0009], 'fabric_cotton__1E1613', n=80, r=.0012, thick=.0036, tilt=.09)   # the fake moustache, not quite straight
    nz = k.b('neck_01'); bv = k.cloth_bvh('body', 'outfit', 'jacket'); red = 'fabric_cotton__A8322A'; sc = []                       # silk scarf: flat folds round the neck, ends tucked into the jacket
    for i, (z, o_, w) in enumerate(((.050, .0050, .013), (.036, .0085, .015), (.020, .0065, .014))):
        P = []
        for a in np.linspace(0, 2 * math.pi, 41)[:-1]:
            e = V((math.cos(a), math.sin(a), 0)); c0 = V((nz.x + .008, 0, nz.z + z - .022 * math.cos(a) + .003 * math.sin(3 * a + i * 2))); h = k.cloth_bvh('body').ray_cast(c0 + e * .2, -e, .2) if a == 0 or True else None; P.append((h[0] - c0).length if h[0] else .062)
        P = [min(.088, sorted((P[j - 1], P[j], P[(j + 1) % 40]))[1]) for j in range(40)]
        for _ in range(3): P = [(P[j - 1] + 2 * P[j] + P[(j + 1) % 40]) / 4 for j in range(40)]
        sc.append(k.tube([V((nz.x + .008 + math.cos(a) * (r + o_), math.sin(a) * (r + o_), nz.z + z - .022 * math.cos(a) + .003 * math.sin(3 * a + i * 2))) for a, r in zip(np.linspace(0, 2 * math.pi, 41)[:-1], P)], .01, 10, closed=True, flat=(.0052, w), up=(0, 0, 1)))
    fx = max(v.co.x for b_ in sc for v in b_.verts); kn = V((fx - .002, 0, nz.z + .006)); sc.append(k.ell(kn, (.0125, .0165, .0150), seg=18))
    for s, z1, w in ((1, -.150, .026), (-1, -.135, .024), (.25, -.155, .022)):
        P = [kn + V((-.003, 0, -.004))]
        for u in np.linspace(.12, 1, 7): h = k.on(bv, s * (.006 + .017 * u), kn.z + (z1 - .0) * u, .0085 + .003 * (abs(s) < .5)); P.append(h[0] if h else P[-1])
        P = k.spline(P, 3); n = len(P); bm = bmesh.new(); rows = []
        for i, p in enumerate(P):                                              # a pleated strip that opens out from the knot
            u = i / (n - 1); ww = .008 + (w - .008) * min(1, u * 2.2); rows.append([bm.verts.new(p + V((.0035 * math.cos(v * math.pi * 3) * min(1, u * 4) - .004 * v * v, v * ww, 0))) for v in np.linspace(-1, 1, 13)])
        [bm.faces.new((a[j], a[j + 1], b_[j + 1], b_[j])) for a, b_ in zip(rows, rows[1:]) for j in range(12)]; bm.normal_update()
        if sum(f.normal.x for f in bm.faces) < 0: bmesh.ops.reverse_faces(bm, faces=bm.faces[:])
        sc.append(bm)
    k.add('scarf', sc, red, like='body')
    p, n = k.on(k.cloth_bvh('outfit', 'jacket'), .108, k.b('spine_03').z + .070, .0035); sq = [k.slab([(-.020 + dx, 0), (.020 + dx, 0), (.004 + dx * 1.6, h_)], .0022, .0004) for dx, h_ in ((-.007, .026), (.005, .032), (.012, .022))]; M = Matrix.Translation(p) @ V((0, -1, 0)).rotation_difference(n).to_matrix().to_4x4()   # pocket square
    for i, b_ in enumerate(sq): b_.transform(M @ Matrix.Translation(V((0, -.0014 * i, 0))))
    k.add('square', sq, red, 'spine_03')
    y0 = -.083; PW, PH = .176, .262; zc = .030                                    # yesterday's paper, folded in half: the hand holds it by the side, fingers in front
    def bend(b): b.transform(Matrix.Translation(V((.004, 0, 0))) @ Matrix.Rotation(-.10, 4, 'Z')); [setattr(v.co, 'x', v.co.x - 1.5 * (v.co.y - y0) ** 2 + .012) for v in b.verts]; return b
    def sheet(x, w, h, z, t):
        bm = bmesh.new(); n = 12; rows = [[bm.verts.new((x + sx * t / 2, y0 - w / 2 + w * i / n, zz)) for sx, zz in ((-1, z - h / 2), (1, z - h / 2), (1, z + h / 2), (-1, z + h / 2))] for i in range(n + 1)]
        [bm.faces.new((a[j], a[(j + 1) % 4], b_[(j + 1) % 4], b_[j])) for a, b_ in zip(rows, rows[1:]) for j in range(4)]; bm.faces.new(rows[0]); bm.faces.new(rows[-1]); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); return bend(bm)
    def ink(yc, z, w, h, x=.0030, disc=False):
        bm = bmesh.new()
        if disc: bm.faces.new([bm.verts.new((x, yc + math.cos(a) * w / 2, z + math.sin(a) * h / 2)) for a in np.linspace(0, 2 * math.pi, 21)[:-1]])
        else:
            n = max(1, int(w / .012)); a, b = ([bm.verts.new((x, yc - w / 2 + w * i / n, zz)) for i in range(n + 1)] for zz in (z - h / 2, z + h / 2)); [bm.faces.new((a[i], a[i + 1], b[i + 1], b[i])) for i in range(n)]
        return bend(bm)
    def head(txt, size, z): b = k.text(txt, size, .012); b.transform(Matrix.Translation(V((.0030, y0, z))) @ Matrix(((0, 0, 1, 0), (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))); return bend(b)
    pz = zc + .010; col = [ink(y0 + (-.066 + .044 * c_), zc + .046 - .0088 * r_, .037, .0032) for c_ in range(4) for r_ in range(19) if not (c_ in (1, 2) and r_ < 10)]
    k.held([([sheet(0, PW, PH, zc, .0045), sheet(-.0052, PW - .006, PH - .010, zc + .002, .0040), ink(y0, pz + .010, .030, .040, .0036, True), ink(y0 + .0085, pz - .031, .008, .016, .0037)], 'cream'),        # the photo is his own: hair, dark glasses, moustache, scarf
            ([head('THE MESA TIMES', .029, zc + PH / 2 - .024), head('WHERE IS LORENZO?', .0205, zc + PH / 2 - .055), ink(y0, zc + PH / 2 - .041, .160, .0014), ink(y0, zc + PH / 2 - .068, .160, .0010), ink(y0, pz + .026, .036, .022, .0038, True), ink(y0, pz + .019, .033, .008, .0038),
              ink(y0 - .0078, pz + .010, .0125, .0100, .0041, True), ink(y0 + .0078, pz + .010, .0125, .0100, .0041, True), ink(y0, pz + .012, .008, .0016, .0041), ink(y0 - .0048, pz - .0015, .0105, .0032, .0041, True), ink(y0 + .0048, pz - .0015, .0105, .0032, .0041, True)], 'camera_black'),
            (col, 'rubber_grey'), ([ink(y0, pz, .080, .080, .0030)], 'tee_grey'), ([ink(y0, pz - .030, .060, .024, .0033, True), ink(y0, pz - .034, .060, .012, .0033)], 'canvas_navy'), ([ink(y0, pz - .016, .022, .010, .0039, True)], 'scarf_red')])
    c = H0 + V((0, 0, -.235)); tan = 'leather__7A4A2C'                           # leather holdall
    bag = k.fuse([k.box(c + V((0, 0, -.02)), (.44, .17, .20), .07, seg=4), k.box(c + V((0, 0, .05)), (.38, .10, .12), .04, seg=4)], .010, 6, 2200)
    band = [k.box(c + V((x, sy * .088, -.02)), (.028, .008, .17), .003) for x in (-.11, .11) for sy in (1, -1)]
    hd = [k.tube(k.spline([c + V((-.11, sy * .086, .05)), c + V((-.10, sy * .062, .13)), H0 + V((-.055, 0, -.004)), H0, H0 + V((.055, 0, -.004)), c + V((.10, sy * .062, .13)), c + V((.11, sy * .086, .05))], 5), .0085) for sy in (1, -1)]
    k.prop([([bag], tan), (band + hd, 'leather__3A241A'), ([k.box(c + V((0, 0, .112)), (.33, .012, .006), .002)] + [k.box(c + V((x, sy * .093, .045)), (.034, .006, .022), .002) for x in (-.11, .11) for sy in (1, -1)], 'brass')])


def flower(k, c, n, r, petals=7, layers=2):
    """an open rose at c facing n: rings of rounded petals; returns the meshes"""
    n = V(n).normalized(); u = n.orthogonal().normalized(); w = n.cross(u); out = [k.ell(V(c) + n * r * .25, (r * .34,) * 3, seg=10)]
    for j in range(layers):
        for i in range(petals):
            a = 2 * math.pi * (i + .5 * j) / petals; d = u * math.cos(a) + w * math.sin(a); b = k.ell((0, 0, 0), (r * .42, r * .36, r * .13), seg=8); M = Matrix((d, n.cross(d), n)).transposed().to_4x4()
            b.transform(Matrix.Translation(V(c) + d * r * (.58 - .2 * j) + n * r * (.12 + .16 * j)) @ M @ Matrix.Rotation(-(.35 + .4 * j), 4, 'Y')); out.append(b)
    return out


def bride(k):
    skirt_follow(k, keep=.12); k.o('body'); F = k.face(); k.brows('fabric_cotton__4E2C1C', h=(.0022, .0026, .0022, .0007), r=.0009)
    s1 = k.b('spine_01'); bv = k.cloth_bvh('outfit'); wz = s1.z + .035; r = []                       # red sash with a bow at the back
    A = np.linspace(0, 2 * math.pi, 49)[:-1]
    for a in A: d = V((math.cos(a), math.sin(a), 0)); h = bv.ray_cast(V((s1.x, 0, wz)) + d * .24, -d, .24); r.append((h[0] - V((s1.x, 0, wz))).length if h[0] else .12)
    r = [sorted((r[i - 1], r[i], r[(i + 1) % 48]))[1] for i in range(48)]; r = [(r[i - 1] + 2 * r[i] + r[(i + 1) % 48]) / 4 + .0045 for i in range(48)]; B = [V((s1.x + math.cos(a) * q, math.sin(a) * q, wz)) for a, q in zip(A, r)]; bk = B[24] + V((-.010, 0, 0))
    sash = [k.tube(B, .02, 8, closed=True, flat=(.0035, .024), up=(0, 0, 1)), k.ell(bk, (.012, .018, .018), seg=12)] + [k.tube(k.spline([bk, bk + V((-.014, s * .055, .036)), bk + V((-.010, s * .10, .004)), bk + V((-.012, s * .055, -.026)), bk], 6), .012, 8, flat=(.003, .017), up=(1, 0, 0)) for s in (1, -1)] + [k.tube(k.spline([bk, bk + V((-.030, s * .025, -.09)), bk + V((-.055, s * .050, -.22))], 5), .012, 8, flat=(.0025, .018), up=(1, 0, 0)) for s in (1, -1)]
    k.add('sash', sash, 'fabric_cotton__B23A26', weights=k.trunk('outfit'))
    hv = k.cloth_bvh('body', 'hair'); top = k.o('hair'); zt = max(v.co.z for v in top.data.vertices); c = V((F['hx'], 0, zt - .10)); bm = bmesh.new(); G = []     # short veil from a comb of flowers, over the back of the hair to the shoulders
    for i in range(15):
        t = i / 14; row = []
        for j in range(33):
            a = (j / 32 - .5) * math.radians(168); d0 = V((-math.cos(a), math.sin(a), 0))
            if t < .45: e = math.radians(8 + 58 * (1 - t / .45)); d = (d0 * math.cos(e) + V((0, 0, 1)) * math.sin(e)).normalized(); h = hv.ray_cast(c + d * .3, -d, .3); q = (h[0] if h[0] else c + d * .1) + d * (.004 + .015 * min(1, i / 3))
            else: q = G[-1][j] + d0 * (.005 + .0026 * math.sin(j * 1.35)) + V((0, 0, -.030))
            row.append(q)
        G.append(row)
    G = [[(G[max(0, i - 1)][j] + G[i][j] * 2 + G[min(14, i + 1)][j] + G[i][max(0, j - 1)] + G[i][min(32, j + 1)]) / 6 for j in range(33)] for i in range(15)]
    Vv = [[bm.verts.new(p) for p in row] for row in G]; [bm.faces.new((Vv[i][j], Vv[i][j + 1], Vv[i + 1][j + 1], Vv[i + 1][j])) for i in range(14) for j in range(32)]; bm.normal_update()
    k.add('veil', bm, 'fabric_cotton__FBF7EF', 'head')
    fl, fr_ = [], []
    for i, a in enumerate(np.linspace(-1.05, 1.05, 7)): d = V((-.12, math.sin(a), math.cos(a) * 1.1)).normalized(); h = hv.ray_cast(c + d * .3, -d, .3); (fl if i % 2 else fr_).extend(flower(k, h[0] + d * .008, d, .017)) if h[0] else 0
    k.add('crownA', fl, 'plastic_char__F4E3DA', 'head'); k.add('crownB', fr_, 'plastic_char__D8705A', 'head')
    H = [V((x, 0, 0)) for x in (0,)]; P = {m: [] for m in ('plastic_char__F4E3DA', 'plastic_char__D8705A', 'plastic_char__B23A26')}; rn = np.random.default_rng(5); lv = []                      # bouquet: stems through the fist, flowers in front
    ct = H0 + V((.105, -.004, .012)); keys = list(P)
    for i in range(17):
        z = 1 - 1.15 * (i + .5) / 17; a = i * 2.39996; q = math.sqrt(max(0, 1 - z * z)); d = V((z, q * math.cos(a), q * math.sin(a))); P[keys[i % 3]] += flower(k, ct + V((d.x * .055, d.y * .080, d.z * .080)), d, .034 if i % 3 else .029, 6)
    for i in range(12): a = i * 2 * math.pi / 12; d = V((-.25, math.cos(a), math.sin(a))); lv.append(k.tube([ct + d * .045, ct + d * .090 + V((.012, 0, 0)), ct + d * .125 + V((-.004, 0, 0))], [.012, .014, .002], 6, flat=None))
    st = [k.tube([ct + V((-.02, y, z_)), H0 + V((0, y * .45, z_ * .45)), H0 + V((-.085, y * 1.1, z_ * 1.1))], .0038, 6) for y, z_ in ((0, 0), (.012, .006), (-.012, .006), (.006, -.011), (-.007, -.011), (0, .013))]
    k.prop([(b, m) for m, b in P.items()] + [(lv + st, 'plant_leaf' if False else 'plastic_char__4F7A4C'), ([k.cyl(H0 + V((-.045, 0, 0)), H0 + V((.050, 0, .004)), .0125, .0135, 14)], 'fabric_cotton__F6F0E6')])


def groom(k):
    F = k.face(); k.brows('fabric_cotton__1F1A1C'); jacket_hem(k); bv = k.cloth_bvh('outfit'); p, n = k.on(bv, .092, k.b('spine_03').z + .075, .006)       # a rose on the lapel
    k.add('rose', flower(k, p, n, .020), 'plastic_char__B23A26', 'spine_03'); k.add('leaf', [k.ell(p + V((-.001, s * .016, -.014)), (.003, .010, .006), (s * .6, 0, 0), 10) for s in (1, -1)], 'plastic_char__4F7A4C', 'spine_03')
    c = H0 + V((0, 0, -.140)); bm = bmesh.new(); prof = [(0, .112), (.050, .116), (.075, .108), (.086, .085), (.092, .040), (.095, .006), (.110, .001), (.140, .000), (.152, .006), (.152, .010), (.138, .005), (.108, .006)]; S = 40; rows = []            # his hat, held by the brim, crown outwards
    for r_, h_ in prof:
        rows.append([bm.verts.new(c + V((math.cos(a) * r_ * 1.05, -h_ + (.012 * max(0, 1 - abs(math.cos(a)) * 1.4) if h_ > .10 else 0), math.sin(a) * r_ * .93))) for a in np.linspace(0, 2 * math.pi, S + 1)[:-1]] if r_ else [bm.verts.new(c + V((0, -h_ + .010, 0)))])
    [bm.faces.new((rows[0][0], rows[1][j], rows[1][(j + 1) % S])) for j in range(S)]; [bm.faces.new((a[j], a[(j + 1) % S], b_[(j + 1) % S], b_[j])) for a, b_ in zip(rows[1:], rows[2:]) for j in range(S)]; bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    k.prop([([bm], 'fabric_cotton__EFE4CE'), ([k.tube([c + V((math.cos(a) * .0985, -.018, math.sin(a) * .0875)) for a in np.linspace(0, 2 * math.pi, 41)[:-1]], .01, 8, closed=True, flat=(.0022, .012), up=(0, 1, 0))], 'fabric_cotton__26262C')])


def handy(k):
    c = H0; st = 'camera_chrome'                                                # an adjustable wrench, gripped by its handle, jaws forward
    ja = [k.box(c + V((.155, 0, .0)), (.05, .016, .044), .006), k.box(c + V((.192, 0, .022)), (.045, .015, .017), .004, (0, -.25, 0)), k.box(c + V((.188, 0, -.020)), (.036, .015, .015), .004, (0, .25, 0)), k.cyl(c + V((.165, -.012, -.012)), c + V((.165, .012, -.012)), .008, seg=12)]
    k.prop([([k.box(c + V((.035, 0, 0)), (.21, .013, .026), .005)] + ja, st), ([k.box(c + V((-.01, 0, 0)), (.115, .018, .031), .007)], 'trigger_red')])
    bv = k.cloth_bvh('outfit', 'body'); z = k.b('pelvis').z + .045; pts = []       # tool belt with two pouches, a hammer and a tape
    for a in np.linspace(0, 2 * math.pi, 41)[:-1]:
        d = V((math.cos(a), math.sin(a), 0)); h = bv.ray_cast(V((k.b('pelvis').x, 0, z)) + d * .35, -d); pts.append((h[0] if h[0] else V((k.b('pelvis').x, 0, z)) + d * .17) + d * .006)
    r = [(p - V((k.b('pelvis').x, 0, z))).length for p in pts]; r = [max(r[(i + u) % 40] for u in (-1, 0, 1)) for i in range(40)]; pts = [V((k.b('pelvis').x, 0, z)) + (p - V((k.b('pelvis').x, 0, z))).normalized() * q for p, q in zip(pts, r)]
    k.add('belt', [k.tube(pts, .02, 8, closed=True, flat=(.005, .021), up=(0, 0, 1))], 'leather__6B4326', 'pelvis')
    P = [pts[6], pts[34]]; po, tl, hd = [], [], []
    for p in P: d = (p - V((k.b('pelvis').x, 0, z))).normalized(); a = math.atan2(d.y, d.x); po += [k.box(p + d * .022 + V((0, 0, -.055)), (.045, .105, .13), .012, (0, 0, a)), k.box(p + d * .046 + V((0, 0, -.075)), (.014, .08, .07), .006, (0, 0, a))]
    d = (P[0] - V((k.b('pelvis').x, 0, z))).normalized(); q = P[0] + d * .024; tl.append(k.cyl(q + V((0, .02, -.02)), q + V((0, .02, .065)), .009, seg=10)); hd.append(k.box(q + V((0, .02, .075)), (.028, .075, .026), .005)); tl.append(k.cyl(q + V((0, -.028, -.02)), q + V((0, -.028, .055)), .010, .008, 10))
    k.add('pouches', po, 'leather__7E5230', 'pelvis'); k.add('tools', tl, 'trigger_red', 'pelvis'); k.add('hammer', hd, 'camera_chrome', 'pelvis')
    bk = k.on(bv, 0, z, .012)
    if bk: k.add('buckle', [k.box(bk[0], (.008, .05, .042), .003)], 'brass', 'pelvis')


def runner(k):
    src = k.o('outfit'); nk = k.b('neck_01'); s1 = k.b('spine_01'); cx = k.b('spine_02').x; gn = {g.index: g.name for g in src.vertex_groups}  # the vest: the shirt's own torso, lifted off it
    zlo, sh = s1.z - .035, k.b('upperarm_l'); ay = abs(sh.y); fold = nk.z - .20                                # clean straight cuts: hem, collar, armholes, front opening
    bm = bmesh.new(); bm.from_mesh(src.data); [bm.verts.layers.deform.remove(q) for q in list(bm.verts.layers.deform.values())]
    bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.calc_center_median().z < zlo - .05], context='FACES'); bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=.0004)
    def cut(p, n, where=lambda c: True):
        fs = [f for f in bm.faces if where(f.calc_center_median())]; gm = list({e for f in fs for e in f.edges} | {v for f in fs for v in f.verts}) + fs
        bmesh.ops.bisect_plane(bm, geom=gm, plane_co=p, plane_no=n, dist=1e-5)
    front = lambda c: c.x > cx - .01 and abs(c.y) < .16
    cut(V((0, 0, zlo)), V((0, 0, 1))); arms = []
    for sg in (1, -1):
        p = V((0, sg * (ay - .040), sh.z + .05)); n = V((0, sg * .15, .030)).normalized(); cut(p, n, lambda c, sg=sg: c.y * sg > 0); arms.append((sg, p, n))
        cut(V((0, sg * .010, 0)), V((0, sg, 0)), lambda c: front(c) and c.z < fold + .03)
        cut(V((0, sg * .010, fold)), V((0, sg, -.42)).normalized(), lambda c: front(c) and c.z > fold - .03)
    bad = []
    for f in bm.faces:
        c = f.calc_center_median(); vee = front(c) and abs(c.y) < .010 + max(0, c.z - fold) * .42
        if c.z < zlo or vee or any(c.y * sg > 0 and (c - p).dot(n) > 0 for sg, p, n in arms): bad.append(f)
    bmesh.ops.delete(bm, geom=bad, context='FACES'); bm.verts.ensure_lookup_table(); seen, best = set(), []   # keep only the largest piece per side
    parts = []
    for v in bm.verts:
        if v in seen: continue
        st, pc = [v], []; seen.add(v)
        while st:
            q = st.pop(); pc.append(q)
            for e in q.link_edges:
                o = e.other_vert(q)
                if o not in seen: seen.add(o); st.append(o)
        parts.append(pc)
    top = max(map(len, parts)); bmesh.ops.delete(bm, geom=[v for pc in parts if len(pc) < top * .2 for v in pc], context='VERTS')
    bm.normal_update(); nr = {v: v.normal.copy() for v in bm.verts}
    for v in bm.verts: v.co += nr[v] * .014
    g = bmesh.ops.solidify(bm, geom=bm.faces[:], thickness=.006); k.add('vest', bm, 'fabric_twill__E3C52B', weights=k.trunk('outfit', .25))
    bv = k.cloth_bvh('vest'); strips = []                                             # reflective bands, following the vest
    for z in (s1.z + .03, s1.z + .12):
        P = []
        for a in np.linspace(0, 2 * math.pi, 49)[:-1]:
            d = V((math.cos(a), math.sin(a), 0)); h = bv.ray_cast(V((cx, 0, z)) + d * .5, -d); P.append((h[0] if h[0] else V((cx, 0, z)) + d * .15) + d * .002)
        strips.append(k.tube(P, .02, 8, closed=True, flat=(.0022, .021), up=(0, 0, 1)))
    k.add('bands', strips, 'plastic_char__FFF1CA', like='vest')
    bd = k.o('body'); ov = k.cloth_bvh('outfit'); ob = bmesh.new(); ob.from_mesh(src.data); rim = KDTree(sum(v.is_boundary for v in ob.verts)); [rim.insert(v.co, v.index) for v in ob.verts if v.is_boundary]; rim.balance(); ob.free()
    for v in bd.data.vertices:                                                        # sink skin that sits close under the shirt
        q = ov.find_nearest(v.co, .02)
        if q[0] and rim.find(v.co)[2] > .03: v.co -= v.normal * .008
    F = k.face(); e = F['ear']; sd = V((e.x + .006, -e.y - .004, e.z + .004)); mw = V((F['mouth'].x - .012, -.050, F['mouth'].z - .004))      # headset for phoning in orders: his hand goes to the earpiece
    k.add('headset', [k.ell(sd, (.016, .009, .021), seg=16), k.tube(k.spline([sd + V((.004, -.006, -.012)), sd.lerp(mw, .55) + V((0, -.016, -.006)), mw], 6), .0024, 8), k.ell(mw, (.0085, .0055, .0055), seg=12)], 'camera_black', 'head')
    zb = F['L'].z + .056; B = k.band(zb, .0105, tilt=-.10, roles=('body',), snug=0); rad = [((p.xy - V((F['hx'], 0))).length, math.atan2(p.y, p.x - F['hx'])) for p in B]
    bz = lambda p: abs(p.z - zb - .1 * (p.x - F['hx']))                                  # close-cropped curls, held flat under the band
    k.mane('fabric_cotton__241E1F', k.hairline(front=.060, temple=.050, burn=-.012, nape=-.030, widow=0), lambda p: .0035 + .0085 * max(0, min(1, (bz(p) - .014) / .02)) * (1 if p.z > zb else .55), lambda p: (-.3, .4 * p.y / .07, -1), n=1400, length=.016, m=4, w=.0030, t=.0026, lift=.0022, wave=lambda p, s: 2.2 * math.sin(s * 330 + p.y * 200), base='fabric_cotton__1C1718')
    k.add('sweatband', [k.tube(B, .017, 10, closed=True, flat=(.0036, .0140), up=(0, 0, 1))], 'fabric_cotton__FFF1CA', 'head')


def opal(k):
    k.drop('scalp')
    F = k.face(); e = F['ear']; ez = F['L'].z                                             # short silver waves, tucked under the sun hat
    bump = lambda p: .0036 * math.sin(p.z * 165 + p.x * 40)
    fl = k.natural(lambda p: (-.5, .5 * p.y / .07, -.9 - .5 * max(0, min(1, (e.x + .01 - p.x) / .06))), up=0); hl = k.hairline(front=.026, temple=.012, burn=-.024, over=.018, nape=-.046, widow=0); hl0 = hl; hl_ = lambda p: min(hl0(p), .02 * (math.hypot((p.x - e.x) / .022, (p.z - e.z) / .037) - 1)); k.shell('under', 'fabric_cotton__A7A298', lambda c, n: hl_(c) > .001 and c.z < ez + (.022 if c.x < e.x + .02 else .034), .0028); hl = lambda p: min(hl_(p), ez + .030 - p.z)     # stops under the brim
    k.mane('fabric_cotton__BDB8AE', hl, lambda p: (.021 + bump(p) - .009 * max(0, min(1, (e.z - .005 - p.z) / .05)) - .009 * max(0, min(1, (ez + .020 - p.z) / .03)) * (p.x > e.x + .004)) * (1 - .8 * max(0, min(1, (p.z - ez - .040) / .02))),
           fl[0], n=950, length=lambda p: max(.022, min(.048, (p.z - e.z + .046) * 1.1)) if p.x < e.x else .026, w=.0040, t=.0023, lift=.0028, lo=.3, wave=lambda p, s: .6 * math.sin(p.z * 150 + 8 * abs(p.y) + 1), base='fabric_cotton__A7A298',
           grey=('fabric_cotton__A19B91', lambda p: .25), keep=lambda p: p.z < ez + .024, dense=fl[1])


FN = dict(Opal=opal, Bride=bride, Groom=groom, Handy=handy, Runner=runner, Rusty=rusty, Marge=marge, Buck=buck, Saint=saint, Pip=pip, Ghost=ghost, Lorenzo=lorenzo)


def build(N):
    k = Kit(N); FN[N['NAME']](k); bpy.context.view_layer.update()
    print('vip pieces', N['NAME'], sorted(o.name for o in bpy.data.objects if o.type == 'MESH'))
