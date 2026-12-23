"""Outfit assembly: jacket fronts (open / zip / blazer / smock), collars, cuffs, hems, pockets, trousers,
shoes, headwear (hat, headscarf), chest items (camera, tie, apron)."""
import numpy as np, math
from ckit import *
from clothes import *
from body import *
from props import sdf_solid, cube_sphere
from clothes import front_seed
from hair import cap
from head import CH
from rig import DI as rig_DI


def faces_where(p, pred):
    out = []
    for i, fc in enumerate(p.F):
        c = p.V[list(fc)].mean(0)
        if pred(c): out.append(i)
    return out


def set_face_mats(p, idx, mat):
    if isinstance(p.mat, str): p.mat = [p.mat] * len(p.F)
    for i in idx: p.mat[i] = mat


def atlas_faces(p, idx, sw):
    """Faces idx -> char_atlas swatch (UVs collapsed into the swatch, keeping layout)."""
    if isinstance(p.mat, str): p.mat = [p.mat] * len(p.F)
    if p.uv is None: box_uv_world(p)
    u0, v0, u1, v1 = PAL.swatch_uv(sw)
    pts = np.array([q for i in idx for q in p.uv[i]]) if idx else np.zeros((1, 2))
    mn = pts.min(0); sc = np.maximum(pts.max(0) - mn, 1e-9)
    for i in idx:
        p.uv[i] = [(u0 + (q[0] - mn[0]) / sc[0] * (u1 - u0), v0 + (q[1] - mn[1]) / sc[1] * (v1 - v0)) for q in p.uv[i]]
        p.mat[i] = 'char_atlas'


def mat_or_swatch(part, spec):
    """spec: material slot name, or ('atlas', swatch)."""
    if isinstance(spec, tuple):
        part.set_uv_swatch(spec[1])
    else:
        part.mat = spec
        if part.uv is None: box_uv_world(part)
    return part


def open_width(z, w_top, w_bot, z_v=None, z_neck=1.47):
    """Half-width of a front opening at height z."""
    if z_v is not None:      # blazer: V closes at z_v, slight cutaway below
        if z > z_v: return w_top * sstep(z_v, z_neck, z) ** .9
        return w_bot * sstep(z_v, z_v - .12, z)
    t = sstep(.85, z_neck, z)
    return w_bot + (w_top - w_bot) * t


def snap_v(torso, f, wfn):
    """Snap, per grid row, the vertex nearest to y = +-w(z) onto that line (clean V edges)."""
    cols = torso.cols
    for r in range(torso.rows):
        row = torso.V[r * cols:(r + 1) * cols]
        z = row[:, 2].mean(); w = wfn(z)
        if w < .002: continue
        for s in (1, -1):
            cand = [k for k in range(cols) if row[k, 0] > 0]
            if not cand or z > 1.45: continue
            k = min(cand, key=lambda k: abs(row[k, 1] - s * w))
            p = row[k].copy(); p[1] = s * w
            p = front_seed(f, p[None], 'front')[0]
            torso.V[r * cols + k] = p


def facing_strip(name, f, pts, s, w, th, mat):
    """Strip whose inner edge follows pts exactly and extends outward (side s) by w over the surface."""
    P = smooth_path(pts, max(8, len(pts)))
    G = nrm(S.grad(f, P)); T = nrm(np.gradient(P, axis=0)); T = nrm(T - (T * G).sum(1, keepdims=True) * G)
    B = np.cross(T, G)
    if (B[:, 1] * s).mean() < 0: B = -B
    secs = A([[(-.001, -.001), (-.001, w), (th, w), (th, -.001)]] * len(P))
    p = loft(name, P, secs, frames=(T, G, B), mat=mat, cap0='fan', cap1='fan')
    box_uv_world(p)
    return fix_out_normals(p, f)


