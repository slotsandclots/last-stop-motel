"""Clothing details: bands (hems/cuffs), collars, lapels, zips, pockets, buttons, panels, straps."""
import numpy as np, math
from ckit import *


def closed_frames(P, up=(0, 0, 1)):
    """For a closed loop P (M,3) around an axis: T along loop, O outward (horizontal-ish), U = cross."""
    T = nrm(np.roll(P, -1, 0) - np.roll(P, 1, 0))
    c = P.mean(0); O = P - c
    upv = A(up)
    O = O - (O @ upv)[:, None] * upv
    O = nrm(O - (O * T).sum(1, keepdims=True) * T)
    U = np.cross(T, O)
    if (U @ upv).mean() < 0: U = -U
    return T, O, U


def ring_loft(name, P, O, U, prof, mat, closed=True, **kw):
    """Sweep a 2D profile (K,2) in (out, up) coords along loop points P with per-point out/up dirs.
    prof may be (M,K,2) for per-point profiles. closed: loop wraps around."""
    P = A(P); M = len(P); prof = A(prof)
    if prof.ndim == 2: prof = np.broadcast_to(prof, (M,) + prof.shape)
    K = prof.shape[1]
    V = (P[:, None] + prof[..., 0:1] * O[:, None] + prof[..., 1:2] * U[:, None]).reshape(-1, 3)
    F = []; UV = []
    seg = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]
    rng_ = range(M) if closed else range(M - 1)
    for i in rng_:
        j = (i + 1) % M
        for k in range(K):
            k2 = (k + 1) % K
            F.append((i * K + k, j * K + k, j * K + k2, i * K + k2))
            u0 = seg[i]; u1 = seg[i] + np.linalg.norm(P[j] - P[i])
            UV.append([(u0, k * .01), (u1, k * .01), (u1, (k + 1) * .01), (u0, (k + 1) * .01)])
    p = Part(name, V, F, UV, mat, **kw)
    # Fix 2: wind outward by construction. Face normal = cross(T, d prof/dk): out of the profile when the profile
    # runs clockwise in a right-handed (T, O, U) frame (or counter-clockwise in a left-handed one).
    T = np.roll(P, -1, 0) - np.roll(P, 1, 0) if closed else np.gradient(P, axis=0)
    hand = np.sign(np.einsum('ij,ij->i', np.cross(T, O), U).sum())
    area = sum(polygon_area2d(q) for q in prof)
    if area * hand > 0: p.flip()
    p.oriented = True
    return p


def thick_profile(pts, t):
    """Open 2D polyline -> closed thin profile (offset +-t/2 along its normals)."""
    pts = A(pts); d = np.gradient(pts, axis=0); d = d / np.linalg.norm(d, axis=1, keepdims=True)
    n = np.stack([-d[:, 1], d[:, 0]], 1)
    a = pts + n * t / 2; b = pts - n * t / 2
    return np.vstack([a, b[::-1]])


def band(name, ringpts, axis_c, h, t, mat, out_off=0.0, up=(0, 0, 1), K=5, roll=0.0, **kw):
    """Rolled band (hem, cuff): elliptic section (half-height h, half-thickness t) centred out_off outside
    the ring. axis_c: a point on the tube axis (for outward dirs)."""
    P = A(ringpts); T, O, U = closed_frames(P, up)
    O = nrm(P - A(axis_c)); O = nrm(O - (O * U).sum(1, keepdims=True) * U)
    prof = ring(K, t, h, 2.6, off=(out_off, roll))
    return fix_out(ring_loft(name, P, O, U, prof, mat, **kw), P.mean(0))


def fix_out(p, inside):
    if orient_known(p): return p          # Fix 2: exact for generator-wound / closed parts
    s = 0
    for fc in p.F:
        pts = p.V[list(fc)]; n = np.cross(pts[1] - pts[0], pts[2] - pts[0])
        s += np.dot(n, pts.mean(0) - inside)
    if s < 0: p.flip()
    return p


def ring_of(part, row):
    c = part.cols
    return part.V[row * c:(row + 1) * c]


def resample_loop(P, n, smooth=2):
    P = A(P)
    for _ in range(smooth):
        P = (np.roll(P, 1, 0) + 2 * P + np.roll(P, -1, 0)) / 4
    Q = np.vstack([P, P[:1]])
    seg = np.r_[0, np.cumsum(np.linalg.norm(np.diff(Q, axis=0), axis=1))]
    s = np.linspace(0, seg[-1], n, endpoint=False)
    return np.stack([np.interp(s, seg, Q[:, i]) for i in range(3)], 1)


