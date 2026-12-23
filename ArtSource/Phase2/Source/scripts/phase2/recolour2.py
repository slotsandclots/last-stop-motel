"""Phase 2 recolour rules (geometry + texture classification per UV island). Each returns (texture, faces_to_delete|None).
Coordinates are MPFB build space: x = character's left, -y = front, z up (metres)."""
import numpy as np
import texkit as T
from PIL import Image
DEBUG = '/home/claude/art/phase2/build/debug'
import os; os.makedirs(DEBUG, exist_ok=True)


def _debug(name, a, masks):
    im = (np.clip(a[..., :3], 0, 1) * 255).astype(np.uint8).copy()
    cols = [(255, 0, 0), (0, 255, 0), (0, 0, 255), (255, 255, 0), (255, 0, 255), (0, 255, 255)]
    for k, (L, m) in enumerate(sorted(masks.items())):
        c = np.array(cols[k % 6]); sel = m > .5
        im[sel] = (im[sel] * .5 + c * .5).astype(np.uint8)
    Image.fromarray(im).resize((768, 768)).save(f'{DEBUG}/dbg_{name}.png')


def face_geo(obj):
    me = obj.data
    co = np.array([v.co[:] for v in me.vertices])
    cen = np.array([co[list(p.vertices)].mean(0) for p in me.polygons])
    nrm = np.array([p.normal[:] for p in me.polygons])
    return cen, nrm, co


def bone_z(obj, name):
    arm = obj.parent
    return arm.data.bones[name].head_local.z if arm and name in arm.data.bones else None


def vote(obj, lab, isl=None):
    isl = T.islands(obj) if isl is None else isl
    lab = lab.copy()
    for i in np.unique(isl):
        m = isl == i; vals, cnt = np.unique(lab[m], return_counts=True); lab[m] = vals[np.argmax(cnt)]
    return lab


def tex_cls(obj, a):
    polys = T.face_uv_data(obj); cols = T.sample_faces(polys, a)
    h, s, v = T.hsv(cols)
    return polys, cols, h, s, v


def masks(polys, lab, size, pad=6):
    return T.raster_masks(polys, lab, size, pad=pad)


# ---------------------------------------------------------------- Maya
def maya_outfit(obj, a, c):
    """female_casualsuit01 under the sweater: keep the jeans (354455), drop the tee (fully covered by the sweater)."""
    polys = T.face_uv_data(obj)
    lab = np.array([1 if (np.mean(uv, 0)[1] < .58 and np.mean(uv, 0)[0] < .72) else 0 for uv in polys])
    lab = vote(obj, lab)
    M = masks(polys, lab, a.shape[0]); _debug('maya_outfit', a, M)
    a = T.recolor(a, M[1], '354455', detail=.6, lowfreq=.6, lf_radius=24, maxr=1.3)
    return a, lab == 0


def maya_sweater(obj, a, c):
    m = np.ones(a.shape[:2], np.float32)
    return T.recolor(a, m, 'BE7634', detail=.9, gain=.9, maxr=1.8), None


def maya_shoes(obj, a, c):
    polys = T.face_uv_data(obj)
    kill = np.array([np.mean(uv, 0)[0] > .75 and np.mean(uv, 0)[1] < .17 for uv in polys])
    h, s, v = T.hsv(a)
    green = T.blur(((h > 80) & (h < 160) & (s > .35)).astype(np.float32), 1.5)
    a = T.recolor(a, np.clip(1 - green, 0, 1) * (a[..., 3] > .1), 'E6D9BF', detail=1.0, maxr=1.3)
    a = T.recolor(a, green, '9DAA8A', detail=.8)
    return a, kill


# ---------------------------------------------------------------- Ria
def ria_outfit(obj, a, c):
    """toigo female double-breasted suit: long coat 84628A, trousers 2E3848, shirt -> mustard tee D2A33C, accents gold."""
    polys, cols, h, s, v = tex_cls(obj, a)
    cen, nrm, co = face_geo(obj)
    isl = T.islands(obj)
    lab = np.zeros(len(polys), int)                      # 0 coat
    lab[(s < .12) & (v > .8)] = 1                        # 1 shirt (white)
    lab[(s > .3) & ((h < 30) | (h > 300))] = 2           # 2 burgundy accents (pocket square / buttons)
    lab = vote(obj, lab, isl)
    for i in np.unique(isl):                             # 3 trousers: grey islands that reach the ankles
        m = isl == i
        if lab[m][0] == 0 and co[np.unique(np.concatenate([list(obj.data.polygons[j].vertices) for j in np.nonzero(m)[0]]))][:, 2].min() < .3:
            lab[m] = 3
    M = masks(polys, lab, a.shape[0]); _debug('ria_outfit', a, M)
    if 0 in M: a = T.recolor(a, M[0], '84628A', detail=.8, lowfreq=.3, maxr=1.6)
    if 1 in M: a = T.recolor(a, M[1], 'D2A33C', detail=.4, lowfreq=.5)
    if 2 in M: a = T.recolor(a, M[2], 'C9A24A', detail=.4)
    if 3 in M: a = T.recolor(a, M[3], '2E3848', detail=.7, lowfreq=.3, maxr=1.5)
    return a, None


