"""Clothed-body generator: jacket torso, sleeves, trousers, shoes, hands (all projected tubes / lofts)."""
import numpy as np, math
from ckit import *

SK = {n: (A(h), A(t)) for n, p, h, t in C.SKELETON}

BODY = dict(fem=0.0, chest_w=1.0, chest_d=1.0, belly=0.0, hip_w=1.0, shoulder_w=1.0, hem=0.90, arm_r=1.0,
            leg_r=1.0, bust=0.0, neck_open=.068, hem_flare=1.0, cuff_z=None, trouser_hem=.075, shoe_len=1.0,
            shoe_style='leather')


def neckline(x):
    """Height of the jacket's closed top (lower at the front)."""
    return 1.466 - .12 * np.clip(x, -.08, .08)


def torso_sdf_fn(b):
    fem, cw, cd = b['fem'], b['chest_w'], b['chest_d']
    sw = b['shoulder_w']
    def f(P):
        d = S.ellipsoid(P, (0.0, 0, 1.30), (0.112 * cd, 0.168 * cw * (1 - .06 * fem), 0.165))
        # review #3: narrower shoulder (the torso forms the shoulder line, the sleeve no longer does)
        shw = 0.145 * sw - (0.015 + 0.010 * fem)
        d = S.smin(d, S.capsule(P, (-0.02, -shw, 1.405), (-0.02, shw, 1.405), 0.058), 0.05)
        d = S.smin(d, S.ellipsoid(P, (0.004 + .01 * b['belly'], 0, 1.11), (0.108 + .035 * b['belly'], 0.152 * (1 - .07 * fem) + .02 * b['belly'], 0.16)), 0.06)
        hw = b['hip_w'] * (1 + .07 * fem)
        d = S.smin(d, S.ellipsoid(P, (-0.006, 0, 0.95), (0.118 * (1 + .03 * fem), 0.178 * hw, 0.14)), 0.06)
        if b['bust'] > 0:
            for s in (1, -1):
                d = S.smin(d, S.ellipsoid(P, (0.072, s * 0.056, 1.275), A((0.048, 0.058, 0.052)) * (.8 + .2 * b['bust'])), 0.035)
        # neck stub, cut flat at the neckline (review #8: the top is closed, the neck pierces it -> no hole to see into)
        d = S.smin(d, S.roundcone(P, (-0.012, 0, 1.40), (-0.010, 0, 1.50), b['neck_open'] + .008, b['neck_open']), 0.03)
        d = S.smax(d, P[:, 2] - neckline(P[:, 0]), .006)
        # long jackets / coats / smocks: elliptic skirt from the hips down past the hem (covers the thighs)
        if b['hem'] < .9:
            z = P[:, 2]; fl = 1 + .10 * b['hem_flare'] * sstep(.95, b['hem'], z)
            a_, b_ = .122 * fl * (1 + .03 * fem), .182 * b['hip_w'] * fl * (1 + .06 * fem)
            ell = (np.sqrt(((P[:, 0] + .006) / a_) ** 2 + (P[:, 1] / b_) ** 2) - 1) * min(.122, .182)
            band_ = np.maximum(ell, np.maximum(z - .98, b['hem'] - .03 - z))
            d = S.smin(d, band_, .04)
        # flare the hem a little
        d = d - 0.006 * b['hem_flare'] * sstep(1.0, b['hem'] - .02, P[:, 2])
        return d
    return f


