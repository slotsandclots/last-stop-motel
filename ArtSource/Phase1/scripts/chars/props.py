"""Carried bags (rigid on prop_r) + small accessories (glasses, earrings, hat, headscarf, camera, tie, apron)."""
import numpy as np, math
from ckit import *
from clothes import *
from head import CH, eye_center, eye_frame

GRIP = A((0.02, -0.478, 0.872))      # centre of the right fist's handle bar (handle axis = X)


def cube_sphere(n):
    """Unit cube-sphere directions with shared verts. Returns V (dirs), F quads."""
    verts = {}; V = []; F = []
    def vid(p):
        k = tuple(np.round(p, 6))
        if k not in verts: verts[k] = len(V); V.append(p)
        return verts[k]
    g = np.linspace(-1, 1, n + 1)
    for ax in range(3):
        for sgn in (1, -1):
            for i in range(n):
                for j in range(n):
                    q = []
                    for (a, b) in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)):
                        p = np.zeros(3); p[ax] = sgn; p[(ax + 1) % 3] = g[a]; p[(ax + 2) % 3] = g[b]
                        q.append(vid(p))
                    F.append(tuple(q) if sgn > 0 else tuple(q[::-1]))
    V = A(V)
    return V, F


def sdf_solid(name, f, c, n=6, mat='leather', tmax=.5, scale=(1, 1, 1), **kw):
    """Closed mesh by projecting a cube-sphere (dirs stretched by scale) from c onto SDF f."""
    V, F = cube_sphere(n)
    D = nrm(np.tan(V * math.pi / 4 * .999) * A(scale))   # tan warp -> more even spacing
    O = np.tile(A(c), (len(D), 1))
    t = S.ray_hit(f, O, D, tmax, 120)
    p = Part(name, O + D * t[:, None], F, None, mat, **kw)
    fix_out(p, A(c))
    box_uv_world(p)
    return p


def handle_loop(name, a, b, drop, r, mat, n=12, K=7, flat=1.0, **kw):
    """Arched handle from a to b passing through the grip region (drop = height of the arch above a/b)."""
    a, b = A(a), A(b)
    pts = []
    for t in np.linspace(0, 1, n):
        p = a + (b - a) * t; p = p + A((0, 0, drop * math.sin(math.pi * t) ** .7))
        pts.append(p)
    p = loft(name, A(pts), A([ring(K, r * flat, r, 2.2)] * n), n0=(0, 0, 1), mat=mat, **kw)
    box_uv_world(p)
    return p


def grip_handle(name, top_z, half_len, r, mat, legs=True, **kw):
    """Handle bar through the fist, along X, with two legs down to top_z."""
    g = GRIP
    pts = [g + A((-half_len, 0, top_z - g[2])), g + A((-half_len, 0, -.02)), g + A((-half_len * .7, 0, 0)),
           g + A((half_len * .7, 0, 0)), g + A((half_len, 0, -.02)), g + A((half_len, 0, top_z - g[2]))]
    P = smooth_path(pts, 14)
    p = loft(name, P, A([ring(8, r, r * 1.05, 2.2)] * len(P)), n0=(0, 1, 0), mat=mat, **kw)
    box_uv_world(p)
    return p


def rigid(parts, bone='prop_r'):
    for p in parts: p.bone = bone; p.tag = 'rigid'
    return parts


# ---------------------------------------------------------------- bags
def bag_suitcase(mat_body='leather__904D30'):
    """Sam: classic brown suitcase with tan corners and brass latches."""
    hx, hy, hz = .30, .09, .235
    c = GRIP + A((0, 0, -.06 - hz))
    f = lambda P: S.rbox(P, c, (hx, hy, hz), .03)
    body = sdf_solid('case', f, c, 7, mat_body, scale=(hx, hy, hz))
    parts = [body]
    # piping seam around the middle (y=0 plane) -> a band
    ring_pts = []
    for a in np.linspace(0, 2 * np.pi, 28, endpoint=False):
        d = A((math.cos(a), 0, math.sin(a)))
        t = S.ray_hit(f, c[None], d[None], .5)[0]; ring_pts.append(c + d * t)
    seam = band('seam', ring_pts, c, .004, .003, 'char_atlas', up=(0, 1, 0), K=4)
    seam.set_uv_swatch('case_corner'); parts.append(seam)
    for sx in (-1, 1):
        for sz in (-1, 1):
            cc = c + A((sx * (hx - .03), 0, sz * (hz - .03)))
            fc_ = lambda P, cc=cc: S.smax(S.rbox(P, cc, (.045, hy + .004, .045), .03), f(P) - .004, .0)
            q = sdf_solid('corner', lambda P, cc=cc: S.rbox(P, cc + A((sx * .012, 0, sz * .012)), (.04, hy + .005, .04), .028),
                          cc + A((sx * .012, 0, sz * .012)), 2, 'char_atlas', scale=(1, 2, 1))
            q.set_uv_swatch('case_corner'); parts.append(q)
    for sx in (-1, 1):
        lt = sdf_solid('latch', lambda P, sx=sx: S.rbox(P, c + A((sx * .15, 0, hz)), (.018, .02, .008), .004),
                       c + A((sx * .15, 0, hz)), 2, 'char_atlas')
        lt.set_uv_swatch('brass'); parts.append(lt)
    h = grip_handle('handle', c[2] + hz - .005, .055, .011, 'char_atlas'); h.set_uv_swatch('strap_brown'); parts.append(h)
    return rigid(parts)


