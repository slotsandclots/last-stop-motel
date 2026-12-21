"""Hair styles / headwear per character. Each returns a list of Parts."""
import numpy as np, math
from ckit import *
from head import CH
from hair import *
from clothes import closed_frames, ring_loft


def _union(*fs):
    def f(P):
        d = fs[0](P)
        for g in fs[1:]: d = np.minimum(d, g(P))
        return d
    return f


def seed_on(f_cap, phi_deg, e_deg):
    d = sph_dir(math.radians(phi_deg), math.radians(e_deg))
    t = S.ray_hit(f_cap, CH[None], d[None], .25, 90)[0]
    return CH + d * t


def tangent_dir(p, f, want):
    g = nrm(S.grad(f, A(p)[None])[0]); w = A(want)
    return nrm(w - g * np.dot(w, g))


def long_hair(f_head, f_body, seed=1, part=22, length=.36, volume=1.0, wave=.22, n_side=7, n_back=9, n_front=2,
              width=.046, thick=.011, rows=10, line=None, straight=False, K=5, back_len=None, n_left=None):
    rng_ = np.random.default_rng(seed)
    cp = cap('hair_cap', f_head, line=line or DEFAULT_LINE, thick=((0, .010 * volume), (90, .013 * volume), (180, .014 * volume)),
             top_extra=.007 * volume, part_deg=part, part_depth=.0025)
    fc = cap_sdf(f_head, cp)
    fface = lambda P: S.ellipsoid(P, (0.075, 0, 1.615), (0.06, 0.066, 0.105))
    favoid = _union(fc, f_body, fface)
    parts = [cp]
    back_len = back_len or length
    def mk(nm, phi, e, want, L, steer, w=width, stick=.35, wv=wave, tw=0.0):
        p0 = seed_on(fc, phi, e)
        d0 = tangent_dir(p0, fc, want)
        path = trace_clump(fc, favoid, p0, d0, L, rows, steer, stick_until=stick, lift=thick * .35,
                           wave=(wv * rng_.uniform(.5, 1), rng_.uniform(1, 2.2)), margin=.004)
        parts.append(clump_part(nm, path, fc, w * rng_.uniform(.85, 1.15), thick * rng_.uniform(.85, 1.1), K=K,
                                twist=tw))
    # big side (character's right, -Y): sweep from the part across the top and down
    for i in range(n_side):
        e = 84 - i * 5.5; phi = part - 4 - i * 2.5
        L = length * rng_.uniform(.9, 1.05)
        def steer(p, t, i=i):
            side = A((0, -1, 0)); down = A((0, 0, -1)); back = A((-1, 0, 0))
            k = sstep(0, .35, t)
            return side * (1 - k) + down * (.3 + 1.2 * k) + back * (.45 - .1 * i) * (1 - k)
        mk(f'cl_r{i}', phi, e, (rng_.uniform(-.1, .1), -1, -.3), L, steer)
    # small side (+Y)
    for i in range(n_left if n_left is not None else max(2, n_side // 2)):
        e = 84 - i * 6.5; phi = part + 5 + i * 2.5
        L = length * rng_.uniform(.9, 1.05)
        def steer(p, t):
            k = sstep(0, .35, t)
            return A((0, 1, 0)) * (1 - k) + A((0, 0, -1)) * (.3 + 1.2 * k) + A((-.4, 0, 0)) * (1 - k)
        mk(f'cl_l{i}', phi, e, (0, 1, -.4), L, steer)
    # back: from the crown down
    for i in range(n_back):
        phi = 180 + (i - (n_back - 1) / 2) * (150 / max(1, n_back - 1))
        e = 70 - abs(i - (n_back - 1) / 2) * 4
        L = back_len * rng_.uniform(.95, 1.08)
        def steer(p, t, phi=phi):
            out = A((math.cos(math.radians(phi)), math.sin(math.radians(phi)), 0))
            return out * .5 * (1 - sstep(.2, .6, t)) + A((0, 0, -1)) * (.6 + t)
        mk(f'cl_b{i}', phi, e, (-1, 0, -.6), L, steer, w=width * 1.15)
    # face framing pieces (fall in front of the shoulders)
    for i, s in enumerate((-1, 1)[:n_front]):
        phi = s * 52; e = 30
        def steer(p, t, s=s):
            return A((.35, s * .55, -1)) * (1, 1, 1)
        mk(f'cl_f{i}', phi, e, (.2, s * .4, -1), length * .85, steer, w=width * .85, stick=.2)
    return parts


def short_hair(f_head, seed=3, part=28, n=12, length=.075, width=.04, thick=.011, line=None, volume=1.0,
               sweep=(-.8, -.35), messy=.3, fringe=0, K=7, rows=7, top_extra=.016):
    """Short combed hair: cap + layered short clumps from the front/part towards the back/sides."""
    rng_ = np.random.default_rng(seed)
    cp = cap('hair_cap', f_head, line=line or DEFAULT_LINE, thick=((0, .011 * volume), (90, .010 * volume), (180, .012 * volume)),
             top_extra=top_extra * volume, part_deg=part, part_depth=.003 if part is not None else 0, edge=.01)
    fc = cap_sdf(f_head, cp)
    parts = [cp]
    # grid of seeds over the top (phi, e)
    seeds = []
    for e in (34, 46, 58, 70, 80):
        k = {34: 7, 46: 7, 58: 6, 70: 4, 80: 2}[e]
        for phi in np.linspace(-62, 62, k) if e < 70 else np.linspace(-40, 40, k):
            seeds.append((phi + rng_.uniform(-6, 6), e + rng_.uniform(-3, 3)))
    rng_.shuffle(seeds)
    seeds = seeds[:n]
    for i, (phi, e) in enumerate(sorted(seeds, key=lambda s: -s[1])):
        side = -1 if (part is None or phi < part) else 1
        want = A((sweep[0], side * abs(sweep[1]) + rng_.uniform(-.2, .2) * messy, -.2))
        p0 = seed_on(fc, phi, e); d0 = tangent_dir(p0, fc, want)
        steer = lambda p, t, want=want: want + A((0, 0, -.6 * t))
        L = length * rng_.uniform(.8, 1.2)
        path = trace_clump(fc, fc, p0, d0, L, rows, steer, stick_until=1.0, lift=thick * .25, margin=-1)
        parts.append(clump_part(f'tuft{i}', path, fc, width * rng_.uniform(.8, 1.2), thick * rng_.uniform(.8, 1.1), K=K,
                                taper=(.9, .15)))
    for i in range(fringe):
        phi = -18 + i * 12
        p0 = seed_on(fc, phi, 40); want = A((1, -.3, -.6))
        path = trace_clump(fc, fc, p0, tangent_dir(p0, fc, want), length * .6, rows, lambda p, t: A((.6, -.4, -1)),
                           stick_until=1.0, lift=thick * .3, margin=-1)
        parts.append(clump_part(f'fringe{i}', path, fc, width * .9, thick, K=K, taper=(.9, .15)))
    return parts


def curly_puff(f_head, seed=5, line=None, puff_c=(-0.03, 0, 1.76), puff_r=(.085, .088, .05), n_puff=25,
               n_front=7, blob=.034, band_sw='tee_mustard'):
    """Review #11: ~25 larger, smoother (subdivided) curls instead of 40 faceted ones."""
    rng_ = np.random.default_rng(seed)
    cp = cap('hair_cap', f_head, line=line or DEFAULT_LINE, thick=((0, .007), (180, .008)), top_extra=.004, edge=.006)
    parts = [cp]
    fc = cap_sdf(f_head, cp)
    c = A(puff_c); R = A(puff_r)
    # puff core (keeps gaps between curls dark hair, not scalp)
    core = uvsphere('puff_core', c + A((0, 0, .004)), R * .93, 7, 12, 'hair', tag='hair')
    core.uv = [[(.5 + .2 * math.atan2(*core.V[i][:2][::-1]) / np.pi, .5 + (core.V[i][2] - c[2]) * 3) for i in fc_] for fc_ in core.F]
    parts.append(core)
    # fibonacci distribution of curls on the upper part of the puff ellipsoid
    # Poisson-disc-like random points on the upper part of the puff (no visible rows)
    pts = []; tries = 0
    while len(pts) < n_puff and tries < 6000:
        tries += 1
        d = nrm(rng_.normal(0, 1, 3))
        if d[2] < -.3: continue
        if all(np.dot(d, q) < math.cos(math.radians(32)) for q in pts): pts.append(d)
    for k, d in enumerate(pts):
        pos = c + d * R * rng_.uniform(.96, 1.05)
        rad = blob * rng_.uniform(.8, 1.2)
        parts.append(curl_blob(f'curl{k}', pos, rad, seed * 100 + k, squash=(1, 1, rng_.uniform(.85, 1.0)),
                               up=nrm(rng_.normal(0, 1, 3)), rows=7, cols=10))
    # row of curls across the top front (hairline to puff)
    for j in range(n_front):
        phi = -60 + 120 * j / (n_front - 1)
        p0 = seed_on(fc, phi, 52 + 6 * math.cos(math.radians(phi * 1.5)))
        g = nrm(S.grad(fc, p0[None])[0])
        parts.append(curl_blob(f'frow{j}', p0 + g * .012, blob * .75 * rng_.uniform(.9, 1.1), seed * 300 + j,
                               squash=(1, 1, .8), up=g, rows=6, cols=9))
    # small baby curls at the temples / nape
    for j, (phi, e) in enumerate([]):
        p0 = seed_on(fc, phi, e); g = nrm(S.grad(fc, p0[None])[0])
        parts.append(curl_blob(f'baby{j}', p0 + g * .004, .011, seed * 500 + j, rows=4, cols=6, up=g))
    # scrunchie at the base of the puff
    ang = np.linspace(0, 2 * np.pi, 24, endpoint=False)
    bc = c + A((.0, 0, -R[2] * .55))
    P = A([bc + A((R[0] * .7 * math.cos(a), R[1] * .7 * math.sin(a), 0)) for a in ang])
    T, O, U = closed_frames(P)
    from clothes import ring_loft
    sc = ring_loft('scrunchie', P, O, U, ring(6, .011, .012, 2.0), 'char_atlas')
    sc.set_uv_swatch(band_sw); sc.tag = 'hair'
    parts.append(sc)
    return parts


def hair_under_hat(f_head, seed=7, line=None, n=12, length=.07, width=.032, thick=.009):
    """Visible hair below a hat brim: cap only up to e~50, plus clumps over the ears / nape."""
    rng_ = np.random.default_rng(seed)
    cp = cap('hair_cap', f_head, line=line or DEFAULT_LINE, thick=((0, .009), (180, .011)), top_extra=.003, edge=.008, e_top=62, rows=8)
    fc = cap_sdf(f_head, cp)
    parts = [cp]
    for i in range(n):
        phi = -170 + 340 * i / (n - 1)
        if abs(phi) < 50: continue
        e = 30 if abs(phi) < 120 else 22
        p0 = seed_on(fc, phi, e)
        out = A((math.cos(math.radians(phi)), math.sin(math.radians(phi)), 0))
        want = out * .25 + A((0, 0, -1)) + A((-.3, 0, 0))
        path = trace_clump(fc, fc, p0, tangent_dir(p0, fc, want), length * rng_.uniform(.8, 1.25), 7,
                           lambda p, t, want=want: want, stick_until=1.0, lift=thick * .35, margin=-1)
        parts.append(clump_part(f'side{i}', path, fc, width * rng_.uniform(.85, 1.15), thick, K=5, taper=(.9, .15)))
    return parts


def hair_under_scarf(f_head, seed=9):
    """Dot: fringe and sides peeking out from under the headscarf + a low bun at the nape."""
    rng_ = np.random.default_rng(seed)
    cp = cap('hair_cap', f_head, line=DEFAULT_LINE, thick=((0, .008),), top_extra=.0, edge=.006, e_top=70, rows=7)
    fc = cap_sdf(f_head, cp)
    parts = [cp]
    for i, phi in enumerate([-38, -22, -6, 10, 26, 40]):
        p0 = seed_on(fc, phi, 44)
        want = A((.4, (1 if phi > 0 else -1) * .8, -.7))
        path = trace_clump(fc, fc, p0, tangent_dir(p0, fc, want), .06, 6, lambda p, t, want=want: want,
                           stick_until=1.0, lift=.004, margin=-1)
        parts.append(clump_part(f'fringe{i}', path, fc, .03, .008, K=5, taper=(.9, .2)))
    for i, s in enumerate((1, -1)):
        p0 = seed_on(fc, s * 60, 26)
        path = trace_clump(fc, fc, p0, tangent_dir(p0, fc, (-.2, 0, -1)), .04, 5, lambda p, t: A((-.2, 0, -1)),
                           stick_until=1.0, lift=.003, margin=-1)
        sd = clump_part(f'side{i}', path, fc, .018, .007, K=6, taper=(.9, .25))
        sd.set_uv_swatch('hair_grey'); sd.tag = 'hair'          # review #14: a touch of grey at the temples
        parts.append(sd)
    return parts


def scalp_arc(fc, a0, a1, n, lift, bulge=0.0):
    """Points on the cap surface interpolating (phi, e) degrees from a0 to a1 (+lift above it)."""
    P = []
    for t in np.linspace(0, 1, n):
        tp = 1 - (1 - t) ** 1.6; te = t ** 1.8                 # move sideways first, drop late (clears the face)
        ph = math.radians(a0[0] + (a1[0] - a0[0]) * tp); e = math.radians(a0[1] + (a1[1] - a0[1]) * te)
        d = sph_dir(ph, e)
        tt = S.ray_hit(fc, CH[None], d[None], .25, 80)[0]
        lt = -.004 + (lift + .004) * sstep(0, .4, t)
        P.append(CH + d * (tt + lt + bulge * math.sin(math.pi * t)))
    return A(P)


def fall_path(p0, d0, L, n, favoid, drift=(-.15, 0), margin=.006, sway=0.0, rng_=None):
    P = [A(p0)]; d = nrm(d0); ds = L / (n - 1)
    for i in range(1, n):
        t = i / (n - 1)
        want = nrm(A((drift[0], drift[1], -1)))
        d = nrm(d * .45 + want * .55)
        q = P[-1] + d * ds
        if sway: q = q + A((0, 1, 0)) * sway * math.sin(t * 5 + (rng_.uniform(0, 6) if rng_ is not None else 0)) * ds
        for _ in range(2):
            dv = favoid(q[None])[0]
            if dv < margin:
                g = nrm(S.grad(favoid, q[None])[0]); q = q + g * (margin - dv)
        d = nrm(q - P[-1]); P.append(q)
    return A(P)


def long_hair2(f_head, f_body, seed=1, part=22, n_major=4, n_minor=2, n_back=7, scalp_n=5, fall_n=7,
               fall_len=.26, back_len=.3, width=.072, thick=.017, sway=.3, volume=1.0, front=True, out=1.0,
               line=None, K=8, body_lift=.015, back_w=1.0):
    """Long hair from explicit paths: scalp arc (part -> drop point at the side/back) + gravity fall.
    Review #11: a fuller smooth cap (+1-1.5 cm), 3-4 large rounded locks (8-sided) instead of many planks,
    #18: strands kept 1.5 cm off the coat at z 1.38-1.50 (lower part weighted to spine_03/neck in rig)."""
    rng_ = np.random.default_rng(seed)
    cp = cap('hair_cap', f_head, line=line or DEFAULT_LINE, thick=((0, .016 * volume), (90, .022 * volume), (180, .024 * volume)),
             top_extra=.012 * volume, part_deg=part, part_depth=.004, edge=.016)
    fc = cap_sdf(f_head, cp)
    fface = lambda P: S.ellipsoid(P, (0.075, 0, 1.615), (0.062, 0.068, 0.11))
    zb = lambda P: sstep(1.33, 1.38, P[:, 2]) * sstep(1.56, 1.50, P[:, 2])
    fbl = lambda P: f_body(P) - body_lift * zb(P)
    favoid = _union(fc, fbl, fface)
    parts = [cp]
    def make(nm, a0, a1, L, drift, w, lift, bulge=.004, rf=.35):
        arc = scalp_arc(fc, a0, a1, scalp_n, lift, bulge)
        d0 = arc[-1] - arc[-2]
        fp = fall_path(arc[-1], d0, L, fall_n, favoid, drift=drift, sway=sway * .01, rng_=rng_)
        path = np.vstack([arc, fp[1:]])
        cp_ = clump_part(nm, path, favoid, w, thick * rng_.uniform(.85, 1.1), K=K, taper=(.8, .12), root_fade=rf)
        cp_.hair_low = True
        parts.append(cp_)
    # major side (towards -Y when part > 0)
    sg = -1 if part >= 0 else 1
    for i in range(n_major):
        t = i / max(1, n_major - 1)
        a0 = (part + sg * 10, 66 - 30 * t)                 # from beside the part (the crown itself is the smooth cap)
        drop = (sg * (118 - 58 * t), 4 - 14 * (1 - t))      # front clumps drop near the temple, rear ones behind the ear
        L = fall_len * rng_.uniform(.92, 1.08) * (1 - .15 * t)
        make(f'maj{i}', a0, drop, L, (-.2 * (1 - t) - .05, sg * .05 * out), width * rng_.uniform(.9, 1.1), thick * (.5 + .4 * (1 - t)))
    for i in range(n_minor):
        t = i / max(1, n_minor - 1)
        a0 = (part - sg * 10, 64 - 28 * t)
        drop = (-sg * (112 - 50 * t), 2 - 12 * (1 - t))
        L = fall_len * rng_.uniform(.92, 1.08)
        make(f'min{i}', a0, drop, L, (-.2, -sg * .05 * out), width * rng_.uniform(.9, 1.1), thick * (.5 + .4 * (1 - t)))
    for i in range(n_back):
        t = i / max(1, n_back - 1)
        ph = 180 + (t - .5) * 120
        a0 = (180 + (t - .5) * 70, 50); drop = (ph, -18 - 6 * abs(math.cos(math.radians(ph))))
        L = back_len * rng_.uniform(.92, 1.08)
        make(f'back{i}', a0, drop, L, (-.1, 0), width * back_w * rng_.uniform(.9, 1.1), thick * .75, bulge=.008)
    if front:
        for s in (1, -1):
            a0 = (part + s * 6, 38); drop = (s * 62, 8)
            make(f'front{s}', a0, drop, fall_len * .95, (.0, s * .04), width * .8, thick * 1.0, bulge=.002)
    return parts


def long_hair3(f_head, f_body, cw=1.0, part=22, zb=1.30, seed=1, T=.02, grooves=9, front_locks=True,
               width=.06, thick=.016, sweep=0.0, lock_len=.24, front_locks_=False, flip=.008):
    """Review #11 (long hair): one smooth hair mass (crown + back curtain + side falls) from an SDF, ray-projected
    from a medial axis like the body, with a clean parting groove and a few broad lock grooves; plus two rounded
    face-framing locks. Replaces the many flat 'plank' clumps. The mass sits 2 cm off the skull (volume) and
    1.5 cm off the coat."""
    from body import tube_project, smooth_path as spath
    rng_ = np.random.default_rng(seed)
    cc = A((-0.016, 0, 1.668)); R = A((0.101 + T, 0.0765 * cw + T, 0.094 + T * 1.15))
    pr = math.radians(part)
    face_c = A((0.10, 0, 1.585)); face_r = A((0.085, 0.072 * cw, 0.118))
    def f(P):
        d = S.ellipsoid(P, cc, R)
        # back curtain and side falls
        zm = (1.62 + zb) / 2; hz = (1.62 - zb) / 2
        d = S.smin(d, S.rbox(P, (-0.085, 0, zm), (0.05, 0.095 * cw, hz), .04), .05)
        for s in (1, -1):
            d = S.smin(d, S.rbox(P, (-0.04, s * 0.078 * cw, 1.53), (.042, .026, .085), .022), .04)
        # gentle flare at the ends
        d = d - flip * sstep(zb + .12, zb, P[:, 2])
        # lock grooves (around the head, fading in below the crown) + parting
        az = np.arctan2(P[:, 1], P[:, 0] + .03)
        d = d + .0035 * np.sin(grooves * az + seed) * sstep(1.70, 1.60, P[:, 2])
        a = cc + R * nrm(A((.5, .3 * math.sin(pr), .85))); b = cc + R * nrm(A((-.2, .15 * math.sin(pr), 1)))
        d = S.smax(d, -S.capsule(P, a, b, .006), .006)
        # face: the mass thins smoothly to under the skin towards the face (soft hairline, no cut edge)
        Q = P - face_c; Q[:, 2] -= sweep * Q[:, 1]      # side-swept hairline
        k0 = np.linalg.norm(Q / face_r, axis=1)
        d = d + sstep(1.07, .9, k0) * (T + .014)
        # the coat collar stands off the back of the neck: the hair falls over it (fuller at the nape), 1.5 cm off the coat
        d = d - .018 * np.exp(-((P[:, 2] - 1.43) / .05) ** 2) * sstep(.0, -.06, P[:, 0]) * sstep(.09, .05, np.abs(P[:, 1]))
        lift = .015
        d = S.smax(d, -(f_body(P) - lift), .01)
        d = S.smax(d, zb - .02 - P[:, 2], .01)
        return d
    axis = smooth_path_pts([(-0.01, 0, 1.70), (-0.02, 0, 1.62), (-0.07, 0, 1.52), (-0.11, 0, 1.42), (-0.125, 0, zb + .03)], 18)
    p = tube_project('hair_mass', axis, 38, f, n0=(-1, 0, 0), cap0_deg=86, cap1_deg=70, cap_rows=9, mat='hair', tag='hair',
                     tmax=.2)
    p.uv = [[((math.atan2(q[1], q[0] + .02) / (2 * np.pi) + .5) * 3, np.clip((1.80 - q[2]) / .55, 0, 1) * .9 + .05)
             for q in p.V[list(fc)]] for fc in p.F]
    p.hair_low = True
    parts = [p]
    if front_locks and front_locks_:
        favoid = lambda P: np.minimum(f(P), f_body(P) - .012)
        for s in (1, -1):
            pts = [A((.03, s * .078 * cw, 1.66)), A((.045, s * .088 * cw, 1.58)), A((.045, s * .092 * cw, 1.50)),
                   A((.05, s * .10 * cw, 1.44)), A((.06, s * .105 * cw, 1.38))]
            P = spath(pts, 10)
            for k in range(len(P)):
                for _ in range(3):
                    dv = favoid(P[k][None])[0]
                    if dv < .004:
                        g = nrm(S.grad(favoid, P[k][None])[0]); P[k] = P[k] + g * (.004 - dv)
            P = P[: max(4, int(len(P) * lock_len / .3))]
            cl = clump_part(f'front_lock{s}', P, favoid, width, thick, K=8, taper=(.85, .2), root_fade=.25)
            cl.hair_low = True
            parts.append(cl)
    return parts


def smooth_path_pts(pts, n):
    from body import smooth_path
    return smooth_path(pts, n)
