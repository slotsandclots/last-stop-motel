"""Polish helpers for the hand-made Phase 2 cast (used by build.py only): per-texel position maps, soft beard edges,
fine hair texture, Dot's smock skirt + apron. Coordinates are MPFB build space (x = character's left, -y = front, z up)."""
import numpy as np, math
import texkit as T


def ss(e0, e1, t):
    t = np.clip((t - e0) / (e1 - e0), 0, 1); return t * t * (3 - 2 * t)


def attr_raster(obj, attrs, size):
    """Interpolates per-vertex attributes (n, k) over the UV layout. Returns (size, size, k) + coverage mask."""
    me = obj.data; me.calc_loop_triangles(); uvl = me.uv_layers.active.data
    out = np.zeros((size, size, attrs.shape[1]), np.float32); cov = np.zeros((size, size), bool)
    for t in me.loop_triangles:
        uv = np.array([uvl[l].uv[:] for l in t.loops]) * size; uv[:, 1] = size - uv[:, 1]
        A = attrs[list(t.vertices)]
        x0, y0 = np.floor(uv.min(0) - 1).astype(int); x1, y1 = np.ceil(uv.max(0) + 1).astype(int)
        x0, y0, x1, y1 = max(x0, 0), max(y0, 0), min(x1, size), min(y1, size)
        if x1 <= x0 or y1 <= y0: continue
        gx, gy = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5)
        (ax, ay), (bx, by), (cx, cy) = uv
        den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
        if abs(den) < 1e-9: continue
        w0 = ((by - cy) * (gx - cx) + (cx - bx) * (gy - cy)) / den; w1 = ((cy - ay) * (gx - cx) + (ax - cx) * (gy - cy)) / den
        w2 = 1 - w0 - w1; e = -.04
        m = (w0 >= e) & (w1 >= e) & (w2 >= e)
        val = w0[..., None] * A[0] + w1[..., None] * A[1] + w2[..., None] * A[2]
        sub = out[y0:y1, x0:x1]; sub[m] = val[m]; cov[y0:y1, x0:x1] |= m
    return out, cov


def norm_noise(rng, shape, blurs):
    n = rng.random(shape).astype(np.float32)
    for r, ax in blurs: n = T._box1(T._box1(n, r, ax), r, ax)
    return (n - n.mean()) / (n.std() + 1e-6)


def strand_noise(P, yc, seed=11, rad=.085):
    """Short vertical hair strokes in object space (so UV rotation/seams do not matter)."""
    rng = np.random.default_rng(seed)
    n = .7 * norm_noise(rng, (1024, 1024), [(9, 0), (1, 1)]) + .5 * norm_noise(rng, (1024, 1024), [(22, 0), (4, 1)])
    s = np.arctan2(P[..., 0], -(P[..., 1] - yc)) * rad
    iu = ((s / .30) * 1024).astype(int) % 1024; iv = ((P[..., 2] + .25 * np.abs(s)) / .30 * 1024).astype(int) % 1024
    return n[iv, iu]


def hair_strip_texture(w, h, hexcol, grey, seed=5):
    """Opaque fine strands along v (row 0 = hidden root side under the scarf), ragged tapering tips at the bottom rows."""
    rng = np.random.default_rng(seed)
    n = .6 * norm_noise(rng, (h, w), [(120, 0), (1, 1)]) + .6 * norm_noise(rng, (h, w), [(200, 0), (6, 1)])
    base = T.to_lin(T.hexrgb(hexcol)); gr = T.to_lin(T.hexrgb('9A938C'))
    g = np.clip(norm_noise(rng, (h, w), [(300, 0), (2, 1)]) * .8 - .1, 0, 1)[..., None] * grey
    lin = (base * (1 - g) + gr * g) * np.clip(1 + .42 * n, .3, 2.2)[..., None]
    tip = .80 + .07 * norm_noise(rng, (1, w), [(1, 1)])[0] + .05 * norm_noise(rng, (1, w), [(9, 1)])[0]
    v = (np.arange(h) / h)[:, None]
    al = np.clip((np.clip(tip, .5, .95)[None] - v) * 6 + .5 + .30 * n * (v > .45), 0, 1)      # hairs thin out toward the hairline
    al[v[:, 0] < .45] = 1
    return np.dstack([T.to_srgb(lin), al])