def bag_duffel(mat_body='fabric_cotton__E3B47B'):
    """June: soft canvas duffel (cylinder along X) with leather straps and end panels."""
    L, R = .27, .145
    c = GRIP + A((0, 0, -.2 - R))
    def f(P):
        Q = P - c
        d = S.capsule(P, c + A((-L + R * .6, 0, 0)), c + A((L - R * .6, 0, 0)), R)
        d = S.smax(d, np.abs(Q[:, 0]) - L, .04)
        d = S.smax(d, -Q[:, 2] - R * .82, .04)                       # flattened, slumped bottom
        d = d + .006 * np.sin(Q[:, 0] * 30) * sstep(-.05, .1, Q[:, 2])  # soft folds on top
        return d
    body = sdf_solid('duffel', f, c, 8, mat_body, scale=(L, R, R))
    parts = [body]
    for sx in (-1, 1):   # end panels (leather)
        e = strip_on('end', f, [c + A((sx * L, -R, -R * .6)), c + A((sx * L, 0, R)), c + A((sx * L, R, -R * .6))], .05, .0, .003, 'char_atlas', n=12)
        e.set_uv_swatch('strap_brown'); parts.append(e)
    for sx in (-1, 1):   # straps wrapping the bag, up to the handle
        pts = [c + A((sx * .1, -R * 1.2, -R * .9)), c + A((sx * .1, -R * 1.3, 0)), c + A((sx * .1, -R * .8, R * .9)),
               c + A((sx * .1, 0, R * 1.1)), c + A((sx * .1, R * .8, R * .9)), c + A((sx * .1, R * 1.3, 0)),
               c + A((sx * .1, R * 1.2, -R * .9))]
        s_ = strip_on('strap', f, pts, .03, .0005, .003, 'char_atlas', n=20); s_.set_uv_swatch('strap_brown'); parts.append(s_)
    zp = strip_on('zip', f, [c + A((-L * .8, 0, R)), c + A((L * .8, 0, R))], .012, .0, .002, 'char_atlas', n=10)
    zp.set_uv_swatch('zip_metal'); parts.append(zp)
    for sx in (-1, 1):
        g = GRIP
        pts = [c + A((sx * .1, -.03, R * .95)), g + A((sx * .06, -.012, -.06)), g + A((sx * .03, 0, -.004)), g + A((0, 0, 0))]
        pts = [c + A((sx * .1, -.035 * 0, R * .92)), g + A((sx * .075, 0, -.08)), g + A((sx * .035, 0, -.002)), g + A((0, 0, .004))]
        P = smooth_path(pts, 9)
        hl = loft('hdl', P, A([ring(6, .006, .014, 2.4)] * len(P)), n0=(0, 1, 0), mat='char_atlas')
        hl.set_uv_swatch('strap_brown'); parts.append(hl)
    return rigid(parts)