def tube_project(name, axis, cols, f, n0=(1, 0, 0), cap0_deg=0, cap1_deg=0, cap_rows=5, tmax=.35, mat='skin',
                 extra_dirs=None, f_fallback=None, **kw):
    """Rings of rays from a medial polyline (M,3) onto SDF f. cap*_deg > 0 adds rows that tilt the rays towards
    the axis direction at that end (rounded end, left open at the last tilt)."""
    P = A(axis); T, N, B = rmf(P, n0)
    ang = np.linspace(0, 2 * np.pi, cols, endpoint=False)
    O = []; D = []; rowsP = []
    def add_row(o, t, n, b, beta):
        for a in ang:
            d = math.cos(beta) * (math.cos(a) * n + math.sin(a) * b) + math.sin(beta) * t
            O.append(o); D.append(d)
    if cap0_deg:
        for beta in np.linspace(cap0_deg, 0, cap_rows, endpoint=False):
            add_row(P[0], -T[0], N[0], B[0], math.radians(beta))
    fan0 = cap0_deg >= 80
    for i in range(len(P)):
        add_row(P[i], T[i], N[i], B[i], 0)
    if cap1_deg:
        for beta in np.linspace(0, cap1_deg, cap_rows + 1)[1:]:
            add_row(P[-1], T[-1], N[-1], B[-1], math.radians(beta))
    O = A(O); D = nrm(D)
    t = S.ray_hit(f, O, D, tmax, steps=90)
    if f_fallback is not None:
        # rays that leave the blend region without an exit (they run into the torso) use the plain sleeve surface
        bad = f(O + D * t[:, None]) < -1e-3
        bad |= np.abs(f(O + D * t[:, None])) > 2e-3
        if bad.any():
            t2 = S.ray_hit(f_fallback, O[bad], D[bad], .2, steps=90); t[bad] = t2
    V = O + D * t[:, None]
    rows = len(V) // cols
    # Fix 2 (root cause of the inside-out coats / hair / sleeves / trousers in Unreal): ring k runs from N towards
    # B (right-handed rmf frame, B = T x N) and rows run along +T, so the unflipped quad (c, c+1, row+1) has the
    # normal cross(B, T) = +N = outward. This used flip=True (and the end fan matched it), which wound every
    # projected tube - torso/coat/smock, sleeves, pelvis, trouser legs and the long-hair mass - inward.
    Fc = grid_faces(rows, cols, closed_u=True, flip=False)
    if fan0:
        tc = S.ray_hit(f, P[0][None], -T[0][None], tmax, steps=90)[0]
        V = np.vstack([V, P[0] - T[0] * tc]); ci = len(V) - 1
        for c in range(cols): Fc.append((ci, (c + 1) % cols, c))
    p = Part(name, V, Fc, None, mat, **kw)
    p.rows, p.cols = rows, cols
    p.oriented = True
    return p