def scarf_texture(size, shade, hexcol, seed=6):
    '''shade: (rows, cols) fold shading from the cap grid (row 0 = crown); the last 1/16 is plain cloth for knot + tails.'''
    from PIL import Image
    rng = np.random.default_rng(seed); h = size - size // 16
    sh = np.asarray(Image.fromarray(np.concatenate([shade, shade[:, :1]], 1).astype(np.float32)).resize((size, h), Image.BICUBIC))
    sh = np.concatenate([sh, np.full((size - h, size), .95, np.float32)])
    weave = 1 + .045 * norm_noise(rng, (size, size), [(1, 0)]) + .045 * norm_noise(rng, (size, size), [(1, 1)])
    st = np.exp(-((np.arange(size) - h * .955) / 3.) ** 2)[:, None]                       # hem stitching
    lin = T.to_lin(T.hexrgb(hexcol))[None, None] * (np.clip(sh, .3, 1.25) * weave * (1 - .3 * st))[..., None] ** np.array([.9, 1.1, 1.1])
    return np.dstack([T.to_srgb(lin), np.ones((size, size))])


def curl_noise(size, seed=4):
    """Aperiodic tight-curl pattern: domain-warped ridged noise at two scales. ~N(0,1)."""
    rng = np.random.default_rng(seed)
    wx, wy = (norm_noise(rng, (size, size), [(7, 0), (7, 1)]) * 7 for _ in range(2))
    yy, xx = np.mgrid[0:size, 0:size]
    out = 0
    for r, k in ((3, .7), (6, .5)):
        n = norm_noise(rng, (size, size), [(r, 0), (r, 1)])
        n = n[(yy + wy).astype(int) % size, (xx + wx).astype(int) % size]
        out = out + k * (1 - np.abs(n) * 1.25)
    return (out - out.mean()) / out.std()


# ---------------------------------------------------------------- Dot: smock skirt + apron
# free rectangles of the male_worksuit01 atlas (u0, v0, u1, v1), v up
TEAL_R = (.705, .815, .835, .985); CREAM_R = (.855, .815, .985, .985)


def paint_dot(a, nrm_path, out_nrm):
    """Paints the skirt and apron cloth into the free atlas rectangles; returns colour, writes a patched normal map."""
    from PIL import Image
    S = a.shape[0]; rng = np.random.default_rng(2)
    nm = np.asarray(Image.open(nrm_path).convert('RGB').resize((S, S), Image.LANCZOS)).astype(np.float32) / 255
    nm = nm.copy()
    for (u0, v0, u1, v1), hx in ((TEAL_R, '2F7F86'), (CREAM_R, 'F2E6CF')):
        m = 10; x0, x1 = int(u0 * S) - m, int(u1 * S) + m; y0, y1 = int((1 - v1) * S) - m, int((1 - v0) * S) + m
        h, w = y1 - y0, x1 - x0
        X, Y = np.meshgrid((np.arange(w) - m) / (w - 2 * m), (np.arange(h) - m) / (h - 2 * m))      # 0..1, Y down
        H = .10 * norm_noise(rng, (h, w), [(1, 0)]) + .10 * norm_noise(rng, (h, w), [(1, 1)])
        H += .5 * norm_noise(rng, (h, w), [(60, 0), (7, 1)]) * np.clip(Y + .2, 0, 1)                 # soft vertical drape
        shade = 1 + .035 * norm_noise(rng, (h, w), [(1, 0), (1, 1)]) + .05 * norm_noise(rng, (h, w), [(60, 0), (7, 1)])
        def line(d, wd): return np.exp(-(d / wd) ** 2)
        seam = line(Y - .93, .007)
        if hx == 'F2E6CF':
            seam = np.maximum(seam, np.maximum(line(X - .05, .008), line(X - .95, .008)) * (Y < .93))
            inx = (X > .27) & (X < .73); iny = (Y > .24) & (Y < .62)                                 # wide front pocket
            pk = np.maximum(np.maximum(line(X - .27, .009), line(X - .73, .009)) * iny, np.maximum(line(Y - .24, .010), line(Y - .62, .009)) * inx)
            pk = np.maximum(pk, line(X - .5, .006) * iny); seam = np.maximum(seam, pk)
        shade *= 1 - .30 * seam; H -= 2.2 * seam
        a[y0:y1, x0:x1, :3] = T.to_srgb(T.to_lin(T.hexrgb(hx))[None, None] * np.clip(shade, .4, 1.3)[..., None]); a[y0:y1, x0:x1, 3] = 1
        gy, gx = np.gradient(T.blur(H.astype(np.float32), 1)); k = 1.3
        v = np.dstack([-gx * k, gy * k, np.ones_like(H)]); v /= np.linalg.norm(v, axis=-1, keepdims=True)
        nm[y0:y1, x0:x1] = v * .5 + .5
    Image.fromarray((np.clip(nm, 0, 1) * 255 + .5).astype(np.uint8)).save(out_nrm)
    return a


