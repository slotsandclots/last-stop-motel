"""Head generator: SDF face projected onto a structured capsule grid (+ separate eyes, lids, lashes, lips,
brows, ears). World coords, character faces +X, left = +Y."""
import numpy as np, math
from ckit import *

CH = A((-0.005, 0, 1.64))      # head centre (ray origin)
NECK_TOP = A((-0.02, 0, 1.53))
NECK_BOT = A((-0.03, 0, 1.385))

HEAD = dict(cw=1.04, jaw=1.0, chin=1.0, chin_w=1.0, cheek=1.0, nose_len=1.0, nose_w=1.0, nose_tip=1.0, bridge=1.0,
            nose_up=0.0, brow=1.0, lip_up=1.0, lip_lo=1.0, mouth_w=1.0, smile=1.0, eye_sp=.0335, eye_z=1.655,
            eye_r=.0152, iris='brown_warm', lid_top=19.5, lid_bot=-27.0, tilt=2.0, fem=0.0, age=0.0, neck_r=.052,
            brow_w=1.0, brow_arch=1.0, brow_z=0.0, face_len=0.96, ear_s=1.0,
            # review fix 1 (#5, #14): wider jaw angle, shorter rounder chin, per-person shape presets
            jaw_out=.010, chin_short=.008, chin_r=1.5, cheek_round=0.0, jowl=0.0, crease=0.0, brow_inner=.0025,
            mouth_z=0.0, lip_fwd=1.0)


def eye_center(h, s):
    return A((0.0655, s * h['eye_sp'], h['eye_z']))