def neck_facing(torso, ftor, fh, mat, gap_deg=0, M=40):
    """Review #8: closes the jacket's neck hole: a strip from the torso's top edge (under the collar) to the neck
    skin. Weights: torso weights at the outer edge, 50/50 neck / spine_03 at the skin (set in build via blend_w)."""
    top = neck_loop(torso); c = top.mean(0)
    ang = np.radians(np.linspace(gap_deg, 360 - gap_deg, M)) if gap_deg else np.radians(np.linspace(0, 360, M, endpoint=False))
    rows = []
    for a in ang:
        d = A((math.cos(a), math.sin(a), 0))
        # outer: torso surface a little below its top edge (hidden under the collar), inner: neck skin + 1 mm
        zo = c[2] - .004
        to = S.ray_hit(ftor, A([[c[0], 0, zo]]), d[None], .2, 60)[0]
        po = A((c[0], 0, zo)) + d * (to - .002)
        zi = c[2] + .006
        ax = A((-0.03 + .0837 * (zi - 1.385), 0, zi))
        ti = S.ray_hit(fh, ax[None], d[None], .15, 60)[0]
        pi = ax + d * (ti + .0012)
        rows.append([po, (po + pi) / 2 + A((0, 0, .003)), pi])
    rows = A(rows)                       # (M, 3, 3)
    V = rows.reshape(-1, 3); F = []
    closed = not gap_deg
    for i in range(M if closed else M - 1):
        j = (i + 1) % M
        for k in range(2):
            F.append((i * 3 + k, j * 3 + k, j * 3 + k + 1, i * 3 + k + 1))
    p = Part('neck_facing', V, F, None, mat, tag='cloth')
    box_uv_world(p)
    fix_out(p, c + A((0, 0, .08)))
    alpha = np.tile([0., .5, 1.], M)
    def bw(co, W, alpha=alpha):
        R = np.zeros_like(W); R[:, rig_DI['neck']] = .5; R[:, rig_DI['spine_03']] = .5
        return W * (1 - alpha[:, None]) + R * alpha[:, None]
    p.blend_w = bw
    return p