def bag_toolcase(mat_body='plastic_char__D9A12B'):
    """Ben: hard-shell tool case with black bumpers, latches and a chunky handle."""
    hx, hy, hz = .25, .085, .21
    c = GRIP + A((0, 0, -.075 - hz))
    f = lambda P: S.rbox(P, c, (hx, hy, hz), .025)
    parts = [sdf_solid('case', f, c, 7, mat_body, scale=(hx, hy, hz))]
    for sz in (-1, 1):  # black bumper bands top/bottom
        q = sdf_solid('bump', lambda P, sz=sz: S.rbox(P, c + A((0, 0, sz * (hz - .02))), (hx + .006, hy + .006, .028), .02),
                      c + A((0, 0, sz * (hz - .02))), 4, 'char_atlas', scale=(hx, hy, .03))
        q.set_uv_swatch('case_black'); parts.append(q)
    for sx in (-1, 1):
        lt = sdf_solid('latch', lambda P, sx=sx: S.rbox(P, c + A((sx * .13, -hy - .004, hz - .05)), (.022, .008, .03), .006),
                       c + A((sx * .13, -hy - .004, hz - .05)), 2, 'char_atlas')
        lt.set_uv_swatch('case_black'); parts.append(lt)
        lt = sdf_solid('latch2', lambda P, sx=sx: S.rbox(P, c + A((sx * .13, hy + .004, hz - .05)), (.022, .008, .03), .006),
                       c + A((sx * .13, hy + .004, hz - .05)), 2, 'char_atlas')
        lt.set_uv_swatch('case_black'); parts.append(lt)
    h = grip_handle('handle', c[2] + hz + .002, .065, .013, 'char_atlas'); h.set_uv_swatch('case_black'); parts.append(h)
    return rigid(parts)


def bag_weekender(mat_body='fabric_twill__3F5A4A'):
    """Maya: soft weekender (rounded box with slumped sides) + leather handles and base."""
    hx, hy, hz = .25, .11, .16
    c = GRIP + A((0, 0, -.19 - hz))
    def f(P):
        Q = P - c
        k = 1 - .25 * sstep(-hz, hz, Q[:, 2])
        d = S.rbox(c + np.stack([Q[:, 0], Q[:, 1] / k, Q[:, 2]], 1), c, (hx, hy, hz), .06) * .85
        return d + .004 * np.sin(Q[:, 0] * 40 + Q[:, 2] * 20) * sstep(0, hz, Q[:, 2])
    parts = [sdf_solid('bag', f, c, 7, mat_body, scale=(hx, hy, hz))]
    base = sdf_solid('base', lambda P: S.rbox(P, c + A((0, 0, -hz + .03)), (hx + .004, hy + .004, .035), .03),
                     c + A((0, 0, -hz + .03)), 4, 'char_atlas', scale=(hx, hy, .04))
    base.set_uv_swatch('leather_cognac'); parts.append(base)
    zp = strip_on('zip', f, [c + A((-hx * .85, 0, hz)), c + A((hx * .85, 0, hz))], .014, 0, .002, 'char_atlas', n=10)
    zp.set_uv_swatch('zip_metal'); parts.append(zp)
    for sy in (-1, 1):
        a = c + A((-.11, sy * hy * .72, hz - .01)); b_ = c + A((.11, sy * hy * .72, hz - .01))
        pts = [a, GRIP + A((-.05, sy * .006, -.03)), GRIP + A((0, sy * .006, .004)), GRIP + A((.05, sy * .006, -.03)), b_]
        P = smooth_path(pts, 12)
        hl = loft('hdl', P, A([ring(6, .005, .012, 2.4)] * len(P)), n0=(0, 1, 0), mat='char_atlas')
        hl.set_uv_swatch('leather_cognac'); parts.append(hl)
    return rigid(parts)


def bag_tote(mat_body='leather__8A5A3C'):
    """Ria: leather tote (tapered), two handles gathered in the hand."""
    hx, hy, hz = .2, .075, .18
    c = GRIP + A((0, 0, -.22 - hz))
    def f(P):
        Q = P - c
        w = hx * (1 + .18 * (Q[:, 2] / hz))
        d = S.rbox(np.stack([Q[:, 0] * hx / np.maximum(w, 1e-3), Q[:, 1], Q[:, 2]], 1) + c, c, (hx, hy, hz), .03)
        return d
    parts = [sdf_solid('tote', f, c, 7, mat_body, scale=(hx, hy, hz))]
    for sy in (-1, 1):
        a = c + A((-.1, sy * hy * .9, hz - .005)); b_ = c + A((.1, sy * hy * .9, hz - .005))
        pts = [a, GRIP + A((-.06, sy * .005, -.07)), GRIP + A((0, sy * .005, .004)), GRIP + A((.06, sy * .005, -.07)), b_]
        P = smooth_path(pts, 12)
        hl = loft('hdl', P, A([ring(6, .004, .011, 2.4)] * len(P)), n0=(0, 1, 0), mat=mat_body)
        box_uv_world(hl); parts.append(hl)
    for sx in (-1, 1):
        for sy in (-1, 1):
            st = disc('rivet', c + A((sx * .1 * 1.15, sy * (hy + .001), hz - .03)), (0, sy, 0), .006, .002, 'char_atlas', K=6)
            st.set_uv_swatch('gold'); parts.append(st)
    return rigid(parts)