def smooth_path(pts, n):
    """Catmull-Rom resample of a polyline to n points."""
    P = A(pts)
    seg = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]
    s = np.linspace(0, seg[-1], n); out = []
    for x in s:
        i = min(np.searchsorted(seg, x, 'right') - 1, len(P) - 2)
        t = (x - seg[i]) / max(seg[i + 1] - seg[i], 1e-9)
        p0 = P[max(i - 1, 0)]; p1 = P[i]; p2 = P[i + 1]; p3 = P[min(i + 2, len(P) - 1)]
        t2, t3 = t * t, t * t * t
        out.append(.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
    return A(out)


def jacket_torso(b, cols=36):
    f = torso_sdf_fn(b)
    zs = np.r_[np.linspace(b['hem'], 1.0, max(3, int((1.0 - b['hem']) / .03) + 1))[:-1], np.linspace(1.0, 1.36, 9)]
    axis = np.stack([np.full(len(zs), -0.006), np.zeros(len(zs)), zs], 1)
    p = tube_project('torso', axis, cols, f, n0=(1, 0, 0), cap1_deg=86, cap_rows=9, mat='jacket', tag='cloth')
    # review #13: modelled seam grooves (side seams, shoulder seams) so the jacket form reads
    V = p.V; G = nrm(S.grad(f, V))
    ang = np.degrees(np.arctan2(V[:, 1], V[:, 0] + .006))
    side = np.exp(-((np.abs(ang) - 95) / 5.0) ** 2) * sstep(1.40, 1.33, V[:, 2])
    shoulder = np.exp(-((V[:, 0] + .012) / .009) ** 2) * sstep(1.38, 1.42, V[:, 2]) * sstep(.075, .1, np.abs(V[:, 1]))
    p.V = V - G * (.0025 * np.maximum(side, shoulder))[:, None]
    return p, f


def arm_axis(side, n=16, start=-.03):
    s = 1 if side == 'l' else -1
    sh = SK[f'upperarm_{side}'][0]; el = SK[f'lowerarm_{side}'][0]; wr = SK[f'hand_{side}'][0]
    top = sh + nrm(sh - el) * 0.0 + A((0, -s * 0.0, 0))
    pts = smooth_path([sh, (sh + el) / 2, el, (el + wr) / 2, wr - nrm(wr - el) * .015], n)
    return pts


def sleeve_sdf_fn(b, side, f_torso=None):
    """Review #3: tapered sleeve (100% deltoid, 85% above the elbow, 92% forearm bulge, 75% wrist), cap clamped
    under the torso's shoulder line, smooth-unioned into the torso (k = 3.5 cm) so the shoulder reads as one form."""
    s = 1 if side == 'l' else -1
    sh = SK[f'upperarm_{side}'][0]; el = SK[f'lowerarm_{side}'][0]; wr = SK[f'hand_{side}'][0]
    r0 = 0.056 * b['arm_r']
    dl = sh + (el - sh) * .22; fa = el + (wr - el) * .3; we = wr - nrm(wr - el) * .01
    def fs(P):
        d = S.roundcone(P, sh, dl, r0 * .97, r0)
        d = S.smin(d, S.roundcone(P, dl, el, r0, r0 * .85), .03)
        d = S.smin(d, S.roundcone(P, el, fa, r0 * .85, r0 * .92), .03)
        d = S.smin(d, S.roundcone(P, fa, we, r0 * .92, r0 * .75), .03)
        # clamp the cap: nothing above the shoulder line (z ~ 1.44 at |y| = .18, sloping down outwards)
        zl = 1.44 + .30 * (.18 - np.abs(P[:, 1]))
        return S.smax(d, P[:, 2] - zl, .02)
    if f_torso is None: return fs
    def f(P):
        return S.smin(fs(P), f_torso(P) + .003, .035)
    f.plain = fs
    return f


def sleeve(b, side, cols=14, f_torso=None):
    s = 1 if side == 'l' else -1
    f = sleeve_sdf_fn(b, side, f_torso)
    ax = arm_axis(side, 15)
    p = tube_project(f'sleeve_{side}', ax, cols, f, n0=(1, 0, 0), cap0_deg=82, cap_rows=5, mat='jacket', tag='cloth',
                     tmax=.12, f_fallback=getattr(f, 'plain', None))
    return p, f


# ---------------------------------------------------------------- trousers
def trouser_sdf_fns(b):
    fem = b['fem']; lr = b['leg_r']
    def pel(P):
        hw = b['hip_w'] * (1 + .07 * fem)
        d = S.ellipsoid(P, (-0.008, 0, 0.965), (0.100 * (1 + .04 * fem), 0.150 * hw, 0.135))
        d = S.smin(d, S.ellipsoid(P, (-0.006, 0, 1.06), (0.096 + .03 * b['belly'], 0.138 + .02 * b['belly'], 0.1)), .04)
        d = S.smin(d, S.ellipsoid(P, (-0.035, 0, 0.93), (0.07, 0.13 * hw, 0.08)), 0.04)
        # stay well inside the jacket above its hem
        return d + 0.016 * sstep(b['hem'] - .03, b['hem'] + .03, P[:, 2])
    def leg(side):
        s = 1 if side == 'l' else -1
        hip = A((0, s * 0.095, 0.95)); kn = SK[f'calf_{side}'][0]; an = SK[f'foot_{side}'][0]
        def f(P):
            d = S.roundcone(P, hip, kn, 0.094 * lr * (1 + .05 * fem), 0.062 * lr)
            d = S.smin(d, S.roundcone(P, kn, an + A((0, 0, -0.02)), 0.062 * lr, 0.057 * lr), 0.03)
            return d + 0.02 * sstep(b['hem'] - .03, b['hem'] + .04, P[:, 2])
        return f
    return pel, leg('l'), leg('r')


def trousers(b, cols_p=24, cols_l=16):
    pel, fl, fr = trouser_sdf_fns(b)
    zs = np.linspace(1.08, 0.90, 6)
    axis = np.stack([np.full(len(zs), -0.008), np.zeros(len(zs)), zs], 1)
    pp = tube_project('pelvis', axis, cols_p, pel, n0=(1, 0, 0), cap1_deg=80, cap_rows=4, mat='trousers', tag='cloth')
    # close the crotch with a fan to the end point
    legs = []
    for side, f in (('l', fl), ('r', fr)):
        s = 1 if side == 'l' else -1
        kn = SK[f'calf_{side}'][0]; an = SK[f'foot_{side}'][0]
        hip = A((0, s * 0.095, 0.99))
        ax = smooth_path([hip, (hip + kn) / 2, kn, (kn + an) / 2, A((an[0], an[1], b['trouser_hem']))], 16)
        lp = tube_project(f'leg_{side}', ax, cols_l, f, n0=(1, 0, 0), mat='trousers', tag='cloth')
        legs.append(lp)
    return pp, legs, (pel, fl, fr)


# ---------------------------------------------------------------- shoes
def shoe(b, side, mat_upper='char_atlas', sw_upper='shoe_brown', sw_sole='sole_tan'):
    s = 1 if side == 'l' else -1
    L = b['shoe_len']; y0 = s * 0.10
    sporty = b['shoe_style'] == 'sneaker'
    xs = np.linspace(-0.075, 0.205 * L, 12)
    K = 14
    secs = []; path = []
    for x in xs:
        t = (x - xs[0]) / (xs[-1] - xs[0])
        w = 0.036 + 0.012 * math.sin(math.pi * np.clip(t * 1.25, 0, 1)) - 0.004 * sstep(.75, 1, t)  # half width
        top = 0.105 * (1 - sstep(.18, .62, t)) + (0.052 + .006 * sporty) * sstep(.18, .62, t) - 0.012 * sstep(.82, 1, t)
        if t < .1: top = 0.098 + .004 * (t / .1)
        h = top / 2
        path.append((x, y0 + s * 0.004 * t, h))
        # D-shape: flat bottom, rounded top
        pts = []
        for k in range(K):
            a = 2 * np.pi * k / K
            c_, s_ = math.cos(a), math.sin(a)
            zz = h * np.sign(s_) * abs(s_) ** (0.55 if s_ < 0 else 0.9)
            yy = w * np.sign(c_) * abs(c_) ** (0.6 if s_ < 0 else 0.8)
            pts.append((zz, yy))
        secs.append(pts)
    path = A(path)
    T = np.tile([1., 0, 0], (len(path), 1)); N = np.tile([0, 0, 1.], (len(path), 1)); B = np.cross(T, N)
    p = loft(f'shoe_{side}', path, A(secs), frames=(T, N, B), cap0='fan', cap1='fan', mat='char_atlas', tag='cloth')
    # round the toe / heel caps: pull cap centres
    p.V[-2] = path[0] + A((-0.012, 0, -0.01)); p.V[-1] = path[-1] + A((0.012, 0, -0.012))
    p.V[:, 2] = np.maximum(p.V[:, 2], 0.0)
    # material: sole for lower ring verts
    sole = (p.V[:, 2] < 0.022)
    mats = []; uvs = []
    for fc, uv in zip(p.F, p.uv):
        is_sole = all(sole[i] for i in fc)
        mats.append('sole' if is_sole else 'upper')
    # welt: push sole verts outwards a little
    ctr = np.stack([p.V[:, 0], np.full(len(p.V), y0), p.V[:, 2]], 1)
    out = p.V - ctr; out[:, 0] *= .3; out[:, 2] = 0
    p.V[sole] += nrm(out[sole]) * 0.003
    up = Part('u', p.V, [f for f, m in zip(p.F, mats) if m == 'upper'], [u for u, m in zip(p.uv, mats) if m == 'upper'])
    so = Part('s', p.V, [f for f, m in zip(p.F, mats) if m == 'sole'], [u for u, m in zip(p.uv, mats) if m == 'sole'])
    up.set_uv_swatch(sw_upper); so.set_uv_swatch(sw_sole)
    q = Part(f'shoe_{side}', p.V, up.F + so.F, up.uv + so.uv, ['char_atlas'] * (len(up.F) + len(so.F)), tag='cloth')
    if mat_upper != 'char_atlas':
        q.mat = [mat_upper] * len(up.F) + ['char_atlas'] * len(so.F)
        box_uv_world(Part('x', p.V, up.F))
        q.uv = box_uv_world(Part('x', p.V, up.F)).uv + so.uv
    if s < 0: q.flip()
    fix_orientation_c(q, path.mean(0))
    return q


def fix_orientation_c(p, inside):
    if orient_known(p): return p          # Fix 2
    s = 0
    for fc in p.F:
        pts = p.V[list(fc)]; n = np.cross(pts[1] - pts[0], pts[2] - pts[0])
        s += np.dot(n, pts.mean(0) - inside)
    if s < 0: p.flip()
    return p


# ---------------------------------------------------------------- hands
GROOVES = (-.5, 0, .5)


def hand_ring(tw, tp, groove=0.0):
    """Explicit ring (K=26) in (palm-normal, width) coords with columns at the finger grooves."""
    top = [-.86, -.68, -.5, -.32, -.16, 0, .16, .32, .5, .68, .86]
    pts = []
    # back of hand (p = -tp), width from -tw..tw
    for w in top:
        dep = groove * sum(math.exp(-((w - g) / .07) ** 2) for g in GROOVES)
        pts.append((-tp * (1 - .35 * w * w * w * w) + dep, w * tw))
    for a in (60, 120):  # +w side
        r = math.radians(a); pts.append((-tp * math.cos(r) * .9, tw * (.93 + .07 * math.sin(r))))
    for w in top[::-1]:
        dep = groove * .7 * sum(math.exp(-((w - g) / .07) ** 2) for g in GROOVES)
        pts.append((tp * (1 - .3 * w * w * w * w) - dep, w * tw))
    for a in (60, 120):
        r = math.radians(a); pts.append((tp * math.cos(r) * .9, -tw * (.93 + .07 * math.sin(r))))
    return A(pts)


def hand(side, grip=False, size=1.0, handle=None):
    """Mitten + thumb. Returns parts (mitten, thumb). grip: fingers wrap the handle (bag hand)."""
    s = 1 if side == 'l' else -1
    W, tail = SK[f'hand_{side}']; Dax = nrm(tail - W)
    Wd = nrm(A((1, 0, 0)) - Dax * Dax[0])               # thumb side = forward
    Pn = nrm(np.cross(Dax, Wd)) * (1 if s > 0 else -1)
    if Pn[1] * s > 0: Pn = -Pn                           # palm faces the body
    sz = size
    # centreline in (a = along, p = palm-normal) coords
    pts = [(-0.035, 0.0), (-0.012, 0.0), (0.0, 0.0), (0.03, .001), (0.06, .002), (0.083, .002)]
    th = 0.0; a, pp = pts[-1]
    if grip:
        curl = np.radians(np.r_[np.linspace(12, 70, 3), np.linspace(105, 205, 4)]); ds = .0145
    else:
        curl = np.radians(np.linspace(8, 48, 6)); ds = .0135
    for c in curl:
        a += math.cos(c) * ds * sz; pp += math.sin(c) * ds * sz; pts.append((a, pp))
    pts = A(pts) * A((sz, 1))
    path = W + pts[:, 0:1] * Dax + pts[:, 1:2] * Pn
    nfing = len(curl)
    # sections
    prof = [(.022, .026, 0), (.019, .027, 0), (.0165, .028, 0), (.0155, .036, 0), (.0145, .040, 0), (.0125, .0405, 0)]
    for i in range(nfing):
        t = (i + 1) / nfing
        prof.append((.0115 - .003 * t, .0400 - .0055 * t * t, .0022 * sstep(0, .35, t)))
    secs = A([hand_ring(tw * sz, tp * sz, g) for tp, tw, g in prof])
    # frames: N = -palm normal side is (p = -tp) -> use Pn as N, Wd as B (orthogonalised along path)
    T = np.gradient(path, axis=0); T = nrm(T)
    Bv = nrm(np.tile(Wd, (len(path), 1)) - (T @ Wd)[:, None] * T)
    Nv = np.cross(Bv, T)
    if np.dot(Nv[0], Pn) < 0: Nv = -Nv
    tip = path[-1] + T[-1] * 0.008 * sz
    m = loft(f'hand_{side}', path, secs, frames=(T, Nv, Bv), cap1=tip, mat='skin', tag='skin')
    fix_orientation_c(m, path.mean(0))
    # thumb
    tb = W + Dax * 0.026 * sz + Wd * 0.025 * sz + Pn * 0.007 * sz
    if grip:
        d1 = nrm(Dax * .65 + Wd * .25 + Pn * .7); d2 = nrm(Dax * .55 - Wd * .5 + Pn * .45)
    else:
        d1 = nrm(Dax * .85 + Wd * .3 + Pn * .42); d2 = nrm(Dax * .9 + Wd * .02 + Pn * .42)
    tp_ = [tb - d1 * .014, tb, tb + d1 * .025 * sz, tb + d1 * .025 * sz + d2 * .019 * sz, tb + d1 * .025 * sz + d2 * .031 * sz]
    tpath = smooth_path(tp_, 8)
    rr = [.0165, .016, .0142, .0122, .0108, .0098, .0090, .0076]
    tsec = A([ring(10, r * sz * .92, r * sz * 1.08, 2.2) for r in rr])
    th_ = loft(f'thumb_{side}', tpath, tsec, n0=Pn, cap1=tpath[-1] + nrm(tpath[-1] - tpath[-2]) * .006 * sz,
               mat='skin', tag='skin')
    fix_orientation_c(th_, tpath.mean(0))
    for q in (m, th_):
        q.uv = [[(.02 + (math.atan2(v[1] - W[1], v[0] - W[0]) / (2 * np.pi) + .5) * .3, .02 + (v[2] - .8) * .8)
                 for v in q.V[list(fc)]] for fc in q.F]
    return [m, th_]


def rag(side='l', mat='fabric_cotton__F2E6CF', size=.94):
    """Review #15 (character side): a folded cleaning cloth held in the hand, 100% hand_<side>.
    Lies on the palm, under the curled fingers (so they grip it) and hangs ~6 cm past the finger tips.
    ~9 cm wide folded (an 18x15 cm cloth folded in half), 9 mm thick."""
    s = 1 if side == 'l' else -1
    W, tail = SK[f'hand_{side}']; Dax = nrm(tail - W)
    Wd = nrm(A((1, 0, 0)) - Dax * Dax[0])
    Pn = nrm(np.cross(Dax, Wd)) * (1 if s > 0 else -1)
    if Pn[1] * s > 0: Pn = -Pn
    # (along, palm-normal) centreline: on the palm, under the finger curl, then hanging on past the tips
    cl = A([(.030, .0205), (.060, .0215), (.090, .0245), (.115, .031), (.137, .040), (.158, .049), (.185, .057),
            (.212, .061), (.232, .062)]) * A((size, 1))
    path = W + cl[:, 0:1] * Dax + cl[:, 1:2] * Pn
    M = len(path); secs = []
    for i in range(M):
        t = i / (M - 1)
        hw = (.040 + .006 * t) * size; th = .0045 - .0007 * t
        sag = .004 + .006 * t                          # the edges fall back toward the palm side
        wav = .0025 * math.sin(7.0 * t + 1.0)           # a soft ripple so it is not a plank
        ring_ = []
        for w in np.linspace(-1, 1, 7):                 # back face (+p side)
            ring_.append((th - sag * w * w + wav * w, w * hw))
        for w in np.linspace(1, -1, 7):                 # front face
            ring_.append((-th - sag * w * w + wav * w, w * hw * .985))
        secs.append(ring_)
    T = nrm(np.gradient(path, axis=0))
    Bv = nrm(np.tile(Wd, (M, 1)) - (T @ Wd)[:, None] * T)
    Nv = np.cross(Bv, T)
    if np.dot(Nv[0], Pn) < 0: Nv = -Nv
    p = loft(f'rag_{side}', path, A(secs), frames=(T, Nv, Bv), cap0=path[0] - T[0] * .002,
             cap1=path[-1] + T[-1] * .002, mat=mat, tag='cloth')
    fix_orientation_c(p, path.mean(0))
    box_uv_world(p)
    p.bone = f'hand_{side}'; p.tag = 'rigid'
    return p