def ria_shoes(obj, a, c):
    m = (a[..., 3] > .05).astype(np.float32)
    h, s, v = T.hsv(a)
    insole = T.blur(((s > .3) & (h > 10) & (h < 50)).astype(np.float32), 2)
    a = T.recolor(a, m * (1 - insole), '2A2624', detail=1.0, maxr=2)
    a = T.recolor(a, insole, '8A5A3C', detail=.6)
    return a, None


# ---------------------------------------------------------------- Cal
def cal_outfit(obj, a, c):
    """male_casualsuit02: long-sleeve top -> denim-blue 445B83 (logo + piping blurred out), jeans 3A4658."""
    polys = T.face_uv_data(obj); cen, nrm, co = face_geo(obj)
    zc = bone_z(obj, 'pelvis') or 1.0
    lab = (cen[:, 2] < zc + .05).astype(int)             # 1 jeans (below the pelvis joint +5 cm)
    lab = vote(obj, lab)
    M = masks(polys, lab, a.shape[0]); _debug('cal_outfit', a, M)
    a = T.recolor(a, M[0], '445B83', detail=.5, lowfreq=1.0, lf_radius=20, maxr=1.3)
    a = T.recolor(a, M[1], '3A4658', detail=.6, lowfreq=.6, lf_radius=24, maxr=1.3)
    return a, None


def _sock_kill(obj, rect):
    polys = T.face_uv_data(obj)
    u0, v0, u1, v1 = rect
    return np.array([u0 <= np.mean(uv, 0)[0] <= u1 and v0 <= np.mean(uv, 0)[1] <= v1 for uv in polys])


def cal_shoes(obj, a, c):
    m = np.ones(a.shape[:2], np.float32)
    return T.recolor(a, m, '6A4630', detail=1.0, maxr=2.2), _sock_kill(obj, (.83, .74, 1, 1))


def cal_hat(obj, a, c):
    """fedora01: felt -> hat_brown 5A3426, band ring above the brim -> AF6C3F."""
    polys = T.face_uv_data(obj); cen, nrm, co = face_geo(obj)
    ctr = co.mean(0); rxy = np.hypot(cen[:, 0] - ctr[0], cen[:, 1] - ctr[1])
    side = (np.abs(nrm[:, 2]) < .5) & (rxy < .115)
    zb = np.percentile(cen[side, 2], 4) if side.any() else co[:, 2].min()
    band = side & (cen[:, 2] < zb + .022)
    lab = band.astype(int)
    M = masks(polys, lab, a.shape[0], pad=3); _debug('cal_hat', a, M)
    a = T.recolor(a, np.ones(a.shape[:2], np.float32), '4A2C20', detail=.55, lowfreq=.6, maxr=1.3)
    # (band recolour dropped: the band ring found on the fedora01 mesh was patchy and showed pink flecks on the brim)
    print('hat band faces', int(band.sum()), 'zb', round(float(zb), 3))
    return a, None


# ---------------------------------------------------------------- Sam
def sam_outfit(obj, a, c):
    """toigo suit with tie: jacket -> blazer green 3B6955, trousers grey 4A4D52, shirt white, tie burgundy 7A2E34."""
    polys, cols, h, s, v = tex_cls(obj, a)
    cen, nrm, co = face_geo(obj)
    isl = T.islands(obj)
    lab = np.zeros(len(polys), int)                      # 0 jacket
    lab[(s < .12) & (v > .75)] = 1                       # 1 shirt
    lab[(s > .3)] = 2                                    # 2 tie (paisley / yellow)
    lab = vote(obj, lab, isl)
    for i in np.unique(isl):                             # 3 trousers: islands reaching the ankles
        m = isl == i
        if lab[m][0] == 0:
            vs = np.unique(np.concatenate([list(obj.data.polygons[j].vertices) for j in np.nonzero(m)[0]]))
            if co[vs][:, 2].min() < .3: lab[m] = 3
    M = masks(polys, lab, a.shape[0]); _debug('sam_outfit', a, M)
    if 0 in M: a = T.recolor(a, M[0], '3B6955', detail=.8, lowfreq=.3, maxr=1.6)
    if 1 in M: a = T.recolor(a, M[1], 'ECE8E0', detail=.3, lowfreq=.5)
    if 2 in M: a = T.recolor(a, M[2], '7A2E34', detail=.35, lowfreq=.4)
    if 3 in M: a = T.recolor(a, M[3], '4A4D52', detail=.7, lowfreq=.3, maxr=1.5)
    return a, None


