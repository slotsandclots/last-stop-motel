"""Tiny numpy SDF library (metres). All functions take P (N,3) and return (N,) distances."""
import numpy as np


def A(x): return np.asarray(x, np.float64)


def sphere(P, c, r): return np.linalg.norm(P - A(c), axis=1) - r


def ellipsoid(P, c, r, rot=None):
    """iq's bound-correct ellipsoid approximation. rot: 3x3 world->local (rows = local axes)."""
    Q = P - A(c)
    if rot is not None: Q = Q @ A(rot).T
    r = A(r)
    k0 = np.linalg.norm(Q / r, axis=1); k1 = np.linalg.norm(Q / (r * r), axis=1)
    return k0 * (k0 - 1.0) / np.maximum(k1, 1e-9)


def capsule(P, a, b, r):
    a, b = A(a), A(b); pa = P - a; ba = b - a
    h = np.clip((pa @ ba) / (ba @ ba), 0, 1)
    return np.linalg.norm(pa - h[:, None] * ba, axis=1) - r


def roundcone(P, a, b, r1, r2):
    """Capsule with linearly varying radius (cheap approximation, fine for gentle tapers)."""
    a, b = A(a), A(b); pa = P - a; ba = b - a
    h = np.clip((pa @ ba) / (ba @ ba), 0, 1)
    return np.linalg.norm(pa - h[:, None] * ba, axis=1) - (r1 + (r2 - r1) * h)


def rbox(P, c, half, r, rot=None):
    Q = P - A(c)
    if rot is not None: Q = Q @ A(rot).T
    q = np.abs(Q) - (A(half) - r)
    return np.linalg.norm(np.maximum(q, 0), axis=1) + np.minimum(q.max(1), 0) - r


def torus_y(P, c, R, r):
    Q = P - A(c)
    q = np.stack([np.hypot(Q[:, 0], Q[:, 2]) - R, Q[:, 1]], 1)
    return np.linalg.norm(q, axis=1) - r


def smin(a, b, k):
    if k <= 0: return np.minimum(a, b)
    h = np.clip(.5 + .5 * (b - a) / k, 0, 1)
    return b + (a - b) * h - k * h * (1 - h)


def smax(a, b, k):
    return -smin(-a, -b, k)


def sub(a, b, k=0):
    """a minus b (smooth)."""
    return smax(a, -b, k)


def rot_z(deg):
    t = np.radians(deg); c, s = np.cos(t), np.sin(t)
    return A([[c, s, 0], [-s, c, 0], [0, 0, 1]])


def rot_y(deg):
    t = np.radians(deg); c, s = np.cos(t), np.sin(t)
    return A([[c, 0, -s], [0, 1, 0], [s, 0, c]])


def rot_x(deg):
    t = np.radians(deg); c, s = np.cos(t), np.sin(t)
    return A([[1, 0, 0], [0, c, s], [0, -s, c]])


def grad(f, P, e=5e-4):
    g = np.zeros_like(P)
    for i in range(3):
        d = np.zeros(3); d[i] = e
        g[:, i] = (f(P + d) - f(P - d)) / (2 * e)
    return g


def project(f, P, iters=6, offset=0.0):
    """Move points onto the iso-surface f = offset (nearest-point Newton steps)."""
    P = P.copy()
    for _ in range(iters):
        d = f(P) - offset; g = grad(f, P)
        n2 = np.maximum((g * g).sum(1), 1e-9)
        P -= (d / n2)[:, None] * g
    return P


def ray_hit(f, O, D, tmax, steps=120, first=True, offset=0.0):
    """Distance along unit rays O + tD to the surface f = offset. first=True: first exit from inside
    (origins must be inside), else outermost crossing. Returns t (N,)."""
    N = len(O); ts = np.linspace(0, tmax, steps)
    inside_prev = np.ones(N, bool); lo = np.zeros(N); hi = np.full(N, tmax); found = np.zeros(N, bool)
    vals = np.stack([f(O + t * D) - offset for t in ts], 1)  # (N, steps)
    inside = vals < 0
    if first:
        exit_ = (~inside[:, 1:]) & inside[:, :-1]
        has = exit_.any(1); idx = np.argmax(exit_, 1)
    else:
        exit_ = (~inside[:, 1:]) & inside[:, :-1]
        has = exit_.any(1); idx = steps - 2 - np.argmax(exit_[:, ::-1], 1)
    lo = ts[idx]; hi = ts[np.minimum(idx + 1, steps - 1)]
    for _ in range(25):
        mid = (lo + hi) / 2
        ins = f(O + mid[:, None] * D) - offset < 0
        lo = np.where(ins, mid, lo); hi = np.where(ins, hi, mid)
    t = (lo + hi) / 2
    return np.where(has, t, tmax * 0 + lo)


def surface_nets(f, lo, hi, h):
    """Watertight quad mesh of {f < 0} via naive surface nets. Returns V (n,3), F (m,4)."""
    lo = A(lo); hi = A(hi)
    nx, ny, nz = (np.ceil((hi - lo) / h).astype(int) + 1)
    xs = lo[0] + np.arange(nx) * h; ys = lo[1] + np.arange(ny) * h; zs = lo[2] + np.arange(nz) * h
    G = np.stack(np.meshgrid(xs, ys, zs, indexing='ij'), -1).reshape(-1, 3)
    D = np.concatenate([f(G[i:i + 200000]) for i in range(0, len(G), 200000)]).reshape(nx, ny, nz)
    inside = D < 0
    # cells with a sign change
    c = np.zeros((nx - 1, ny - 1, nz - 1), np.int8)
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                c += inside[dx:nx - 1 + dx, dy:ny - 1 + dy, dz:nz - 1 + dz]
    active = (c > 0) & (c < 8)
    idx = -np.ones(active.shape, np.int64)
    ai = np.argwhere(active); idx[tuple(ai.T)] = np.arange(len(ai))
    V = lo + (ai + .5) * h
    F = []
    # edges along each axis with a sign change -> quad of the 4 cells sharing it
    for ax in range(3):
        s0 = [slice(0, n) for n in (nx, ny, nz)]; s1 = list(s0)
        s0[ax] = slice(0, (nx, ny, nz)[ax] - 1); s1[ax] = slice(1, (nx, ny, nz)[ax])
        ch = inside[tuple(s0)] != inside[tuple(s1)]
        e = np.argwhere(ch)
        flip = inside[tuple(s0)][tuple(e.T)]
        o1, o2 = [a for a in range(3) if a != ax]
        ok = (e[:, o1] > 0) & (e[:, o2] > 0) & (e[:, o1] < (nx, ny, nz)[o1] - 1) & (e[:, o2] < (nx, ny, nz)[o2] - 1)
        e = e[ok]; flip = flip[ok]
        def cell(d1, d2):
            q = e.copy(); q[:, o1] -= d1; q[:, o2] -= d2
            return idx[tuple(q.T)]
        a, b, cc, d = cell(1, 1), cell(0, 1), cell(0, 0), cell(1, 0)
        quads = np.stack([a, b, cc, d], 1)
        quads[flip] = quads[flip][:, ::-1]
        F.append(quads)
    F = np.concatenate(F)
    F = F[(F >= 0).all(1)]
    # snap vertices to the surface
    V = project(f, V, 4)
    return V, F