def push_out_pairs(cp, f, out, off):
    """Keep a collar outside the jacket (vertices flagged in 'out' go to f = off). Fix 2: the two sides of the
    5 mm thick collar profile (a[j] and b[j], profile indices j and K-1-j) are moved together, by the larger of
    their two pushes, so the profile keeps its thickness and side order. Projecting every vertex on its own
    collapsed both sides of the fall tip onto one surface and crossed them over: a few inside-out faces under
    every collar."""
    if not out.any(): return
    K = cp.prof_K
    Q = cp.V.copy(); Q[out] = S.project(f, cp.V[out], 4, off)
    D = (Q - cp.V).reshape(-1, K, 3); V = cp.V.reshape(-1, K, 3)
    for j in range(K // 2):
        a, b = D[:, j], D[:, K - 1 - j]
        m = (np.linalg.norm(a, axis=1) >= np.linalg.norm(b, axis=1))[:, None]
        mv = np.where(m, a, b)
        V[:, j] += mv; V[:, K - 1 - j] += mv
    cp.V = V.reshape(-1, 3)


def outfit(b, o, torso, ftor, sleeves, legs_part, pelvis_part, ftrousers, fh=None, sources=None):
    """Returns extra parts and sets materials on torso/sleeves/trousers."""
    parts = []
    jm = o['jacket']
    tm = o['trousers']
    ghost = None
    torso.mat = jm; box_uv_world(torso)
    for sp in sleeves: sp.mat = jm; box_uv_world(sp)
    front = o.get('front', 'open')
    # ---- front opening (inner top visible)
    if front in ('open', 'blazer'):
        wt, wb, zv = o.get('open_w', (.05, .045, None))
        if zv is None:
            nc = o.get('open_cols', 3); cols = torso.cols
            # faces of the grid in the central front columns (exact column lines -> clean straight edges)
            idx = []
            for k, fc in enumerate(torso.F):
                if k >= (torso.rows - 1) * cols: continue
                c = k % cols
                if c < nc or c >= cols - nc: idx.append(k)
            Vt = torso.V.reshape(-1, cols, 3)[:, :, :] if len(torso.V) == torso.rows * cols else None
            edge_y = {s: [] for s in (1, -1)}
            for r in range(torso.rows):
                edge_y[1].append(torso.V[r * cols + nc]); edge_y[-1].append(torso.V[r * cols + (cols - nc)])
        else:
            snap_v(torso, ftor, lambda z: open_width(z, wt, wb, zv))
            def inside(c):
                return c[0] > 0.0 and abs(c[1]) < open_width(c[2], wt, wb, zv) + 1e-4 and c[2] < 1.5
            idx = faces_where(torso, inside)
            # review #1: a real opening. The blazer faces in the V are deleted (any vertex strictly inside the V),
            # and the shirt is its own layer 8 mm under the blazer surface, extending 3 cm under the blazer edges.
            def vin(v, m=-1e-3):
                return v[0] > 0.0 and abs(v[1]) < open_width(v[2], wt, wb, zv) + m and v[2] < 1.5
            ghost = torso.copy()
            hole = [k for k, fc in enumerate(torso.F) if any(vin(torso.V[i]) for i in fc)]
            under = [k for k, fc in enumerate(torso.F) if any(vin(torso.V[i], .03) for i in fc) and torso.V[list(fc)][:, 2].max() < 1.49]
            used = sorted({i for k in under for i in torso.F[k]}); rm = {a: n for n, a in enumerate(used)}
            SV = torso.V[used].copy(); G = nrm(S.grad(ftor, SV)); SV = SV - G * .008
            shirt = Part('shirt', SV, [tuple(rm[i] for i in torso.F[k]) for k in under], None, 'x', tag='cloth')
            box_uv_world(shirt)
            low = [k for k, fc in enumerate(shirt.F) if shirt.V[list(fc)][:, 2].mean() < .975]
            high = [k for k in range(len(shirt.F)) if k not in set(low)]
            shirt.mat = [tm] * len(shirt.F)
            atlas_faces(shirt, high, o.get('inner', ('atlas', 'shirt_white'))[1])
            parts.append(shirt)
            keep = [k for k in range(len(torso.F)) if k not in set(hole)]
            mats = torso.mat if not isinstance(torso.mat, str) else [torso.mat] * len(torso.F)
            torso.F = [torso.F[k] for k in keep]; torso.uv = [torso.uv[k] for k in keep]
            torso.mat = [mats[k] for k in keep]
            idx = []
            o = dict(o); o['_f_shirt'] = (lambda P: ftor(P) + .008)
        inner = o.get('inner', ('atlas', 'tee_cream'))
        # recess the inner area a little
        sel = set(i for f in [torso.F[k] for k in idx] for i in f)
        border = set(i for k, f in enumerate(torso.F) if k not in set(idx) for i in f)
        for i in sel - border:
            v = torso.V[i]; g = nrm(S.grad(ftor, v[None])[0]); torso.V[i] = v - g * .004
        lowi = [k for k in idx if torso.V[list(torso.F[k])][:, 2].mean() < .975]
        idx = [k for k in idx if k not in set(lowi)]
        if isinstance(inner, tuple): atlas_faces(torso, idx, inner[1])
        else: set_face_mats(torso, idx, inner)
        set_face_mats(torso, lowi, tm)            # review #9: trousers (not the top) show through the coat opening
        # facings along both edges (inner edge on the opening line, extending over the jacket)
        for s in (1, -1):
            if zv is None:
                pts = [p for p in edge_y[s] if p[2] < 1.44]
                fc = facing_strip(f'facing_{s}', ftor, A(pts), s, .024, .005, jm)
            else:
                zs1 = np.linspace(zv, 1.44, 14); zs0 = np.linspace(b['hem'] + .004, zv, 8)
                pts = [A((.2, s * max(open_width(z, wt, wb, zv), .004), z)) for z in np.r_[zs0, zs1[1:]]]
                pts = front_seed(ftor, A(pts), 'front')
                fc = facing_strip(f'facing_{s}', ftor, pts, s, .024, .005, jm)
            parts.append(fc)
    elif front == 'zip':
        zp = strip_on('zip', ftor, [A((.2, 0, b['hem'] + .01)), A((.2, 0, 1.2)), A((.2, 0, 1.44))], .011, 0, .004, 'char_atlas', n=18, seed='front')
        zp.set_uv_swatch('zip_metal'); parts.append(zp)
        for s in (1, -1):
            pl = strip_on('placket', ftor, [A((.2, s * .013, b['hem'] + .01)), A((.2, s * .013, 1.2)), A((.2, s * .013, 1.44))],
                          .016, 0, .003, jm, n=18, seed='front')
            parts.append(pl)
    elif front == 'smock':
        for s in (1, -1):
            pass
        z0 = o.get('placket_z0', b['hem'] + .01)
        pl = strip_on('placket', ftor, [A((.2, 0, z0)), A((.2, 0, (z0 + 1.4) / 2)), A((.2, 0, 1.40))], .034, 0, .003, jm, n=16 if z0 < 1 else 6, seed='front')
        parts.append(pl)
    # buttons
    for (y, z) in o.get('buttons', []):
        P = S.project(ftor, front_seed(ftor, A([[.2, y, z]]), 'front'), 6, .004)[0]; n = nrm(S.grad(ftor, P[None])[0])
        bt = disc('button', P, n, .0085, .003, 'char_atlas', K=8); bt.set_uv_swatch(o.get('button_sw', 'button_dark'))
        bt.bone = 'spine_02' if z > 1.12 else 'spine_01'; bt.tag = 'rigid'
        parts.append(bt)
    # ---- collar
    col = o.get('collar')
    if col:
        cp = collar('collar', torso, ftor, col.get('style', 'fall'), col.get('mat', jm), gap_deg=col.get('gap', 26),
                    h_stand=col.get('stand', .032), fall=col.get('fall', .045), tip=col.get('tip', .05),
                    lift=col.get('lift', 0.0), f_neck=None if o.get('inner_collar') else fh)
        # keep collar outside the jacket
        from body import neckline
        d = ftor(cp.V); out = (d < .002) & (cp.V[:, 2] < neckline(cp.V[:, 0]) - .012)
        push_out_pairs(cp, ftor, out, .002)
        mat_or_swatch(cp, col.get('mat', jm)); parts.append(cp)
    if o.get('inner_collar'):
        ic = o['inner_collar']
        cp = collar('shirt_collar', torso, ftor, 'fall', jm, gap_deg=ic.get('gap', 16), M=20, h_stand=ic.get('stand', .026),
                    fall=ic.get('fall', .028), tip=ic.get('tip', .03), lift=ic.get('lift', .006), f_neck=fh)
        from body import neckline
        d = ftor(cp.V); out = (d < .001) & (cp.V[:, 2] < neckline(cp.V[:, 0]) - .012)
        push_out_pairs(cp, ftor, out, .001)
        mat_or_swatch(cp, ic['mat']); parts.append(cp)
    # ---- lapels (blazer / coat)
    if o.get('lapels'):
        wt, wb, zv = o.get('open_w')
        zl = o['lapels'].get('z_bot', zv or 1.2)
        for s in (1, -1):
            def corners(u, v, s=s):
                # u across (inner->outer), v along (bottom->top)
                z = zl + (1.445 - zl) * v
                inner = max(open_width(z, wt, wb, zv) - .007, .002)
                outer = inner + .028 + .052 * math.sin(math.pi * min(v * 1.08, 1) * .9) * (1 - .5 * sstep(.9, 1, v))
                return A((.25, s * (inner + (outer - inner) * u), z))
            lp = panel(f'lapel_{s}', ftor, corners, 4, 9, .004, .004, jm, seed='front')
            parts.append(lp)
    # ---- pockets
    for pk in o.get('pockets', []):
        kind, y, z, w, h = pk
        c4 = [A((.25, y - w / 2, z - h / 2)), A((.25, y + w / 2, z - h / 2)), A((.25, y + w / 2, z + h / 2)), A((.25, y - w / 2, z + h / 2))]
        if kind in ('patch', 'flap'):
            parts.append(panel('pocket', ftor, c4, 3, 3, .0015, .0035, jm, seed='front'))
        if kind in ('flap', 'welt'):
            fh_ = .028 if kind == 'flap' else .012
            c4 = [A((.25, y - w / 2 - .004, z + h / 2 - fh_)), A((.25, y + w / 2 + .004, z + h / 2 - fh_)),
                  A((.25, y + w / 2 + .004, z + h / 2 + .004)), A((.25, y - w / 2 - .004, z + h / 2 + .004))]
            parts.append(panel('flap', ftor, c4, 3, 2, .005 if kind == 'flap' else .002, .004, jm, seed='front'))
    # ---- cuffs + hem band
    cuff = o.get('cuff', (jm, .022))
    for sp in sleeves:
        r = ring_of(sp, sp.rows - 1); ax_end = r.mean(0)
        prev = ring_of(sp, sp.rows - 3).mean(0); up = nrm(ax_end - prev)
        bd = band('cuff', r + up * -.012, ax_end, cuff[1], .0055, cuff[0], out_off=.002, up=up, K=5)
        mat_or_swatch(bd, cuff[0]); parts.append(bd)
    hem = o.get('hem_band', (jm, .016))
    if hem:
        r = ring_of(torso, 0); bd = band('hem', r + A((0, 0, .008)), r.mean(0) + A((0, 0, .01)), hem[1], .0055, hem[0], out_off=.0025, K=5)
        mat_or_swatch(bd, hem[0]); parts.append(bd)
    # ---- neck facing (review #8) under the collar
    # (the torso top is now closed at the neckline, so no separate neck facing strip is needed)
    # ---- weights: every layer on the jacket follows the jacket's own (nearest face interpolated) weights
    torso.hem = dict(pel=.6)
    if ghost is None: ghost = torso.copy()
    ghost.hem = torso.hem
    if sources is not None: sources['torso'] = ghost
    torso.follow_key = 'torso'
    for p in parts:
        if p.bone is None and p.name not in ('cuff', 'tcuff'): p.follow_key = 'torso'
    # ---- trousers
    for lp in legs_part + [pelvis_part]: lp.mat = tm; box_uv_world(lp)
    tc = o.get('trouser_cuff', (tm, .012))
    for lp in legs_part:
        r = ring_of(lp, lp.rows - 1)
        bd = band('tcuff', r + A((0, 0, .006)), r.mean(0), tc[1], .005, tc[0], out_off=.0015, K=5)
        mat_or_swatch(bd, tc[0]); parts.append(bd)
    return parts


# ---------------------------------------------------------------- headwear
def hat_fedora(h, f_head, crown_sw='hat_brown', band_sw='hat_band', crown_mat=None):
    """Review #7: lower crown (-1.5 cm and a bit more for the 1.12x head), tapered sides, a deep centre crease,
    two front pinches and a brim that snaps down at the front -> reads as a fedora, not a bowler."""
    c = A((-0.012, 0, 1.750))
    def fc(P):
        Q = P - c
        k = 1 - .13 * sstep(-.05, .07, Q[:, 2])                  # taper towards the top
        Qs = np.stack([Q[:, 0] / k, Q[:, 1] / k, Q[:, 2]], 1)
        d = S.rbox(Qs, (0, 0, 0), (.106, .092, .064), .03) * np.minimum(k, 1)
        # centre crease (front to back), deeper at the back
        d = S.smax(d, -S.capsule(P, c + A((-.085, 0, .083)), c + A((.06, 0, .072)), .024), .012)
        # front pinches
        for s in (1, -1):
            d = S.smax(d, -S.ellipsoid(P, c + A((.088, s * .068, .05)), (.03, .022, .04)), .012)
        d = S.smax(d, -(P[:, 2] - 1.71), .0)
        return d
    crown = sdf_solid('crown', fc, c + A((0, 0, .012)), 7, 'char_atlas', scale=(.108, .094, .07))
    if crown_mat: crown.mat = crown_mat; box_uv_world(crown)
    else: crown.set_uv_swatch(crown_sw)
    parts = [crown]
    # brim
    M = 48; ang = np.linspace(0, 2 * np.pi, M, endpoint=False)
    zb = 1.715
    P = []; O = []
    for a in ang:
        d = A((math.cos(a), math.sin(a), 0)); t = S.ray_hit(fc, (c * A((1, 1, 0)) + A((0, 0, zb + .006)))[None], d[None], .3)[0]
        P.append(A((c[0], c[1], zb)) + d * (t - .004)); O.append(d)
    P = A(P); O = A(O); U = np.tile([0, 0, 1.], (M, 1))
    profs = []
    for a in ang:
        side = abs(math.sin(a)); front = max(math.cos(a), 0); back = max(-math.cos(a), 0)
        wdt = .052 + .008 * front + .004 * back
        up = .018 * side ** 2 - .026 * front ** 2 + .006 * back ** 2     # front snap-brim down, back up
        pts = [(0, 0), (wdt * .5, up * .25), (wdt * .85, up * .7), (wdt, up + .002)]
        profs.append(thick_profile(smooth_path([(x, 0, y) for x, y in pts], 6)[:, [0, 2]], .0045))
    brim = ring_loft('brim', P, O, U, A(profs), 'char_atlas', closed=True)
    brim.set_uv_swatch(band_sw); fix_out(brim, P.mean(0) + A((0, 0, -.05))); parts.append(brim)
    # band
    P2 = []
    for a in ang:
        d = A((math.cos(a), math.sin(a), 0)); t = S.ray_hit(fc, (c * A((1, 1, 0)) + A((0, 0, zb + .014)))[None], d[None], .3)[0]
        P2.append(A((c[0], c[1], zb + .014)) + d * t)
    bd = band('hatband', P2, A((c[0], c[1], zb + .014)), .010, .002, 'char_atlas', out_off=.0008, K=6)
    bd.set_uv_swatch(band_sw); parts.append(bd)
    for p in parts: p.bone = 'head'; p.tag = 'rigid'
    return parts


SCARF_LINE = [(0, 40), (30, 34), (60, 20), (80, 12), (100, 10), (125, -8), (150, -22), (180, -28)]


def headscarf(h, f_head, sw='scarf_red'):
    cp = cap('scarf', f_head, line=SCARF_LINE, thick=((0, .016), (180, .018)), top_extra=.006, edge=.004, rows=11, cols=44)
    cp.set_uv_swatch(sw)
    cp.tag = 'headgear'
    parts = [cp]
    # rolled border along the edge
    r = cp.V[:44]
    ctr = r.mean(0)
    bd = band('scarf_edge', r, ctr, .006, .0045, 'char_atlas', out_off=.002, up=nrm(A((0.25, 0, 1))), K=4)
    bd.set_uv_swatch(sw); bd.tag = 'headgear'; parts.append(bd)
    # knot at the back of the neck + tails
    from hair import sph_dir
    kd = sph_dir(math.pi, math.radians(-20)); t = S.ray_hit(f_head, CH[None], kd[None], .25)[0]
    kp = CH + kd * (t + .02)
    kn = sdf_solid('knot', lambda P: S.ellipsoid(P, kp, (.022, .03, .022)) + .002 * np.sin(P[:, 1] * 200), kp, 4, 'char_atlas',
                   scale=(.022, .03, .022))
    kn.set_uv_swatch(sw); kn.tag = 'headgear'; parts.append(kn)
    for s in (1, -1):
        pts = [kp + A((-.005, s * .008, -.005)), kp + A((-.025, s * .03, -.05)), kp + A((-.03, s * .045, -.11))]
        P = smooth_path(pts, 7)
        secs = A([[(0, -w / 2), (0, w / 2), (.005, w / 2), (.005, -w / 2)] for w in np.linspace(.04, .034, 7)])
        tl = loft('tail', P, secs, n0=(-1, 0, 0), mat='char_atlas', cap1='fan')
        tl.set_uv_swatch(sw); tl.tag = 'hair'; parts.append(tl)
    for p in parts:
        if p.tag == 'headgear': p.bone = 'head'
    return parts


# ---------------------------------------------------------------- chest items
def camera_rig(ftor, strap_sw='strap_black'):
    # review #23: pulled in (lens front ~7 cm off the chest), tilted 10 deg down
    zc = 1.215
    P0 = S.project(ftor, A([[.25, -.01, zc]]), 6, 0)[0]
    c = P0 + A((.032, 0, 0))
    parts = []
    body = sdf_solid('cam', lambda P: S.rbox(P, c, (.022, .062, .04), .01), c, 4, 'char_atlas', scale=(.022, .062, .04))
    body.set_uv_swatch('camera_black'); parts.append(body)
    top = sdf_solid('camtop', lambda P: S.rbox(P, c + A((0, 0, .04)), (.026, .055, .008), .005), c + A((0, 0, .04)), 3, 'char_atlas')
    top.set_uv_swatch('camera_chrome'); parts.append(top)
    lc = c + A((.018, -.012, -.002))
    lens = sdf_solid('lens', lambda P: S.roundcone(P, lc, lc + A((.03, 0, 0)), .026, .024), lc + A((.016, 0, 0)), 4, 'char_atlas',
                     scale=(.022, .026, .026))
    lens.set_uv_swatch('camera_black'); parts.append(lens)
    gl = disc('glass', lc + A((.053, 0, 0)), (1, 0, 0), .018, .002, 'char_atlas', K=10); gl.set_uv_swatch('glass_dark'); parts.append(gl)
    rg = band('lensring', [lc + A((.036, .0252 * math.cos(a), .0252 * math.sin(a))) for a in np.linspace(0, 2 * np.pi, 14, endpoint=False)],
              lc + A((.036, 0, 0)), .004, .0015, 'char_atlas', up=(1, 0, 0), K=4)
    rg.set_uv_swatch('camera_chrome'); parts.append(rg)
    th = math.radians(10); Ry = A([[math.cos(th), 0, math.sin(th)], [0, 1, 0], [-math.sin(th), 0, math.cos(th)]])
    for p in parts:
        p.V = (p.V - c) @ Ry.T + c
        p.bone = 'spine_03'; p.tag = 'rigid'
    for s in (1, -1):
        pts = [c + A((-.01, s * .058, .03)), A((.14, s * .075, 1.33)), A((.08, s * .095, 1.44)), A((-.02, s * .08, 1.475)),
               A((-.09, s * .04, 1.45)), A((-.1, 0, 1.44))]
        st = strip_on('strap', ftor, pts, .022, .006, .0025, 'char_atlas', n=18, cap=False)
        st.set_uv_swatch(strap_sw); parts.append(st)
    return parts


def tie(ftor, sw='tie_burgundy', shirt_off=.008):
    """Review #1: the tie lies on the shirt layer (8 mm under the blazer surface) + 4 mm, so it is only seen in
    the V and tucks under the closed blazer. It follows the blazer weights (follow_key set in build)."""
    fs = lambda P: ftor(P) + shirt_off
    zs = np.linspace(1.43, 1.135, 12)
    pts = [A((.2, 0, z)) for z in zs]
    w = np.linspace(.036, .066, 12)
    t = strip_on('tie', fs, pts, w, .004, .003, 'char_atlas', n=12)
    t.set_uv_swatch(sw)
    tip = S.project(fs, A([[.2, 0, 1.10]]), 6, .0055)[0]
    t.V[-1] = tip                                  # pointed end (cap fan centre)
    P = S.project(fs, A([[.2, 0, 1.435]]), 6, .013)[0]
    kn = sdf_solid('knot', lambda Q: S.rbox(Q, P, (.012, .019, .016), .008), P, 3, 'char_atlas')
    kn.set_uv_swatch(sw)
    for q in (t, kn): q.follow_key = 'torso'
    return [t, kn]


def apron(ftor, b, mat='fabric_cotton__F2E6CF', pocket=True):
    slab = lambda P: S.rbox(P, (.035, 0, .72), (.085, .25, .3), .07)   # wide enough for the skirt corners
    f = lambda P: np.minimum(ftor(P), slab(P))
    zt, zw, zb = 1.31, 1.04, .59          # review #9: skirt hem lifted 3 cm
    def bib_w(z):
        if z > zw: return .085 + (.15 - .085) * (1 - sstep(zw, zt, z)) ** 1.5
        return .15 + .06 * sstep(zw, zb, z)
    def corners(u, v):
        z = zb + (zt - zb) * v
        if z > zw: w = .085 + (.15 - .085) * (1 - sstep(zw, zt, z)) ** 1.5
        else: w = .15 + .06 * sstep(zw, zb, z)
        return A((.3, (u - .5) * 2 * w, z))
    # seed='front': rays from inside towards +X, so the skirt's bottom row can't snap up onto the smock hem
    ap = panel('apron', f, corners, 7, 14, .012, .004, mat, seed='front')   # 12 mm off the smock (clearance when twisting)
    ap.hem = dict(pel=.7, even=True)       # review #9: apron skirt 0.7 pelvis / 0.15 + 0.15 thighs
    ap.bib = (zt, bib_w)
    parts = [ap]
    if pocket:
        c4 = [A((.3, -.1, .80)), A((.3, .1, .80)), A((.3, .1, .92)), A((.3, -.1, .92))]
        pk = panel('apron_pocket', lambda P: f(P) - .0165, c4, 4, 3, .0005, .004, mat)
        pk.hem = ap.hem
        parts.append(pk)
    # neck strap + waist ties
    for s in (1, -1):
        # review #2: the strap starts 3 cm down behind the bib top (sewn on behind it), so it never floats
        pts = [A((.15, s * .083, zt - .03)), A((.15, s * .083, zt)), A((.09, s * .085, 1.43)), A((.0, s * .075, 1.48)),
               A((-.07, s * .04, 1.46)), A((-.08, 0, 1.45))]
        parts.append(strip_on('neckstrap', ftor, pts, .022, .0045, .003, mat, n=13, cap=False))
    ring_pts = []
    for a in np.linspace(0, 2 * np.pi, 36, endpoint=False):
        d = A((math.cos(a), math.sin(a), 0)); t = S.ray_hit(ftor, A([[0, 0, zw]]), d[None], .3)[0]
        ring_pts.append(A((0, 0, zw)) + d * (t + .0025))       # review #19: on the smock (+3 mm)
    parts.append(band('waistband', ring_pts, A((0, 0, zw)), .012, .0028, mat, out_off=.0005, K=4))
    bc = S.project(ftor, A([[-.3, 0, zw]]), 6, .012)[0]
    for s in (1, -1):
        lp = sdf_solid('bow', lambda P, s=s: S.ellipsoid(P, bc + A((-.005, s * .028, .006)), (.008, .03, .016)), bc + A((-.005, s * .028, .006)), 3, mat,
                       scale=(.008, .03, .016))
        parts.append(lp)
        tl = strip_on('bowtail', lambda P: ftor(P) - .014, [bc + A((0, s * .01, 0)), bc + A((-.01, s * .03, -.07)), bc + A((-.01, s * .036, -.15))],
                      .02, .0, .003, mat, n=8)
        parts.append(tl)
    for p in parts:
        box_uv_world(p); p.follow_key = 'torso'
    return parts