def bag_camera(mat_body='fabric_twill__2E3034'):
    """Cal: padded camera case with a front pocket and a webbing handle."""
    hx, hy, hz = .19, .11, .15
    c = GRIP + A((0, 0, -.17 - hz))
    f = lambda P: S.rbox(P, c, (hx, hy, hz), .045)
    parts = [sdf_solid('case', f, c, 7, mat_body, scale=(hx, hy, hz))]
    pk = sdf_solid('pocket', lambda P: S.rbox(P, c + A((0, -hy, -.03)), (.13, .03, .085), .025), c + A((0, -hy, -.03)), 4,
                   mat_body, scale=(.13, .03, .085))
    parts.append(pk)
    lid = strip_on('lidzip', f, [c + A((-hx, -hy * .6, hz)), c + A((0, -hy * .65, hz)), c + A((hx, -hy * .6, hz))], .01, 0, .002, 'char_atlas', n=8)
    lid.set_uv_swatch('zip_metal'); parts.append(lid)
    for sx in (-1, 1):
        a = c + A((sx * .12, 0, hz - .005))
        pts = [a, GRIP + A((sx * .07, 0, -.09)), GRIP + A((sx * .035, 0, -.004)), GRIP + A((0, 0, .004))]
        P = smooth_path(pts, 9)
        hl = loft('hdl', P, A([ring(6, .005, .016, 2.6)] * len(P)), n0=(0, 1, 0), mat='char_atlas')
        hl.set_uv_swatch('strap_black'); parts.append(hl)
    lab = sdf_solid('label', lambda P: S.rbox(P, c + A((0, -hy - .03, .0)), (.04, .004, .015), .003), c + A((0, -hy - .03, 0)), 2, 'char_atlas')
    lab.set_uv_swatch('label_cream'); parts.append(lab)
    return rigid(parts)


def caddy():
    """Dot: blue cleaning caddy (tub + centre handle) with a spray bottle (cream, red trigger) and a cloth."""
    hx, hy, hz = .19, .12, .075
    c = GRIP + A((0, 0, -.25 - hz))
    def f(P):
        Q = P - c
        kx = 1 + .06 * Q[:, 2] / hz; ky = 1 + .08 * Q[:, 2] / hz
        outer = S.rbox(c + np.stack([Q[:, 0] / kx, Q[:, 1] / ky, Q[:, 2]], 1), c, (hx, hy, hz), .02) * .95
        inner = S.rbox(P, c + A((0, 0, .03)), (hx - .012, hy - .012, hz), .012)
        return S.smax(outer, -inner, .004)
    tub = sdf_solid('tub', f, c + A((0, 0, -.02)), 7, 'char_atlas', scale=(hx, hy, hz))
    tub.set_uv_swatch('caddy_blue')
    parts = [tub]
    # centre divider + handle arch
    g = GRIP
    def fh(P):
        d = S.rbox(P, c + A((0, 0, .06)), (hx - .01, .008, .07), .006)
        hole = S.rbox(P, g + A((0, 0, -.025)), (.065, .03, .022), .015)
        top = S.rbox(P, g + A((0, 0, .0)), (.085, .011, .018), .01)
        return S.smax(S.smin(d, top, .01), -hole, .004)
    hd = sdf_solid('divider', fh, c + A((0, 0, .1)), 5, 'char_atlas', scale=(hx, .02, .12)); hd.set_uv_swatch('caddy_blue')
    parts.append(hd)
    # spray bottle in the +y compartment
    bc = c + A((.07, .055, .05))
    def fb(P):
        d = S.roundcone(P, bc + A((0, 0, -.06)), bc + A((0, 0, .1)), .032, .028)
        d = S.smin(d, S.roundcone(P, bc + A((0, 0, .1)), bc + A((0, 0, .14)), .016, .013), .012)
        return d
    bt = sdf_solid('bottle', fb, bc + A((0, 0, .04)), 5, 'char_atlas', scale=(.03, .03, .1)); bt.set_uv_swatch('bottle_cream')
    parts.append(bt)
    def ft(P):
        d = S.rbox(P, bc + A((.01, 0, .165)), (.03, .013, .018), .008)
        d = S.smin(d, S.capsule(P, bc + A((.03, 0, .16)), bc + A((.035, 0, .12)), .007), .006)
        return d
    tr = sdf_solid('trigger', ft, bc + A((.012, 0, .16)), 4, 'char_atlas', scale=(.03, .013, .03)); tr.set_uv_swatch('trigger_red')
    parts.append(tr)
    # folded cloth + brush in the -y compartment
    cl = sdf_solid('cloth', lambda P: S.rbox(P, c + A((-.06, -.06, .06)), (.07, .045, .03), .02) + .002 * np.sin(P[:, 0] * 90),
                   c + A((-.06, -.06, .06)), 4, 'char_atlas', scale=(.07, .045, .03)); cl.set_uv_swatch('tee_mustard')
    parts.append(cl)
    br = sdf_solid('brush', lambda P: S.roundcone(P, c + A((.08, -.06, .02)), c + A((.1, -.07, .15)), .018, .012),
                   c + A((.09, -.065, .08)), 4, 'char_atlas', scale=(.02, .02, .07)); br.set_uv_swatch('trigger_red')
    parts.append(br)
    return rigid(parts)


