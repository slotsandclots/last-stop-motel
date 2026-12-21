"""Texture helpers for the Last Stop Motel material library (numpy + Pillow only).
All noise is FFT-based or uses wrap-around indexing, so everything tiles seamlessly.
Arrays: float32, HxW (scalar) or HxWx3 (colour, sRGB 0..1)."""
import numpy as np
from PIL import Image
import os

TEX = '/home/claude/art/phase0/textures'
N = 1024
os.makedirs(TEX, exist_ok=True)


def hex3(h):
    return np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], np.float32) / 255


def rng(seed):
    return np.random.default_rng(seed)


def _freqs(h, w):
    fy = np.fft.fftfreq(h)[:, None] * h  # cycles per tile
    fx = np.fft.rfftfreq(w)[None, :] * w
    return fy, fx


def band(seed, fmin, fmax=None, n=N, sx=1.0, sy=1.0, w=None):
    """Periodic noise with energy between fmin..fmax cycles/tile (gaussian-ish band).
    sx/sy stretch the frequency axes (sx>1 -> features elongated along x)."""
    w = w or n
    r = rng(seed)
    wn = r.standard_normal((n, w)).astype(np.float32)
    F = np.fft.rfft2(wn)
    fy, fx = _freqs(n, w)
    f = np.sqrt((fx * sx) ** 2 + (fy * sy) ** 2)
    if fmax is None:
        fmax = fmin * 2
    lo = 1 - np.exp(-(f / max(fmin, 1e-6)) ** 2 * 2)
    hi = np.exp(-(f / fmax) ** 2)
    out = np.fft.irfft2(F * lo * hi, s=(n, w)).astype(np.float32)
    out -= out.mean()
    return out / (out.std() + 1e-8)


def fbm(seed, f0, octaves=4, gain=.5, n=N, sx=1., sy=1.):
    acc = np.zeros((n, n), np.float32); a = 1.; tot = 0
    for o in range(octaves):
        acc += a * band(seed + o * 101, f0 * 2 ** o, f0 * 2 ** (o + 1), n, sx, sy); tot += a * a; a *= gain
    return acc / np.sqrt(tot)


def white(seed, n=N):
    return rng(seed).standard_normal((n, n)).astype(np.float32)


def blur(a, sigma):
    """Periodic gaussian blur (pixels) via FFT."""
    h, w = a.shape[:2]
    fy, fx = _freqs(h, w)
    g = np.exp(-2 * (np.pi * sigma) ** 2 * ((fx / w) ** 2 + (fy / h) ** 2))
    if a.ndim == 2:
        return np.fft.irfft2(np.fft.rfft2(a) * g, s=(h, w)).astype(np.float32)
    return np.stack([blur(a[..., i], sigma) for i in range(a.shape[2])], -1)


def grid(n=N, w=None):
    w = w or n
    v, u = np.mgrid[0:n, 0:w].astype(np.float32)
    return u / w, v / n  # 0..1


def sample(a, x, y):
    """Bilinear wrap sample of a (HxW) at pixel coords x, y."""
    h, w = a.shape[:2]
    x0 = np.floor(x).astype(np.int64); y0 = np.floor(y).astype(np.int64)
    fx = (x - x0)[..., None] if a.ndim == 3 else x - x0
    fy = (y - y0)[..., None] if a.ndim == 3 else y - y0
    x0 %= w; y0 %= h; x1 = (x0 + 1) % w; y1 = (y0 + 1) % h
    return (a[y0, x0] * (1 - fx) * (1 - fy) + a[y0, x1] * fx * (1 - fy) +
            a[y1, x0] * (1 - fx) * fy + a[y1, x1] * fx * fy)


def sstep(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def lerp(a, b, t):
    if np.ndim(t) == 2 and (np.shape(a)[-1:] == (3,) or np.shape(b)[-1:] == (3,)):
        t = t[..., None]
    return a + (b - a) * t


def solid(hexc, n=N, w=None):
    return np.broadcast_to(hex3(hexc), (n, w or n, 3)).astype(np.float32).copy()


def match_mean(col, hexc, iters=4):
    """Adjust colour so its per-channel mean equals the target hex (multiplicative + offset)."""
    t = hex3(hexc)
    for _ in range(iters):
        m = col.reshape(-1, 3).mean(0, dtype=np.float64)
        col = np.clip(col * np.where(m > 1e-3, t / np.maximum(m, 1e-3), 1) * .5 + col * .5 + (t - m) * .5, 0, 1)
    for _ in range(3):
        m = col.reshape(-1, 3).mean(0, dtype=np.float64); col = np.clip(col + (t - m), 0, 1)
    return col


def match_scalar(a, target, lo=0., hi=1.):
    for _ in range(4):
        a = np.clip(a + (target - a.mean(dtype=np.float64)), lo, hi)
    return a


def normal_from_height(h, strength):
    """h in metres-ish arbitrary units; strength scales slopes. Returns OpenGL normal (0..1)."""
    dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * .5
    dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * .5
    # Sobel-ish smoothing
    dx = (np.roll(dx, 1, 0) + 2 * dx + np.roll(dx, -1, 0)) / 4
    dy = (np.roll(dy, 1, 1) + 2 * dy + np.roll(dy, -1, 1)) / 4
    nx = -dx * strength; ny = dy * strength  # image rows go down = -V, so +dh/drow -> +Y (OpenGL)
    nz = np.ones_like(nx)
    l = np.sqrt(nx * nx + ny * ny + nz * nz)
    return np.stack([nx / l, ny / l, nz / l], -1) * .5 + .5


def to8(a):
    return (np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)


def save(name, base, rough, metal=0., ao=None, height=None, strength=1., size=None):
    """Write <name>_BaseColor/_ORM/_Normal/_Normal_DX. base sRGB HxWx3, rough/metal scalar or HxW."""
    h, w = base.shape[:2]
    rough = np.broadcast_to(np.float32(rough) if np.ndim(rough) == 0 else rough, (h, w))
    metal = np.broadcast_to(np.float32(metal) if np.ndim(metal) == 0 else metal, (h, w))
    ao = np.ones((h, w), np.float32) if ao is None else ao
    orm = np.stack([ao, rough, metal], -1)
    nrm = normal_from_height(height, strength) if height is not None else np.broadcast_to(
        np.float32([.5, .5, 1.]), (h, w, 3))
    imgs = {'BaseColor': base, 'ORM': orm, 'Normal': nrm}
    dx = np.array(nrm, copy=True); dx[..., 1] = 1 - dx[..., 1]
    imgs['Normal_DX'] = dx
    for k, a in imgs.items():
        im = Image.fromarray(to8(a), 'RGB')
        if size and size != (w, h):
            im = im.resize(size, Image.LANCZOS)
        im.save(f'{TEX}/{name}_{k}.png', optimize=False, compress_level=6)
    m = base.reshape(-1, 3).mean(0, dtype=np.float64) * 255
    print(f'{name:20s} {w}x{h} mean #{int(m[0]+.5):02X}{int(m[1]+.5):02X}{int(m[2]+.5):02X} '
          f'rough {rough.mean():.2f} metal {metal.mean():.2f} ao {ao.mean():.2f}')
