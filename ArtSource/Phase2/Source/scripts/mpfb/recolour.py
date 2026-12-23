"""Per-asset texture recolour rules. Each returns (new_texture_array, faces_to_delete_or_None)."""
import numpy as np
import texkit as T
from PIL import Image
DEBUG = '/home/claude/art/mpfb_test/work'


def _debug(name, a, masks):
    im = (np.clip(a[..., :3], 0, 1) * 255).astype(np.uint8).copy()
    cols = [(255, 0, 0), (0, 255, 0), (0, 0, 255), (255, 255, 0), (255, 0, 255)]
    for k, (L, m) in enumerate(sorted(masks.items())):
        c = np.array(cols[k % 5]); sel = m > .5
        im[sel] = (im[sel] * .5 + c * .5).astype(np.uint8)
    Image.fromarray(im).resize((768, 768)).save(f'{DEBUG}/dbg_{name}.png')


def _suit05_labels(obj, a):
    def cls(c):
        h, s, v = T.hsv(np.array(c)[None])
        h, s, v = h[0], s[0], v[0]
        if 180 < h < 250 and s > .2: return 2      # denim
        if (h > 300 or h < 30) and s > .15: return 1  # striped shirt
        return 0                                    # jacket (grey-green)
    lab, polys = T.face_labels(obj, a, cls)
    return lab, polys, T.raster_masks(polys, lab, a.shape[0])


def ben_outfit(obj, a, c):
    lab, polys, M = _suit05_labels(obj, a)
    _debug('ben_outfit', a, M)
    if 0 in M: a = T.recolor(a, M[0], '217578', detail=1.0)
    if 1 in M: a = T.recolor(a, M[1], 'D8CBB0', detail=.3, lowfreq=.4, lf_radius=6)
    if 2 in M: a = T.recolor(a, M[2], '303C4D', detail=.6, lowfreq=.6, lf_radius=24, maxr=1.3)
    return a, None


def june_jacket(obj, a, c):
    lab, polys, M = _suit05_labels(obj, a)
    if 0 in M: a = T.recolor(a, M[0], 'BA4D32', detail=.9, gain=.85)
    return a, lab != 0          # keep only the jacket faces


def june_outfit(obj, a, c):
    polys = T.face_uv_data(obj)
    def cls_face(uv):
        u, v = np.mean(uv, 0)
        return 1 if v < .58 and u < .72 else 0   # jeans: two leg islands in the lower-left 3/4 of the atlas (sleeves are far right)
    lab = np.array([cls_face(uv) for uv in polys])
    isl = T.islands(obj)
    for i in np.unique(isl):
        m = isl == i; vals, cnt = np.unique(lab[m], return_counts=True); lab[m] = vals[np.argmax(cnt)]
    M = T.raster_masks(polys, lab, a.shape[0])
    _debug('june_outfit', a, M)
    a = T.recolor(a, M[0], 'EFE4CF', detail=.35, lowfreq=1.0, lf_radius=24, maxr=1.15)
    a = T.recolor(a, M[1], '354455', detail=.6, lowfreq=.6, lf_radius=24, maxr=1.3)
    return a, None


def ben_boots(obj, a, c):
    m = np.ones(a.shape[:2], np.float32)
    return T.recolor(a, m, '5A3D2B', detail=1.0), None


def june_shoes(obj, a, c):
    # shoes05 carries a sock patch (UV square bottom-right) that pokes through slim jeans: drop those faces
    polys = T.face_uv_data(obj)
    kill = np.array([np.mean(uv, 0)[0] > .75 and np.mean(uv, 0)[1] < .17 for uv in polys])
    h, s, v = T.hsv(a)
    green = ((h > 80) & (h < 160) & (s > .35)).astype(np.float32)
    a = T.recolor(a, T.blur(green, 1.5), 'BA4D32', detail=.8)
    return a, kill


def beard(obj, a, c):
    m = (a[..., 3] > .01).astype(np.float32)
    return T.recolor(a, m, '2A2624', detail=.7), None


def glasses(obj, a, c):
    a = a.copy(); lens = a[..., 3] < .6
    a[lens, 3] = 0.0; a[lens, :3] = .6
    frame = ~lens
    a[frame, :3] = T.to_srgb(T.to_lin(T.hexrgb('2E2420')))[None, :]
    return a, None