def head_sdf_fn(h):
    cw, fem, jw = h['cw'], h['fem'], h['jaw']
    fl = h['face_len']
    def f(P):
        d = S.ellipsoid(P, (-0.016, 0, 1.668), (0.101, 0.0765 * cw, 0.094))
        d = S.smin(d, S.ellipsoid(P, (0.028, 0, 1.688), (0.062, 0.066 * cw, 0.058)), 0.02)
        br = h['brow'] * (1 - .45 * fem)
        for s in (1, -1):
            d = S.smin(d, S.capsule(P, (0.077, s * 0.014, 1.684 + h['brow_z']), (0.064, s * 0.052, 1.681 + h['brow_z']),
                                    0.006 + 0.006 * br), 0.014)
            d = S.smin(d, S.ellipsoid(P, (0.046, s * 0.047 * cw, 1.630), (0.028, 0.024, 0.02)), 0.02)
            ch = h['cheek']
            d = S.smin(d, S.ellipsoid(P, (0.05, s * 0.040, 1.607), A((0.028, 0.026, 0.026)) * ch), 0.02)
        zc = 1.64 - (1.64 - 1.592) * fl
        jo = h['jaw_out']
        d = S.smin(d, S.ellipsoid(P, (0.02, 0, zc), (0.06, (0.050 + .8 * jo) * jw, 0.05 * fl)), 0.03)
        zchin = 1.64 - (1.64 - 1.551) * fl + h['chin_short']
        cr = h['chin_r']
        for s in (1, -1):
            # jaw line: angle pushed out (jaw_out per side), chin end wider (rounder chin, no V)
            d = S.smin(d, S.roundcone(P, (-0.022, s * (0.051 * jw + jo), zc - 0.004),
                                      (0.054, s * 0.017 * h['chin_w'] * cr, zchin + .004),
                                      0.015 - 0.002 * fem, 0.014), 0.026)
        d = S.smin(d, S.ellipsoid(P, (0.066 + 0.006 * (h['chin'] - 1), 0, zchin),
                                  (0.022, 0.023 * h['chin_w'] * cr, 0.021 * (1 - .1 * fem))), 0.022)
        if h['cheek_round'] > 0:      # full, round lower cheeks (June)
            for s in (1, -1):
                d = S.smin(d, S.ellipsoid(P, (0.044, s * 0.041, 1.614), A((0.025, 0.024, 0.021)) * (1 + .12 * h['cheek_round'])), 0.022)
        if h['jowl'] > 0:             # softer, slightly heavier lower face (Dot)
            for s in (1, -1):
                d = S.smin(d, S.ellipsoid(P, (0.022, s * 0.050 * jw, zchin + .012), A((0.022, 0.018, 0.016)) * (1 + .15 * h['jowl'])), 0.025)
        d = S.smin(d, S.ellipsoid(P, (0.058, 0, 1.592 + h['mouth_z']), (0.034, 0.034 * h['mouth_w'], 0.034)), 0.016)
        # eye sockets
        for s in (1, -1):
            e = eye_center(h, s)
            d = S.smax(d, -S.ellipsoid(P, e + A((0.012, 0, 0.004)), (0.0085, 0.0165, 0.011)), 0.008)
            R = h['eye_r']; Fe, Le, Ze = eye_frame(h, s)
            d = S.smin(d, S.sphere(P, e, R + 0.0030), 0.006)
            ac = e + Fe * R * 0.97 + Le * R * math.sin(math.radians(3)) - Ze * R * math.sin(math.radians(4))
            rot = np.stack([Fe, Le, Ze])
            d = S.smax(d, -S.ellipsoid(P, ac, (0.0062, R * math.sin(math.radians(46)), R * math.sin(math.radians(27))), rot), 0.0008)
        # nose
        nl, nw = h['nose_len'], h['nose_w']
        top = A((0.078, 0, 1.664)); tip = A((0.0975 + 0.006 * (nl - 1), 0, 1.664 - 0.050 * nl + 0.004 * h['nose_up']))
        d = S.smin(d, S.roundcone(P, top, tip - A((0.004, 0, -0.003)), 0.0055 * h['bridge'], 0.0085 * nw), 0.012)
        d = S.smin(d, S.sphere(P, tip, 0.0098 * h['nose_tip']), 0.008)
        for s in (1, -1):
            d = S.smin(d, S.ellipsoid(P, tip + A((-0.012, s * 0.0125 * nw, -0.0065)), (0.008, 0.0068, 0.0066)), 0.006)
            d = S.smax(d, -S.ellipsoid(P, tip + A((-0.0075, s * 0.0068 * nw, -0.0115)), (0.0042, 0.0028, 0.0026)), 0.002)
        mwc = 0.0203 * h['mouth_w'] * 1.08; zm = 1.5865 - (1 - fl) * 0.03 + h['mouth_z'] + h['smile'] * 0.0017
        for s in (1, -1):
            d = S.smax(d, -S.sphere(P, (0.0615, s * mwc, zm), 0.0012), 0.0025)
        if h['crease'] > 0:           # soft nasolabial folds (Dot: a little older, smile lines)
            for s in (1, -1):
                a_ = tip + A((-0.016, s * 0.019 * nw, -0.008)); b_ = A((0.066, s * 0.027 * h['mouth_w'], 1.583 + h['mouth_z']))
                d = S.smax(d, -S.capsule(P, a_, b_, 0.0006 + .0003 * h['crease']), 0.0025)
        # neck (+ slight trapezius flare at the base)
        nr = h['neck_r']
        d = S.smin(d, S.roundcone(P, NECK_BOT, (-0.012, 0, 1.6), nr + 0.004, nr - 0.004), 0.035)
        return d
    return f


