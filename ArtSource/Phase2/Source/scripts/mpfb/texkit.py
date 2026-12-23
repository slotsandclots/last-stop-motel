"""Texture helpers: per-face region classification over UV islands, region masks, recolouring.
Works on numpy float arrays (H, W, 4) in sRGB 0..1, image row 0 = top (PIL convention)."""
import numpy as np
from PIL import Image, ImageDraw, ImageFilter


def load(path, size=None):
    im = Image.open(path).convert('RGBA')
    if size and im.size != (size, size): im = im.resize((size, size), Image.LANCZOS)
    return np.asarray(im).astype(np.float32) / 255.0


def save(arr, path, alpha=True):
    a = np.clip(arr, 0, 1)
    im = Image.fromarray((a * 255 + .5).astype(np.uint8), 'RGBA')
    if not alpha: im = im.convert('RGB')
    im.save(path)


def to_lin(c):
    c = np.asarray(c, np.float32)
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


def to_srgb(c):
    c = np.clip(np.asarray(c, np.float32), 0, 1)
    return np.where(c <= 0.0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - 0.055)


def hexrgb(h):
    h = h.lstrip('#'); return np.array([int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)], np.float32)


def lum(lin):
    return lin[..., 0] * .2126 + lin[..., 1] * .7152 + lin[..., 2] * .0722


def hsv(rgb):
    r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
    mx = np.max(rgb[..., :3], -1); mn = np.min(rgb[..., :3], -1); d = mx - mn + 1e-6
    h = np.where(mx == r, ((g - b) / d) % 6, np.where(mx == g, (b - r) / d + 2, (r - g) / d + 4)) * 60
    s = np.where(mx > 1e-4, (mx - mn) / (mx + 1e-6), 0)
    return h, s, mx


# ------------------------------------------------------------------ UV islands / face labels
def face_uv_data(obj):
    me = obj.data
    uvl = me.uv_layers.active.data
    polys = []
    for p in me.polygons:
        polys.append([tuple(uvl[li].uv) for li in p.loop_indices])
    return polys


def islands(obj):
    """Union faces sharing an edge with identical UVs. Returns island id per face."""
    me = obj.data; uvl = me.uv_layers.active.data
    parent = list(range(len(me.polygons)))

    def find(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]; a = parent[a]
        return a
    edge_owner = {}
    for p in me.polygons:
        li = list(p.loop_indices); n = len(li)
        for k in range(n):
            a, b = li[k], li[(k + 1) % n]
            va, vb = me.loops[a].vertex_index, me.loops[b].vertex_index
            ua = tuple(np.round(uvl[a].uv, 5)); ub = tuple(np.round(uvl[b].uv, 5))
            key = (va, ua, vb, ub) if va < vb else (vb, ub, va, ua)
            if key in edge_owner:
                ra, rb = find(edge_owner[key]), find(p.index)
                if ra != rb: parent[ra] = rb
            else:
                edge_owner[key] = p.index
    return np.array([find(i) for i in range(len(me.polygons))])


def sample_faces(polys, arr):
    """Mean colour (sRGB) of the texels sampled at each face's corners + centroid."""
    H, W = arr.shape[:2]; out = np.zeros((len(polys), 3), np.float32)
    for i, uv in enumerate(polys):
        pts = list(uv) + [tuple(np.mean(uv, 0))]
        cs = []
        for u, v in pts:
            # pull corners toward centroid a bit to avoid seam bleeding
            cu, cv = np.mean(uv, 0)
            u, v = .5 * u + .5 * cu, .5 * v + .5 * cv
            x = int(np.clip(u * W, 0, W - 1)); y = int(np.clip((1 - v) * H, 0, H - 1))
            cs.append(arr[y, x, :3])
        out[i] = np.mean(cs, 0)
    return out


def face_labels(obj, arr, classify, by_island=True):
    polys = face_uv_data(obj)
    cols = sample_faces(polys, arr)
    lab = np.array([classify(c) for c in cols])
    if by_island:
        isl = islands(obj)
        for i in np.unique(isl):
            m = isl == i
            vals, cnt = np.unique(lab[m], return_counts=True)
            lab[m] = vals[np.argmax(cnt)]
    return lab, polys


def raster_masks(polys, labels, size, pad=6):
    """Rasterize faces per label into masks (size x size), dilated by pad px."""
    masks = {}
    for L in np.unique(labels):
        im = Image.new('L', (size, size), 0); d = ImageDraw.Draw(im)
        for uv, l in zip(polys, labels):
            if l != L: continue
            d.polygon([(u * size, (1 - v) * size) for u, v in uv], fill=255)
        if pad: im = im.filter(ImageFilter.MaxFilter(pad * 2 + 1))
        masks[L] = np.asarray(im).astype(np.float32) / 255.0
    return masks