def sam_shoes(obj, a, c):
    m = np.ones(a.shape[:2], np.float32)
    return T.recolor(a, m, '2A2624', detail=1.0, maxr=2.5), _sock_kill(obj, (.83, .74, 1, 1))


# ---------------------------------------------------------------- Dot
def dot_outfit(obj, a, c):
    """male_worksuit01: tee -> teal smock 2F7F86, bib + straps (above the waist) -> cream apron F2E6CF, legs -> slacks 33343A,
    buckles/buttons -> brass."""
    polys, cols, h, s, v = tex_cls(obj, a)
    cen, nrm, co = face_geo(obj)
    isl = T.islands(obj)
    zw = (bone_z(obj, 'spine_01') or 1.0) + .02
    lab = np.zeros(len(polys), int)                      # 0 denim
    lab[(s < .15) & (v > .75)] = 1                       # 1 tee
    lab = vote(obj, lab, isl)
    # everything above the waist becomes the smock; the apron bib is cut per texel (clean edges), straps keep cream
    import polish as PO
    small = np.array([co[np.unique(np.concatenate([list(obj.data.polygons[j].vertices) for j in np.nonzero(isl == i)[0]]))][:, 2].min() for i in isl]) > zw + .12
    strap = small & (lab == 0)
    lab[(lab == 0) & (cen[:, 2] > zw - .03)] = 2; lab[strap] = 3
    M = masks(polys, lab, a.shape[0], pad=4); _debug('dot_outfit', a, M); src = a
    if 1 in M: a = T.recolor(a, M[1], '2F7F86', detail=.5, lowfreq=.5)
    if 0 in M: a = T.recolor(a, M[0], '33343A', detail=.6, lowfreq=.6, lf_radius=24, maxr=1.4)
    if 2 in M:
        teal = T.recolor(a, M[2], '2F7F86', detail=.45, lowfreq=.7, lf_radius=24, maxr=1.2)
        cream = T.recolor(a, M[2], 'F2E6CF', detail=.45, lowfreq=.7, lf_radius=24, maxr=1.2)
        P, cov = PO.attr_raster(obj, co.astype(np.float32), a.shape[0]); ax = np.abs(P[..., 0]); front = P[..., 1] < -.03
        d = np.where(front, .112 - ax, .040 - ax)                                  # bib half width; narrow cream back panel
        w = np.where(cov, np.clip(d / .0012 + .5, 0, 1), 0)[..., None]
        seam = np.exp(-((d - .008) / .0013) ** 2)[..., None] * cov[..., None]
        out = teal * (1 - w) + cream * (1 - .22 * seam) * w; out[..., 3] = 1; a = np.where(M[2][..., None] > .5, out, a)
    if 3 in M: a = T.recolor(a, M[3], 'F2E6CF', detail=.45, lowfreq=.7, lf_radius=24, maxr=1.2)
    return a, None


def dot_shoes(obj, a, c):
    m = np.ones(a.shape[:2], np.float32)
    h, s, v = T.hsv(a)
    a = T.recolor(a, m, '55585C', detail=.9, maxr=2.2)
    return a, _sock_kill(obj, (.83, 0, 1, .2))


def glasses_tort(obj, a, c):
    a = a.copy(); lens = a[..., 3] < .6
    lens[:int(a.shape[0] * .36)] = True          # toigo leopard glasses: the top band is the tinted lens
    a[lens, 3] = 0.0; a[lens, :3] = .6
    a[~lens, :3] = T.to_srgb(T.to_lin(T.hexrgb('6A3F26')))[None, :]
    return a, None


def glasses_wire(obj, a, c):
    a = a.copy(); lens = a[..., 3] < .6
    a[lens, 3] = 0.0; a[lens, :3] = .6
    a[~lens, :3] = T.to_srgb(T.to_lin(T.hexrgb('A08A60')))[None, :]
    return a, None