# ---------------------------------------------------------------- surface panels
def front_seed(f, P, seed):
    """seed='front': move points onto the surface by a ray from inside the body towards +X (stable for
    pieces on the chest / belly); 'back': towards -X."""
    if seed is None: return P
    d = A((1, 0, 0)) if seed == 'front' else A((-1, 0, 0))
    O = P.copy(); O[:, 0] = 0.0 if seed == 'front' else 0.0
    O[:, 0] = np.where(seed == 'front', -0.02, 0.02)
    t = S.ray_hit(f, O, np.tile(d, (len(P), 1)), .4, 120)
    return O + d * t[:, None]

def panel(name, f, corners, nu, nv, off, th, mat, warp=None, rim=True, seed=None, **kw):
    """Thick panel lying on SDF f at offset 'off' (outer at off+th). corners: 4 pts (00, 10, 11, 01) bilinear,
    or a function (u, v) -> point. warp(u, v, P) optional."""
    us = np.linspace(0, 1, nu); vs = np.linspace(0, 1, nv)
    G = []
    for v in vs:
        for u in us:
            if callable(corners): G.append(corners(u, v))
            else:
                c = [A(x) for x in corners]
                G.append((1 - u) * (1 - v) * c[0] + u * (1 - v) * c[1] + u * v * c[2] + (1 - u) * v * c[3])
    G = front_seed(f, A(G), seed)
    Pin = S.project(f, G, 6, off)
    g = nrm(S.grad(f, Pin)); Pout = Pin + g * th
    n = nu * nv
    V = np.vstack([Pout, Pin])
    F = []
    for j in range(nv - 1):
        for i in range(nu - 1):
            a = j * nu + i
            F.append((a, a + 1, a + nu + 1, a + nu))
            F.append((n + a, n + a + nu, n + a + nu + 1, n + a + 1))
    if rim:
        border = [j * 0 + i for i in range(nu)] + [i * nu + nu - 1 for i in range(1, nv)] + \
                 [(nv - 1) * nu + i for i in range(nu - 2, -1, -1)] + [i * nu for i in range(nv - 2, 0, -1)]
        for a, b in zip(border, border[1:] + border[:1]):
            F.append((b, a, n + a, n + b))
    p = Part(name, V, F, None, mat, **kw)
    box_uv_world(p)
    return fix_out_normals(p, f)