def head_mesh(h, cols=48):
    f = head_sdf_fn(h)
    # columns: denser at the front (phi = 0)
    s = np.linspace(-1, 1, cols, endpoint=False) + 1.0 / cols
    a = .42; phi = np.pi * s * (a + (1 - a) * s * s)
    # rows: polar angle from the crown, denser across the face
    th = [3.0]
    while th[-1] < 168:
        t = th[-1]; step = 10 if t < 35 else 3.7 if t < 128 else 7
        th.append(t + step)
    th = np.radians(np.array(th))
    O = []; D = []
    for t in th:
        w = sstep(np.radians(108), np.radians(168), t)
        o = CH + (NECK_TOP - CH) * w
        for p in phi:
            d = A((math.sin(t) * math.cos(p), math.sin(t) * math.sin(p), math.cos(t) * (1 - .8 * w)))
            O.append(o); D.append(d / np.linalg.norm(d))
    # neck rows (horizontal rays from the neck axis)
    for z in np.linspace(1.435, NECK_BOT[2] + 0.01, 3):
        tt = (z - NECK_TOP[2]) / (NECK_BOT[2] - NECK_TOP[2]); o = NECK_TOP + (NECK_BOT - NECK_TOP) * tt
        for p in phi:
            O.append(o); D.append(A((math.cos(p), math.sin(p), -0.05)))
    O = A(O); D = nrm(D)
    t = S.ray_hit(f, O, D, 0.2, steps=100, first=True)
    V = O + D * t[:, None]
    rows = len(V) // cols
    F = grid_faces(rows, cols, closed_u=True, flip=True)
    # crown cap: fan around centre vertex
    top = S.ray_hit(f, CH[None], A([[0, 0, 1.]]), 0.2)[0]
    V = np.vstack([V, CH + A((0, 0, top))]); ci = len(V) - 1
    # Fix 2: the crown fan must walk the first row's edges the other way round from the (flipped) grid:
    # (ci, c+1, c) was inside-out (96 winding flips per head; hidden under hair/hats, but wrong).
    for c in range(cols): F.append((ci, c, (c + 1) % cols))
    p = Part('head', V, F, None, 'skin', tag='skin')
    head_uv(p, h)
    return p, f


def head_uv(p, h):
    UV = []
    for fc in p.F:
        pts = p.V[list(fc)]; c = pts.mean(0)
        n = np.cross(pts[1] - pts[0], pts[2] - pts[0])
        if c[0] > 0.015 and abs(c[1]) < 0.075 and c[2] > 1.52 and n[0] > 0:
            UV.append([face_uv(q, h) for q in pts])
        else:
            uu = [(math.atan2(q[1], q[0] + 0.01) / (2 * np.pi) + .5) for q in pts]
            if max(uu) - min(uu) > .5: uu = [x + 1 if x < .5 else x for x in uu]
            UV.append([(x * .75 * .5, np.clip((q[2] - 1.36) / .42, 0, 1) * .24) for x, q in zip(uu, pts)])
    p.uv = UV


def face_uv(q, h):
    return (PAL.FACE_U0 + (q[1] / PAL.FACE_SPAN + .5) * (PAL.FACE_U1 - PAL.FACE_U0),
            PAL.FACE_V0 + ((q[2] - h['eye_z']) / PAL.FACE_SPAN + .5) * (PAL.FACE_V1 - PAL.FACE_V0))


def rect_uv(rect, a, b):
    """a, b in 0..1 -> inside rect (u0, v0, u1, v1)."""
    return (rect[0] + a * (rect[2] - rect[0]), rect[1] + b * (rect[3] - rect[1]))


# ---------------------------------------------------------------- eyes
def eye_frame(h, s):
    F = nrm((1, -s * 0.03, 0)); Z = A((0, 0, 1.)); L = nrm(np.cross(Z, F)) * s  # L points laterally
    return F, L, Z


def eyeball(h, s, rows=10, cols=14):
    c = eye_center(h, s); R = h['eye_r']; F, L, Z = eye_frame(h, s)
    p = uvsphere('eye', (0, 0, 0), 1.0, rows, cols, 'char_atlas', axis=(1, 0, 0), bone='head', tag='rigid')
    # local (x=F, y=+Y world, z=Z)
    Yw = L * s
    V = p.V
    p.F = [fc for fc in p.F if max(V[i][0] for i in fc) > -0.2]
    p.V = c + R * (V[:, 0:1] * F + V[:, 1:2] * Yw + V[:, 2:3] * Z)
    cu, cv = PAL.eye_cell_center(h['iris']); rad = (PAL.EYE_CELL / 2) / 1024 * 0.98
    UV = []
    for fc in p.F:
        uvs = []
        for i in fc:
            q = V[i]; th = math.degrees(math.acos(np.clip(q[0], -1, 1)))
            ang = math.atan2(q[2], q[1]); r = min(th / PAL.EYE_FRONT_DEG, 1.0) * rad
            uvs.append((cu + r * math.cos(ang), cv + r * math.sin(ang)))
        UV.append(uvs)
    p.uv = UV
    return p


