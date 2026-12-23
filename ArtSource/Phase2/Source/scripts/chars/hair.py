"""Hair: scalp cap (grid between a hairline curve and the crown) + traced strand clumps, beards, curl puffs."""
import numpy as np, math
from ckit import *
from head import CH


def sph_dir(phi, e):
    return A((math.cos(e) * math.cos(phi), math.cos(e) * math.sin(phi), math.sin(e)))


def angles(P):
    Q = A(P) - CH
    return np.arctan2(Q[:, 1], Q[:, 0]), np.arctan2(Q[:, 2], np.hypot(Q[:, 0], Q[:, 1]))


def interp_deg(table, phi_deg):
    """table: [(|phi| deg, value)], symmetric unless table has negative keys."""
    keys = A([k for k, v in table]); vals = A([v for k, v in table])
    if keys.min() < 0: return np.interp(phi_deg, keys, vals)
    return np.interp(np.abs(phi_deg), keys, vals)


DEFAULT_LINE = [(0, 37), (30, 31), (55, 14), (70, -10), (82, -12), (92, 14), (112, 12), (125, -16), (150, -34), (180, -40)]


def cap(name, f_head, line=DEFAULT_LINE, thick=((0, .012),), top_extra=.006, cols=44, rows=11, mat='hair',
        part_deg=None, part_depth=.004, edge=.010, e_top=88.0, lift_fn=None, **kw):
    """Hair cap: rows from the hairline (thickness 0) up to the crown. thick: [(|phi|, metres)] base thickness."""
    phis = np.radians(np.linspace(-180, 180, cols, endpoint=False) + 180 / cols)
    pd = np.degrees(phis)
    eh = np.radians(interp_deg(line, pd))
    O = []; Dd = []; SS = []
    for r in range(rows):
        s = (r / (rows - 1)) ** .8
        e = eh + (np.radians(e_top) - eh) * s
        for j, p in enumerate(phis):
            O.append(CH); Dd.append(sph_dir(p, e[j])); SS.append(s)
    O = A(O); Dd = A(Dd); SS = A(SS)
    t = S.ray_hit(f_head, O, Dd, .2, 90)
    P = O + Dd * t[:, None]
    G = nrm(S.grad(f_head, P))
    ph, el = angles(P)
    base = interp_deg(thick, np.degrees(ph))
    arc = (el - np.radians(interp_deg(line, np.degrees(ph)))) * 0.1      # metres above hairline (approx)
    T = (base + top_extra * sstep(np.radians(10), np.radians(70), el)) * sstep(0, edge, arc)
    if part_deg is not None:
        dp = np.abs(((np.degrees(ph) - part_deg + 180) % 360) - 180)
        front = sstep(-.05, .03, P[:, 0] - CH[0])
        T = T - part_depth * np.exp(-(dp / 5) ** 2) * front * sstep(np.radians(40), np.radians(60), el)
    if lift_fn is not None: T = T + lift_fn(P)
    V = P + G * (T[:, None] + .0006)
    F = grid_faces(rows, cols, closed_u=True, flip=False)
    tip = CH + A((0, 0, S.ray_hit(f_head, CH[None], A([[0, 0, 1.]]), .2)[0])) + A((0, 0, T.max()))
    V = np.vstack([V, tip]); ci = len(V) - 1; base_i = (rows - 1) * cols
    for c in range(cols): F.append((base_i + c, base_i + (c + 1) % cols, ci))
    UV = grid_uv(rows, cols, True, us=np.linspace(0, 6, cols + 1), vs=np.linspace(1, .15, rows))
    UV += [[(6 * c / cols, .15), (6 * (c + 1) / cols, .15), (6 * (c + .5) / cols, .1)] for c in range(cols)]
    p = Part(name, V, F, UV, mat, tag='hair', **kw)
    fix_orient_sdf(p, f_head)
    p.T = T; p.P = P
    return p