# ---------------------------------------------------------------- accessories (rigid on head / spine)
def glasses(h, sw='frame_dark', shape='round', w=.025, hgt=.0175, r=.0017):
    parts = []
    rims = []
    for s in (1, -1):
        e = eye_center(h, s); F, L, Z = eye_frame(h, s)
        c = e + A((h['eye_r'] + .0125, 0, -.002))
        pts = []
        n = 18
        for k in range(n):
            a = 2 * np.pi * k / n
            ca, sa = math.cos(a), math.sin(a)
            ex = 2.6 if shape == 'square' else 2.1
            yy = w * np.sign(ca) * abs(ca) ** (2 / ex); zz = hgt * np.sign(sa) * abs(sa) ** (2 / ex)
            if sa > 0: zz *= 1.0
            else: zz *= .92
            x = -abs(yy) * .12 * (1 if s * yy > 0 else .4)
            pts.append(c + A((x, s * yy, zz)))
        P = A(pts)
        T, O, U = closed_frames(P, up=(1, 0, 0))
        rim = ring_loft('rim', P, O, U, ring(5, r * .8, r * 1.15, 2.4), 'char_atlas', closed=True)
        rims.append((c, P)); parts.append(rim)
    # bridge
    cl, Pl = rims[0]; cr, Pr = rims[1]
    a = cl + A((-.001, -w * .92, hgt * .35)); b = cr + A((-.001, w * .92, hgt * .35))
    mid = (a + b) / 2 + A((.002, 0, .004))
    br = loft('bridge', smooth_path([a, mid, b], 6), A([ring(5, r * .9, r * .9)] * 6), n0=(1, 0, 0), mat='char_atlas')
    parts.append(br)
    # temples
    for s, (c, P) in zip((1, -1), rims):
        a = c + A((-.003, s * w * 1.02, hgt * .55))
        ear_top = A((-0.006, s * (0.0745 * h['cw'] + .002), 1.655))
        pts = [a, a + A((-.012, s * .006, 0)), A((0.03, s * (0.072 * h['cw'] + .004), 1.664)), ear_top, ear_top + A((-.012, -s * .002, -.012))]
        P = smooth_path(pts, 9)
        tp = loft('temple', P, A([ring(5, r * .8, r * 1.1)] * len(P)), n0=(0, 0, 1), mat='char_atlas')
        parts.append(tp)
    for p in parts: p.set_uv_swatch(sw); p.bone = 'head'; p.tag = 'rigid'
    return parts


def earrings(h, style='hoop', sw='gold'):
    parts = []
    for s in (1, -1):
        c = A((-0.004, s * (0.0765 * h['cw'] + .003), 1.597))
        if style == 'hoop':
            n = 12; P = [c + A((.006 * math.sin(2 * np.pi * k / n), 0, -.008 + .008 * math.cos(2 * np.pi * k / n))) for k in range(n)]
            P = A(P); T, O, U = closed_frames(P, up=(0, 1, 0))
            p = ring_loft('hoop', P, O, U, ring(4, .0011, .0011), 'char_atlas', closed=True)
        else:
            p = uvsphere('stud', c + A((0, s * .001, -.002)), (.003, .003, .003), 4, 6, 'char_atlas')
            q = uvsphere('drop', c + A((0, s * .002, -.011)), (.0035, .003, .005), 4, 6, 'char_atlas')
            p = join_parts('ear_drop', [p, q])
        p.set_uv_swatch(sw); p.bone = 'head'; p.tag = 'rigid'
        parts.append(p)
    return parts