def _box1(a, r, axis):
    n = a.shape[axis]
    c = np.cumsum(np.pad(a, [(r + 1, r) if k == axis else (0, 0) for k in range(a.ndim)], mode='edge'), axis=axis)
    hi = np.take(c, np.arange(2 * r + 1, 2 * r + 1 + n), axis=axis)
    lo = np.take(c, np.arange(0, n), axis=axis)
    return (hi - lo) / (2 * r + 1)


def blur(a, r):
    """Approximate gaussian (3 box passes) in float precision."""
    if r <= 0: return a
    b = max(1, int(round(r * 0.8)))
    out = a.astype(np.float32)
    for _ in range(3):
        out = _box1(out, b, 0); out = _box1(out, b, 1)
    return out


def recolor(arr, mask, target_hex, detail=1.0, lowfreq=0.0, lf_radius=12, gain=1.0, ref=None, tint_var=0.0, maxr=4.0):
    """Replace colour in mask region with target, keeping luminance detail.
    detail: exponent on luminance ratio (0 = flat colour, 1 = full detail)
    lowfreq: 0..1 blend between full-res luminance and blurred luminance (removes prints/stripes)."""
    lin = to_lin(arr[..., :3]); L = lum(lin)
    if lowfreq > 0:
        L = (1 - lowfreq) * L + lowfreq * blur(L, lf_radius)
    sel = mask > .5
    Lm = ref if ref is not None else np.median(L[sel]) if sel.any() else .5
    ratio = np.clip((L / max(Lm, 1e-4)), 0, maxr) ** detail
    tgt = to_lin(hexrgb(target_hex)) * gain
    new = tgt[None, None, :] * ratio[..., None]
    if tint_var:
        new = new * (1 - tint_var) + lin * (np.mean(tgt) / max(np.mean(lin[sel]) if sel.any() else 1, 1e-4)) * tint_var
    out = arr.copy()
    m = mask[..., None]
    out[..., :3] = to_srgb(new) * m + arr[..., :3] * (1 - m)
    return out


def match_mean(arr, target_hex, region=None, strength=1.0):
    """Scale channels (linear) so region mean matches target albedo."""
    lin = to_lin(arr[..., :3])
    sel = region if region is not None else arr[..., 3] > .5
    mean = lin[sel].mean(0)
    tgt = to_lin(hexrgb(target_hex))
    k = (tgt / np.maximum(mean, 1e-4)) ** strength
    out = arr.copy(); out[..., :3] = to_srgb(lin * k[None, None, :])
    return out


def smooth_detail(arr, radius=3, amount=0.5):
    """Soften high-frequency detail (pores, blemishes) for a less photoreal look."""
    b = blur(arr[..., :3], radius)
    out = arr.copy(); out[..., :3] = arr[..., :3] * (1 - amount) + b * amount
    return out


def saturate(arr, amount=1.1, mask=None):
    lin = arr[..., :3]; g = lin.mean(-1, keepdims=True)
    new = g + (lin - g) * amount
    out = arr.copy()
    if mask is None: out[..., :3] = np.clip(new, 0, 1)
    else:
        m = mask[..., None]; out[..., :3] = np.clip(new, 0, 1) * m + lin * (1 - m)
    return out


def enlarge_iris(arr, scale=1.18, outer=1.7):
    """Radially enlarge each iris in a MakeHuman eye texture (two eyeballs per texture). Pupil found as the darkest
    blob per half, iris radius from the saturated ring. Returns new array."""
    H, W = arr.shape[:2]
    h, s, v = hsv(arr)
    out = arr.copy()
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    for half in (xx > yy, xx <= yy):            # the two eyeballs sit on either side of the diagonal
        dark = (v < .12) & half & (arr[..., 3] > .5)
        if dark.sum() < 20: continue
        cy, cx = yy[dark].mean(), xx[dark].mean()
        ring = (s > .3) & half & (arr[..., 3] > .5)
        r = np.sqrt((yy - cy) ** 2 + (xx - cx) ** 2)
        ri = np.percentile(r[ring & (r < W * .2)], 95)
        rn, ro = ri * scale, ri * outer
        src_r = np.where(r < rn, r / scale, ri + (r - rn) * (ro - ri) / (ro - rn))
        sel = r < ro
        k = np.where(r > 1e-3, src_r / np.maximum(r, 1e-3), 1 / scale)
        sx = np.clip(cx + (xx - cx) * k, 0, W - 1).astype(int); sy = np.clip(cy + (yy - cy) * k, 0, H - 1).astype(int)
        out[sel] = arr[sy[sel], sx[sel]]
    return out