def fix_orient_sdf(p, f):
    if orient_known(p): return p          # Fix 2
    s = 0
    for fc in p.F[:: max(1, len(p.F) // 40)]:
        pts = p.V[list(fc)]; n = nrm(np.cross(pts[1] - pts[0], pts[2] - pts[0])); c = pts.mean(0)
        s += f((c + n * .004)[None])[0] - f((c - n * .004)[None])[0]
    if s < 0: p.flip()
    return p


def cap_sdf(f_head, cap_part, extra=0.0):
    """Approximate SDF of the hair cap outer surface: head SDF minus local thickness (nearest cap sample)."""
    P = cap_part.P; T = cap_part.T
    def f(Q):
        Q = A(Q)
        d2 = ((Q[:, None, :] - P[None, ::3, :]) ** 2).sum(-1)
        idx = np.argmin(d2, 1) * 3
        return f_head(Q) - T[idx] - extra
    return f


def trace_clump(f_stick, f_avoid, p0, d0, L, n, steer, stick_until=.5, lift=.004, gravity=1.0, wave=(0, 0),
                margin=.006, curl=None):
    """Polyline of n points. f_stick: scalp surface (clump hugs it for t < stick_until). f_avoid: union SDF
    (head+cap, body) the clump must stay outside of. steer(p, t) -> desired direction."""
    P = [A(p0)]; d = nrm(d0); ds = L / (n - 1)
    for i in range(1, n):
        t = i / (n - 1)
        des = nrm(steer(P[-1], t))
        d = nrm(d * .55 + des * .45 + A((0, 0, -1)) * gravity * .25 * t)
        q = P[-1] + d * ds
        if wave[0]:
            side = nrm(np.cross(d, [0, 0, 1]) + 1e-6)
            q = q + side * wave[0] * math.sin(t * wave[1] * 2 * np.pi) * ds
        if t <= stick_until:
            q = S.project(f_stick, q[None], 4, lift)[0]
        dv = f_avoid(q[None])[0]
        if dv < margin:
            g = nrm(S.grad(f_avoid, q[None])[0]); q = q + g * (margin - dv)
        d = nrm(q - P[-1]); P.append(q)
    return A(P)


def clump_part(name, path, f_ref, width, thick, mat='hair', K=6, taper=(.85, .12), flat_to=None, uvw=.25,
               twist=0.0, tipcap=True, root_fade=0.0):
    """Lens-section tube along path. Width oriented tangent to surface of f_ref (flat side down)."""
    P = A(path); M = len(P)
    T = nrm(np.gradient(P, axis=0))
    G = nrm(S.grad(f_ref, P)) if f_ref is not None else np.tile(flat_to, (M, 1))
    N = nrm(G - (G * T).sum(1, keepdims=True) * T)
    # smooth the normals along the clump
    for _ in range(3):
        N[1:-1] = nrm(N[:-2] + 2 * N[1:-1] + N[2:]); N = nrm(N - (N * T).sum(1, keepdims=True) * T)
    B = np.cross(T, N)
    secs = []
    for i in range(M):
        t = i / (M - 1)
        wt = width * (taper[0] + (1 - taper[0]) * sstep(0, .15, t)) * (1 - (1 - taper[1]) * sstep(.55, 1, t))
        th = thick * (1 - .75 * sstep(.45, 1, t))
        if root_fade: th *= .12 + .88 * sstep(0, root_fade, t)     # emerges from the cap (no plank step)
        r = ring(K, th, wt, 2.0)
        r[:, 0] = np.where(r[:, 0] > 0, r[:, 0] * 1.0, r[:, 0] * .55)   # flatter underside
        if twist:
            a = twist * t; c, s = math.cos(a), math.sin(a)
            r = r @ A([[c, s], [-s, c]])
        secs.append(r)
    p = loft(name, P, A(secs), frames=(T, N, B), mat=mat, cap0='fan', cap1=(P[-1] + T[-1] * width * .3) if tipcap else None,
             uv_around=uvw, tag='hair')
    # v along length 0..1 (+ root offset)
    p.uv = [[(u, .05 + v * .9) for (u, v) in f] for f in p.uv]
    return p


# ---------------------------------------------------------------- beard / brows
def shell_region(name, f_head, mask_fn, thick, cols=40, rows=10, mat='hair', **kw):
    """Generic shell over a region of the head given by mask_fn(P)->0..1 weight (thickness * weight)."""
    raise NotImplementedError


def beard(name, head_part, f_head, thick=.006, moustache=True, mat='hair', full=1.0, h=None, open_w=.026, **kw):
    """Shell from the head mesh faces in the beard region, offset by a smooth mask. Review #6: an open mouth
    window (about 2 * open_w wide) so the lips are fully visible, plus a separate moustache shell above the lip
    that joins the beard at the mouth corners. Returns a list of parts."""
    fl = h['face_len'] if h else 1.0
    zm = 1.5865 - (1 - fl) * 0.03 + (h['mouth_z'] if h else 0)
    def mfun(Q):
        x, y, z = Q[:, 0], Q[:, 1], Q[:, 2]
        ph = np.degrees(np.arctan2(y, x - CH[0]))
        jaw_top = 1.606 + 0.012 * sstep(20, 75, np.abs(ph))       # upper edge on the cheeks
        m = sstep(jaw_top + .004, jaw_top - .008, z)                # below the cheek line
        m *= sstep(92, 80, np.abs(ph))                              # stop at the sideburns (ears)
        m *= sstep(1.528, 1.548, z)                                 # stops under the jaw (no beard 'teeth' on the neck)
        m *= np.where(x - CH[0] > -0.02, 1, sstep(-0.045, -0.02, x - CH[0]))
        m *= 1 - .65 * sstep(.03, .0, x - CH[0]) * sstep(1.56, 1.53, z)
        e = np.sqrt((y / open_w) ** 2 + ((z - zm + .0015) / .0115) ** 2)
        win = sstep(1.05, .85, e) * sstep(.035, .05, x - CH[0])
        win = np.maximum(win, sstep(open_w * 1.02, open_w * .85, np.abs(y)) * sstep(zm - .002, zm + .004, z) * sstep(.035, .05, x - CH[0]))
        return m * (1 - win) * full
    V0 = head_part.V
    m0 = mfun(V0)
    keep = [fc for fc in head_part.F if any(m0[i] > .5 for i in fc)]
    used = sorted({i for fc in keep for i in fc}); remap = {o: n for n, o in enumerate(used)}
    Vb = V0[used].copy(); mb = m0[used]
    # outline: slide the outside vertices along the head surface onto the m = 0.5 line (smooth edge, no stair steps)
    out = mb < .5
    if out.any():
        Q = Vb[out]
        for _ in range(6):
            mq = mfun(Q); g = np.zeros_like(Q); e_ = 1e-3
            for k in range(3):
                dq = np.zeros(3); dq[k] = e_
                g[:, k] = (mfun(Q + dq) - mfun(Q - dq)) / (2 * e_)
            n2 = np.maximum((g * g).sum(1), 1e-6)
            step = ((.5 - mq) / n2)[:, None] * g
            step = np.clip(step, -.006, .006)
            Q = S.project(f_head, Q + step, 3, 0)
        Vb[out] = Q
    mb = mfun(Vb)
    G = nrm(S.grad(f_head, Vb))
    th = thick * sstep(.45, .85, mb) ** .8
    noise = 1 + .25 * np.sin(Vb[:, 1] * 260) * np.sin(Vb[:, 2] * 230)
    Vn = Vb + G * (th * noise + .0008)[:, None]
    V = V0
    UV = [[(V[i][1] * 3 + .5, V[i][2] * 4) for i in fc] for fc in keep]
    p = Part(name, Vn, [tuple(remap[i] for i in fc) for fc in keep], UV, mat, tag='hair', **kw)
    parts = [p]
    if moustache:
        n = 11; ys = np.linspace(-open_w * 1.08, open_w * 1.08, n); t = ys / (open_w * 1.08)
        zz = zm + .0095 - .0095 * np.abs(t) ** 2.2            # arcs over the upper lip, drops into the beard at the corners
        O = np.stack([np.full(n, CH[0] + .01), ys, zz], 1); D = np.tile([1., 0, 0], (n, 1))
        tt = S.ray_hit(f_head, O, D, .15, 80)
        P = O + D * tt[:, None]
        G = nrm(S.grad(f_head, P)); P = P + G * .0022
        T = nrm(np.gradient(P, axis=0)); T = nrm(T - (T * G).sum(1, keepdims=True) * G); B = np.cross(T, G)
        secs = []
        for ti in t:
            hw = .0075 * (1 - .3 * abs(ti) ** 2); th_ = .0048 * (1 - .35 * abs(ti) ** 2)
            r = ring(8, th_, hw, 2.2); r[:, 0] += th_ * .45
            secs.append(r)
        mo = loft('moustache', P, A(secs), frames=(T, G, B), mat=mat, cap0='fan', cap1='fan', tag='hair')
        mo.uv = [[(.3 + .4 * (q[1] / (2 * open_w) + .5), .2 + (q[2] - zm) * 20) for q in mo.V[list(fc)]] for fc in mo.F]
        from head import fix_orientation
        fix_orientation(mo, P.mean(0) - G.mean(0) * .01)
        parts.append(mo)
    return parts


def curl_blob(name, c, r, seed, mat='hair', rows=5, cols=7, squash=(1, 1, 1), up=(0, 0, 1)):
    rng_ = np.random.default_rng(seed)
    p = uvsphere(name, (0, 0, 0), 1.0, rows, cols, mat, axis=up, tag='hair')
    V = p.V
    ph = np.arctan2(V[:, 1], V[:, 0]); zz = V[:, 2]
    k = rng_.uniform(0, 2 * np.pi)
    bump = 1 + .12 * np.sin(3 * ph + k + zz * 3) + .06 * np.sin(5 * zz + k)
    p.V = c + V * bump[:, None] * r * A(squash)
    p.uv = [[(.3 + .2 * math.atan2(V[i][1], V[i][0]) / np.pi, .3 + .3 * V[i][2]) for i in fc] for fc in p.F]
    return p