def fix_out_normals(p, f):
    """orient so normals point to +f (outside). Fix 2: closed / generator-wound parts are oriented exactly
    (orient_known); the sampled test below only decides open sheets. (For a thin closed solid lying on f, the
    top and bottom faces cancel in this sum, so it used to pick a random winding for strips, plackets, facings,
    pockets and flaps.)"""
    if orient_known(p): return p
    s = 0
    for fc in p.F[:: max(1, len(p.F) // 30)]:
        pts = p.V[list(fc)]; n = np.cross(pts[1] - pts[0], pts[2] - pts[0]); c = pts.mean(0)
        s += f((c + nrm(n) * .003)[None])[0] - f((c - nrm(n) * .003)[None])[0]
    if s < 0: p.flip()
    return p


def strip_on(name, f, pts, width, off, th, mat, n=None, cap=True, seed=None, **kw):
    """Flat strap/strip following polyline pts on surface f (width across, thickness th)."""
    P = smooth_path(pts, n or max(4, len(pts)))
    P = S.project(f, front_seed(f, P, seed), 6, off)
    G = nrm(S.grad(f, P)); T = nrm(np.gradient(P, axis=0)); T = nrm(T - (T * G).sum(1, keepdims=True) * G)
    B = np.cross(T, G)
    w = A(width) if np.ndim(width) else np.full(len(P), width)
    secs = A([[(0, -wi / 2), (0, wi / 2), (th, wi / 2), (th, -wi / 2)] for wi in w])
    p = loft(name, P, secs, frames=(T, G, B), mat=mat, cap0='fan' if cap else None, cap1='fan' if cap else None, **kw)
    box_uv_world(p)
    return fix_out_normals(p, f)


def smooth_path(pts, n):
    P = A(pts)
    if len(P) < 3:
        return np.stack([np.linspace(P[0][i], P[-1][i], n) for i in range(3)], 1)
    seg = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]
    s = np.linspace(0, seg[-1], n); out = []
    for x in s:
        i = min(np.searchsorted(seg, x, 'right') - 1, len(P) - 2)
        t = (x - seg[i]) / max(seg[i + 1] - seg[i], 1e-9)
        p0 = P[max(i - 1, 0)]; p1 = P[i]; p2 = P[i + 1]; p3 = P[min(i + 2, len(P) - 1)]
        t2, t3 = t * t, t * t * t
        out.append(.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
    return A(out)


def disc(name, c, n, r, th, mat, K=8, **kw):
    """Small button/stud: short cylinder with domed top, axis n."""
    n = nrm(n); x = nrm(np.cross(n, [0, 0, 1] if abs(n[2]) < .9 else [1, 0, 0])); y = np.cross(n, x)
    a = np.linspace(0, 2 * np.pi, K, endpoint=False)
    rim0 = [A(c) + r * (math.cos(t) * x + math.sin(t) * y) for t in a]
    rim1 = [p + n * th for p in rim0]
    V = rim0 + rim1 + [A(c) + n * th * 1.4]
    F = [(i, (i + 1) % K, K + (i + 1) % K, K + i) for i in range(K)] + [(K + i, K + (i + 1) % K, 2 * K) for i in range(K)]
    p = Part(name, V, F, None, mat, **kw)
    return p


# ---------------------------------------------------------------- collars
def neck_loop(torso):
    """Top ring of the jacket torso (neck opening)."""
    return ring_of(torso, torso.rows - 1)


def collar(name, torso, f_torso, style, mat, gap_deg=26, M=26, h_stand=.032, fall=.045, tip=.05, th=.005,
           lift=0.0, f_neck=None, neck_gap=.003, **kw):
    """style: 'fall' (shirt/jacket collar folded over), 'stand' (zip jacket), 'band' (smock)."""
    top = neck_loop(torso); c = top.mean(0)
    # parametrise by angle around the neck, 0 = front, gap at the front
    ang = np.radians(np.linspace(gap_deg, 360 - gap_deg, M))
    rr = []
    from body import neckline
    c = A((-0.011, 0, 1.45))
    for a in ang:
        d = A((math.cos(a), math.sin(a), 0))
        zz = float(neckline(c[0] + .07 * math.cos(a))) - .007
        O = A([[c[0], 0, 1.43]]); dd = nrm(A((math.cos(a), math.sin(a), (zz - 1.43) / .075)))
        t = S.ray_hit(f_torso, O, dd[None], .2, 60)[0]
        rr.append(O[0] + dd * t - d * .004)
    P = A(rr)
    U = np.tile([0, 0, 1.], (M, 1))
    O = nrm(np.stack([np.cos(ang), np.sin(ang), np.zeros(M)], 1))
    T = nrm(np.gradient(P, axis=0))
    profs = []
    for ai, a in enumerate(ang):
        dx = 0.0
        if f_neck is not None:
            # review #8: lean the stand in so its top edge sits <= neck_gap from the neck skin
            hs0 = h_stand * (.75 + .25 * abs(math.sin(a / 2)))
            ztop = P[ai, 2] + lift + hs0
            ax = A((-0.03 + .0837 * (ztop - 1.385), 0, ztop))
            tn = S.ray_hit(f_neck, ax[None], O[ai][None], .15, 60)[0]
            Qn = ax + O[ai] * (tn + neck_gap + th / 2)
            dx = float(np.clip(np.dot(Qn - P[ai], O[ai]), -.025, 0))
        fr = 1 - abs(math.cos(a / 2))  # 1 at back, 0 at front
        fr = abs(math.sin(a / 2))
        frontness = sstep(.55, .98, 1 - fr)           # 1 near the front gap
        hs = h_stand * (.75 + .25 * fr)
        if style == 'stand':
            pts = [(0, -.012), (.001, hs * .5), (-.001, hs)]
        elif style == 'band':
            pts = [(0, -.012), (.002, hs * .6)]
        else:
            fl = fall + tip * frontness
            pts = [(-.002, -.014), (0, hs * .55), (.003, hs), (.010, hs + .004), (.018, hs - .004),
                   (.010 + fl * .55, hs - fl * .55 - .01), (.010 + fl * .78, hs - fl - .012)]
        pts = [(x + dx * float(np.clip((y + .005) / (hs + .005), 0, 1)), y) for x, y in pts]
        pts = smooth_path([(x, 0, y) for x, y in pts], 6 if len(pts) > 3 else 3)[:, [0, 2]]
        profs.append(thick_profile(pts, th))
    profs = A(profs)
    p = ring_loft(name, P + A((0, 0, lift)), O, U, profs, mat, closed=False, **kw)
    p.prof_K = profs.shape[1]
    box_uv_world(p)
    p = fix_out(p, c + A((0, 0, .02)))
    return p