def lid_curves(h, s):
    phm, phl = -40.0, 46.0          # medial / lateral corner azimuth
    thm, thl = -2.0, -2.0 + h['tilt'] * 2
    def base(ph): return thm + (thl - thm) * (ph - phm) / (phl - phm)
    def upper(ph):
        pk = -4.0; half = (pk - phm) if ph < pk else (phl - pk)
        b = np.clip(1 - ((ph - pk) / half) ** 2, 0, 1) ** .55
        return base(ph) + (h['lid_top'] - base(pk)) * b
    def lower(ph):
        pk = 6.0; half = (pk - phm) if ph < pk else (phl - pk)
        b = np.clip(1 - ((ph - pk) / half) ** 2, 0, 1) ** .7
        return base(ph) + (h['lid_bot'] - base(pk)) * b
    return phm, phl, upper, lower


def lids(h, s, f, ncol=15):
    c = eye_center(h, s); R = h['eye_r']; F, L, Z = eye_frame(h, s)
    phm, phl, upper, lower = lid_curves(h, s)
    phis = np.linspace(phm - 16, phl + 16, ncol)
    age = h['age']
    up_prof = [(0, .0004), (1.6, .0023), (4.5, .0036), (9, .0041 + .0004 * age), (13, .0036 + .0006 * age),
               (18, .0018), (26, .0006)]
    lo_prof = [(0, .0004), (-1.6, .0019), (-5, .0031), (-10, .0035 + .0004 * age), (-15, .0027), (-22, .0012),
               (-30, .0005)]
    parts = []
    def sph(ph, th, r):
        ph, th = math.radians(ph), math.radians(th)
        return c + r * (math.cos(th) * math.cos(ph) * F + math.cos(th) * math.sin(ph) * L + math.sin(th) * Z)
    for nm, curve, prof in (('lid_up', upper, up_prof), ('lid_lo', lower, lo_prof)):
        V = []
        for dth, dr in prof:
            for ph in phis:
                # beyond the corners the margin hugs the corner elevation and sinks further in
                V.append(sph(ph, curve(np.clip(ph, phm, phl)) + dth, R + dr))
        rows = len(prof)
        # Fix 2: columns run medially -> laterally (+L, which is mirrored with s), rows run away from the lid margin
        # (up for lid_up, down for lid_lo): the unflipped quad's normal is cross(L, Z) = +F (outward) for the
        # upper lid of the left eye. The old test (!=) was the exact inverse and turned all four lids inside out.
        Fc = grid_faces(rows, ncol, closed_u=False, flip=(nm == 'lid_up') == (s < 0))
        V = A(V)
        # rows beyond the lid roll must stay under the face surface (no floating lid shells)
        for r_ in range(5, rows):
            sl = slice(r_ * ncol, (r_ + 1) * ncol)
            Q = V[sl]; d = f(Q); target = -0.0006
            out = d > target
            if out.any():
                Q2 = S.project(f, Q[out], 4, target); Q[out] = Q2; V[sl] = Q
        p = Part(f'{nm}', V, Fc, None, 'skin', bone='head', tag='rigid')
        p.uv = [[face_uv(p.V[i], h) for i in fc] for fc in p.F]
        parts.append(p)
    # lashes: thin ribbon on the upper margin, longer laterally, flicking out and up
    V = []; Fc = []
    lphis = np.linspace(phm + 4, phl + 2, 10)
    for i, ph in enumerate(lphis):
        t = (ph - phm) / (phl - phm)
        ln = .0012 + .0030 * sstep(0, .8, t) * (1 - .45 * sstep(.85, 1, t))
        th = upper(ph)
        b0 = sph(ph, th + 1.2, R + .0021); b1 = sph(ph, th + 3.0, R + .0030)
        out = nrm(b0 - c)
        tip = b0 + out * ln + Z * ln * .55 + L * ln * .35 * t
        V += [b0, b1, tip + Z * .0004, tip]
    for i in range(len(lphis) - 1):
        a = i * 4; b = a + 4
        quads = [(a, b, b + 3, a + 3), (a + 1, a + 2, b + 2, b + 1), (a + 3, b + 3, b + 2, a + 2)]
        for q in quads: Fc.append(q if s > 0 else q[::-1])
    lash = Part('lash', V, Fc, None, 'hair__000000', bone='head', tag='rigid')
    lash.uv = [[(.5, .5)] * len(q) for q in Fc]
    parts.append(lash)
    return parts