def hull_radius(P, c, th):
    """Distance from c to the convex hull of 2D points P along each angle."""
    pts = sorted(set(map(tuple, np.round(P, 5))))
    def half(ps):
        h = []
        for p in ps:
            while len(h) > 1 and (h[-1][0] - h[-2][0]) * (p[1] - h[-2][1]) - (h[-1][1] - h[-2][1]) * (p[0] - h[-2][0]) <= 0: h.pop()
            h.append(p)
        return h[:-1]
    H = np.array(half(pts) + half(pts[::-1])) - c; E = np.roll(H, -1, 0) - H
    n = np.c_[E[:, 1], -E[:, 0]]; d = (n * H).sum(1)
    D = np.c_[np.cos(th), np.sin(th)] @ n.T
    with np.errstate(divide='ignore'): r = np.where(D > 1e-9, d[None] / D, np.inf)
    return r.min(1)


def dot_skirt(outfit, arm, S):
    """Adds a teal smock skirt, a cream apron skirt, waistband and bow to the outfit object (same slot, joined)."""
    import bpy
    from mathutils import Vector
    from mathutils.kdtree import KDTree
    me = outfit.data; co = np.array([v.co[:] for v in me.vertices]); names = [g.name for g in outfit.vertex_groups]
    bones = [n for n in names if n in arm.data.bones]; bi = {n: i for i, n in enumerate(bones)}
    W0 = np.zeros((len(co), len(bones)), np.float32)
    for v in me.vertices:
        for g in v.groups:
            if names[g.group] in bi: W0[v.index, bi[names[g.group]]] = g.weight
    W0 /= np.maximum(W0.sum(1, keepdims=True), 1e-6)
    kd = KDTree(len(co)); [kd.insert(c, i) for i, c in enumerate(co)]; kd.balance()
    zt, zh = S['top'], S['hem']; c = np.array([0, -.03]); NT, NR = 48, 13
    th = -np.pi / 2 + np.arange(NT) * 2 * np.pi / NT               # column 0 = front centre
    zs = np.linspace(zt, zh, NR); R = []
    core = np.abs(co[:, 0]) < .24
    for z in zs:
        m = core & (np.abs(co[:, 2] - z) < .02); R.append(hull_radius(co[m, :2], c, th))
    R = np.array(R)
    for r in range(1, NR): R[r] = np.maximum(R[r], R[r - 1] - .004)       # hangs from the hips, never tucks back in
    for _ in range(3): R = (np.roll(R, 1, 1) + np.roll(R, -1, 1) + 2 * R) / 4
    R[1:-1] = (R[:-2] + R[2:] + 2 * R[1:-1]) / 4
    t = np.linspace(0, 1, NR)[:, None]
    fold = np.cos(9 * th + .6 * np.sin(2 * th))[None] * .0065 * t ** 1.3
    Rs = R + .006 + .014 * t + fold
    def ring(rad, z): return np.c_[c[0] + rad * np.cos(th), c[1] + rad * np.sin(th), np.full(NT, z)]
    G = np.array([ring(Rs[r], zs[r]) for r in range(NR)])
    # weights: nearest cloth, then diffused over the ring grid (blends left/right thigh across the front and back)
    Wg = np.array([[W0[kd.find(Vector(p))[1]] for p in row] for row in G])
    for _ in range(14):
        up = np.concatenate([Wg[:1], Wg[:-1]]); dn = np.concatenate([Wg[1:], Wg[-1:]])
        Wn = (np.roll(Wg, 1, 1) + np.roll(Wg, -1, 1) + .5 * up + .5 * dn + Wg) / 4; Wn[0] = Wg[0]; Wg = Wn
    V, F, UV, W = [], [], [], []
    def grid(P, wt, uv, closed=False):
        nr, nc = P.shape[:2]; b = len(V)
        V.extend(P.reshape(-1, 3)); W.extend(wt.reshape(-1, wt.shape[-1]))
        for r in range(nr - 1):
            for q in range(nc if closed else nc - 1):
                q2 = (q + 1) % nc
                F.append((b + r * nc + q, b + (r + 1) * nc + q, b + (r + 1) * nc + q2, b + r * nc + q2))
                UV.append((uv(r, q), uv(r + 1, q), uv(r + 1, q + 1), uv(r, q + 1)))
    def rect(Rc, x, y): return (Rc[0] + (Rc[2] - Rc[0]) * x, Rc[3] - (Rc[3] - Rc[1]) * y)
    # skirt + turned-up hem inside
    P = np.concatenate([G, [ring(Rs[-1] - .004, zh + .001)], [ring(Rs[-1] - .010, zh + .035)]])
    Wp = np.concatenate([Wg, Wg[-1:], Wg[-2:-1]])
    ty = list(np.linspace(0, 1, NR)) + [1, .9]
    grid(P, Wp, lambda r, q: rect(TEAL_R, abs(((q / NT * 2) % 2) - 1), ty[r]), True)
    # apron: front sector of the same surface, 5 mm further out, slightly shorter
    hw = S['half']; cols = np.arange(-hw, hw + 1); na = NR - 1
    A = np.array([[np.r_[c + (Rs[r, q] + .0055) * np.array([np.cos(th[q]), np.sin(th[q])]), zs[r]] for q in cols % NT] for r in range(na)])
    Wa = Wg[:na][:, cols % NT]
    inn = np.array([[np.r_[c + (Rs[r, q] + .0005) * np.array([np.cos(th[q]), np.sin(th[q])]), zs[r]] for q in cols % NT] for r in range(na)])
    Pa = np.concatenate([inn[:, :1], A, inn[:, -1:]], 1); Wa2 = np.concatenate([Wa[:, :1], Wa, Wa[:, -1:]], 1)
    bot = Pa[-1:].copy(); bot[0, 1:-1] = inn[-1]; bot[..., 2] -= .0005
    Pa = np.concatenate([Pa, bot]); Wa2 = np.concatenate([Wa2, Wa2[-1:]])
    nc = Pa.shape[1]
    grid(Pa, Wa2, lambda r, q: rect(CREAM_R, min(max(q - 1, 0) / (nc - 3), 1), min(r / (na - 1), 1)))
    # waistband all round, over the top edges of both
    zb0, zb1 = zt - .022, zt + .016
    def rad_at(z):
        m = core & (np.abs(co[:, 2] - z) < .02); r = hull_radius(co[m, :2], c, th)
        for _ in range(3): r = (np.roll(r, 1) + np.roll(r, -1) + 2 * r) / 4
        return r
    rb = np.interp(zb0, zs[::-1], np.arange(NR)[::-1]); i0 = int(rb); f_ = rb - i0
    r_lo = Rs[i0] * (1 - f_) + Rs[i0 + 1] * f_ + .0075; r_hi = rad_at(zb1) + .010
    B = np.array([ring(r_lo - .007, zb0 + .001), ring(r_lo, zb0), ring((r_lo + r_hi) / 2 + .001, (zb0 + zb1) / 2), ring(r_hi, zb1), ring(r_hi - .010, zb1 - .001)])
    grid(B, np.repeat(Wg[:1], 5, 0), lambda r, q: rect(CREAM_R, .10 + .08 * (q % 2), .75 + .02 * r), True)
    # bow at the back
    qb = NT // 2; ctr = np.r_[c + (r_lo[qb] + .002) * np.array([np.cos(th[qb]), np.sin(th[qb])]), (zb0 + zb1) / 2]
    wb = Wg[0, qb]
    def blob(fn, nr, nc_):
        P = np.array([[fn(r / (nr - 1), q / nc_ * 2 * np.pi) for q in range(nc_)] for r in range(nr)])
        grid(P, np.tile(wb, (nr, nc_, 1)), lambda r, q: rect(CREAM_R, .10 + .01 * (q % 4), .75 + .01 * r), True)
    for s in (1, -1):
        def loop(k, a, s=s):                                   # flattened teardrop loop
            wd = .021 * math.sin(math.pi * (k * .86 + .07)) ** .7
            q = np.array([s * (.004 + .068 * k), .004 + .007 * math.sin(math.pi * k) + .008 * np.cos(a), wd * np.sin(a) - .010 * k])
            return ctr + q
        blob(loop if s > 0 else (lambda k, a: loop(k, -a)), 6, 8)
        def tail(k, a, s=s):
            q = np.array([s * (.006 + .030 * k) + (.008 + .008 * k) * np.cos(a) * (0.02 if k in (0,) else 1), .003 + .010 * k + .0025 * np.sin(a), -.012 - .125 * k + .010 * s * np.cos(a) * k])
            return ctr + q
        blob(lambda k, a: tail(k, -a), 5, 6)
    blob(lambda k, a: ctr + np.array([.013 * math.sin(math.pi * k) * np.cos(a), .006 + .010 * math.sin(math.pi * k) * np.sin(-a), .014 * math.cos(math.pi * k)]), 6, 8)
    V = np.array(V); W = np.array(W)
    m2 = bpy.data.meshes.new('skirt'); m2.from_pydata(V.tolist(), [], F); lay = m2.uv_layers.new(name=me.uv_layers.active.name)
    for p, uv in zip(m2.polygons, UV):
        p.use_smooth = True
        for li, u in zip(p.loop_indices, uv): lay.data[li].uv = u
    o2 = bpy.data.objects.new('skirt', m2); bpy.context.scene.collection.objects.link(o2)
    o2.parent = outfit.parent; o2.matrix_world = outfit.matrix_world.copy()
    for n, i in bi.items():
        idx = np.nonzero(W[:, i] > .005)[0]
        if len(idx):
            vg = o2.vertex_groups.new(name=n)
            for j in idx: vg.add([int(j)], float(W[j, i]), 'REPLACE')
    m2.materials.append(me.materials[0])
    # winding: outward faces (columns run counter-clockwise seen from above, rows run down)
    m2.update(); q = m2.polygons[NT * 3]; out = Vector((q.center.x - c[0], q.center.y - c[1], 0)).dot(q.normal)
    print('skirt outward', round(out, 3), 'tris', 2 * len(F), 'hull hem r', R[-1].min().round(3), R[-1].max().round(3))
    if out < 0: m2.flip_normals()
    with bpy.context.temp_override(active_object=outfit, object=outfit, selected_objects=[outfit, o2], selected_editable_objects=[outfit, o2]):
        bpy.ops.object.join()