# ---------------------------------------------------------------- mouth
def mouth_line(h, f, n=13):
    mw = 0.0203 * h['mouth_w']; zc = 1.5865 - (1 - h['face_len']) * 0.03 + h['mouth_z']
    ys = np.linspace(-mw, mw, n)
    # relaxed neutral: flat in the middle, corners lifted softly (no smirk curve)
    z = zc + h['smile'] * 0.0016 * np.abs(ys / mw) ** 2.5
    O = np.stack([np.zeros(n), ys, z], 1); D = np.tile([1., 0, 0], (n, 1))
    t = S.ray_hit(f, O, D, 0.15, 60)
    P = O + D * t[:, None]
    return P, ys / mw


def lips(h, f, K=10):
    P, tt = mouth_line(h, f)
    P = P.copy(); P[:, 0] -= 0.0030 * (1 - np.abs(tt) ** 2) + 0.001     # pillow centre slightly inside the muzzle
    parts = []
    for nm, sgn, full, th0 in (('lip_up', 1, h['lip_up'], .0036), ('lip_lo', -1, h['lip_lo'], .0046)):
        secs = []
        for y, t in zip(P[:, 1], tt):
            w = (1 - abs(t) ** 2.2) ** .6
            fw = th0 * full * w + .0006
            bow = 0
            if sgn > 0:
                bow = .0012 * math.exp(-((abs(y) - .0062) / .0045) ** 2) - .0006 * math.exp(-(y / .003) ** 2)
            fwd = ((.0031 + .0010 * (full - 1)) * w + .0005) * h['lip_fwd']
            ctr_up = sgn * (fw * .78) + bow * .5
            r = ring(K, fwd, fw + abs(bow) * .5, 2.2, off=(0, 0))
            # section coords: (forward, up)
            r[:, 1] += ctr_up
            r[:, 0] += .0006
            secs.append(r)
        secs = A(secs)
        V = []; M = len(P)
        for i in range(M):
            for k in range(K):
                fwd, up = secs[i, k]
                V.append(P[i] + A((fwd, 0, up)))
        Fc = grid_faces(M, K, closed_u=True, flip=False)
        p = Part(nm, V, Fc, None, 'skin', bone='head', tag='rigid')
        p.uv = [[rect_uv(PAL.LIP_RECT, (i // K) / (M - 1), (i % K) / K) for i in fc] for fc in Fc]
        parts.append(p)
    # dark mouth slit behind the lips (reads as the closed mouth line)
    sl = []; M = len(P)
    for i in range(M):
        for dz in (.0009, -.0009):
            sl.append(P[i] + A((-.002, 0, dz)))
    Fs = [(2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1) for i in range(M - 1)]
    slit = Part('mouth', sl, Fs, None, 'skin', bone='head', tag='rigid')
    slit.uv = [[rect_uv(PAL.DARK_RECT, .5, .5)] * 4 for _ in Fs]
    parts.append(slit)
    # check faces orientation quickly by normals pointing away from mouth centre
    for p in parts[:2]:
        fix_orientation(p, P.mean(0) - A((.01, 0, 0)))
    return parts


def fix_orientation(p, inside):
    """flip faces whose normal points towards 'inside' on average (Fix 2: exact for closed / generator-wound parts)"""
    if orient_known(p): return p
    s = 0
    for fc in p.F[:: max(1, len(p.F) // 40)]:
        pts = p.V[list(fc)]; n = np.cross(pts[1] - pts[0], pts[2] - pts[0])
        s += np.dot(n, pts.mean(0) - inside)
    if s < 0: p.flip()
    return p


# ---------------------------------------------------------------- brows
def brows(h, f, s, hair_mat):
    n = 9; t = np.linspace(0, 1, n)
    y0, y1 = .0115, .0545
    ys = y0 + (y1 - y0) * t
    arch = h['brow_arch']
    z = h['eye_z'] + .0195 + h['brow_z'] + .0085 * arch * np.sin(np.pi * np.clip(t * 1.25, 0, 1) * .5) ** 1.5 \
        - .0035 * sstep(.75, 1, t) + h['brow_inner'] * (1 - t) ** 2
    O = np.tile(CH, (n, 1)); D = nrm(np.stack([np.full(n, .09), s * ys, z - CH[2]], 1) - 0 * CH)
    D = nrm(np.stack([0.09 + 0 * ys, s * ys, z], 1) - CH)
    tt = S.ray_hit(f, O, D, .2, 80)
    P = O + D * tt[:, None]
    G = nrm(S.grad(f, P))
    P = P + G * .0012
    T = np.gradient(P, axis=0); T = nrm(T - (T * G).sum(1, keepdims=True) * G)
    B = np.cross(T, G)
    secs = []
    for ti in t:
        hw = (.0042 - .0024 * ti ** 1.3) * h['brow_w']; th = .0014 + .0008 * (1 - ti)
        r = ring(6, th, hw, 2.4); r[:, 0] += th * .6
        secs.append(r)
    p = loft('brow', P, A(secs), frames=(T, G, B), mat=hair_mat, cap0='fan', cap1='fan', bone='head', tag='rigid')
    # Fix 2: the loft is wound outward by construction (right-handed frame); the old 'if s < 0: p.flip()' here
    # turned the right brow inside out (nothing is mirrored)
    fix_orientation(p, P.mean(0) - G.mean(0) * .01)
    return p


# ---------------------------------------------------------------- ears
def ear(h, s, f_head):
    es = h['ear_s']
    c = A((-0.012, s * 0.0745 * h['cw'], 1.626))
    def f(Pl):
        # ear-local: x fwd, y out, z up
        d = S.ellipsoid(Pl, (0, 0, 0), A((.0165, .0055, .029)) * es)
        d = S.smin(d, S.ellipsoid(Pl, (-.002, .002, .008), A((.017, .006, .02)) * es), .006)
        d = S.smax(d, -S.ellipsoid(Pl, (.003, .0075, -.002), A((.008, .004, .011)) * es), .003)
        d = S.smax(d, -S.ellipsoid(Pl, (-.002, .0072, .012), A((.010, .0035, .008)) * es), .002)
        return d
    p = uvsphere('ear', (0, 0, 0), 1.0, 9, 12, 'skin', axis=(0, 1, 0), bone='head', tag='rigid')
    Dl = nrm(p.V); O = np.zeros_like(Dl)
    t = S.ray_hit(f, O, Dl, .05, 60)
    Vl = Dl * t[:, None]
    # rotate: ears flare out (back edge away from head) and lean back
    M = S.rot_z(-18) @ S.rot_y(-12)
    Vl = Vl @ A(M)
    Vl[:, 1] *= s
    p.V = c + Vl
    if s < 0: p.flip()
    p.uv = [[((math.atan2(q[1], q[0]) / (2 * np.pi) + .5) * .3, .05 + (q[2] - 1.58) * .5) for q in p.V[list(fc)]]
            for fc in p.F]
    return p


def build_head(h, hair_mat):
    parts = []
    hp, f = head_mesh(h)
    parts.append(hp)
    for s in (1, -1):
        parts.append(eyeball(h, s))
        for q in lids(h, s, f):
            if q.name == 'lash': q.mat = hair_mat
            parts.append(q)
        parts.append(brows(h, f, s, hair_mat))
        parts.append(ear(h, s, f))
    parts += lips(h, f)
    return parts, f
