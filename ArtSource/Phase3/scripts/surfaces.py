"""World-aligned surfaces for the motel's exterior (Phase 3). Each is one tileable pair, laid over any box or mesh
by world position, and tinted with the colour the placeholder had:
  <name>_D.png   colour detail, linear mean 0.4 (the material multiplies by Tint / 0.4)
  <name>_NR.png  R,G = -dh/du, -dh/dv (0.5 = flat), B = roughness
surfaces.json holds the tile size in cm and the metalness. u = world X or Y, v = world Y or Z (up)."""
import sys, json, numpy as np
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0, '/home/claude/art/scripts/materials')
import texlib as T
from PIL import Image
OUT = '/home/claude/art/phase3/textures'; N = 1024
V, U = np.mgrid[0:N, 0:N].astype(np.float32) / N; V = 1 - V                       # v up
nz = lambda s, f, o=4, g=.5, **k: T.fbm(s, f, o, g, **k)
st = lambda a, lo, hi: np.clip((a - lo) / (hi - lo), 0, 1) ** 2 * (3 - 2 * np.clip((a - lo) / (hi - lo), 0, 1))


def cracks(seed, f, w):
    a = nz(seed, f, 3); return np.exp(-(a / w) ** 2) * st(nz(seed + 9, 2, 2), .1, .9)


def asphalt():
    g = nz(1, 90, 3, .8); big = nz(2, 2, 4); c = cracks(3, 3, .022); s = st(nz(5, 170, 2), 1.1, 1.9)
    h = .5 * g + .25 * s - 2.2 * c; col = 1 + .10 * g + .07 * big - .45 * c + .35 * s
    return dict(h=h, tone=col, warm=.03 * big, rough=.88 - .03 * big, tile=420, bump=1.4)


def concrete():
    g = nz(11, 60, 4, .7); big = nz(12, 2, 4); p = st(nz(13, 70, 2), 1.7, 2.3); c = cracks(14, 2, .012)
    return dict(h=.25 * g + .3 * big - 1.6 * p - 2 * c, tone=1 + .04 * g + .09 * big - .25 * p - .35 * c, warm=.03 * nz(15, 3, 2), rough=.82 - .03 * big, tile=300, bump=1.0)


def stucco():
    a = np.abs(nz(21, 26, 3, .55)); g = nz(22, 80, 2); big = nz(23, 2, 4); lumps = T.blur(np.minimum(a, 1.1), 1.5)
    return dict(h=1.5 * lumps + .2 * g, tone=1 + .10 * (lumps - lumps.mean()) + .025 * big + .02 * g, warm=.008 * big, rough=.9 + 0 * g, tile=170, bump=1.6)


def sand():
    rip = np.sin(2 * np.pi * (14 * V + .55 * nz(31, 2, 3))) * st(nz(32, 2, 2), -.6, 1.0); g = nz(33, 120, 3, .8); big = nz(34, 2, 5); peb = st(nz(35, 100, 2), 2.0, 2.6)
    return dict(h=.8 * rip + .3 * g + 1.4 * peb, tone=1 + .05 * rip + .05 * g + .10 * big - .25 * peb, warm=.04 * big, rough=.95 + 0 * g, tile=600, bump=.9)


def gravel():
    a = nz(41, 45, 2); b = nz(42, 80, 2); s = np.maximum(a, b); return dict(h=1.6 * T.blur(np.clip(s, -.5, 1.8), 1), tone=1 + .16 * np.clip(s, -1, 2) + .06 * nz(43, 2, 3), warm=.03 * a, rough=.92 + 0 * a, tile=200, bump=1.2)


def planks():                                                                    # upright boards, 8 to a tile
    n = 8; k = np.floor(U * n); f = U * n - k; r = T.rng(5).random((4, n))[:, k.astype(int)]
    gr = nz(51, 26, 4, .65, sy=.055 * 14, sx=1.) if False else np.take_along_axis(nz(51, 60, 3, .7, sx=.5, sy=9), ((np.arange(N)[:, None] + (r[1] * N).astype(int)) % N), 0)
    seam = np.exp(-(np.minimum(f, 1 - f) / .028) ** 2); peel = st(nz(53, 5, 5, .65, sy=2.2) + .3 * gr, 1.15, 1.45)
    return dict(h=.55 * gr - 3.4 * seam - .7 * peel, tone=1 + .10 * gr + .22 * (r[0] - .5) - .62 * seam + .28 * peel, warm=.05 * (r[2] - .5) + .05 * peel, rough=.72 + .06 * gr + .1 * peel, tile=120, bump=1.0)


def siding():                                                                    # lap boards, for soffit and fascia trim
    n = 6; f = (V * n) % 1; gr = nz(61, 60, 3, .7, sx=9, sy=.5); seam = np.exp(-(np.minimum(f, 1 - f) / .03) ** 2)
    return dict(h=.2 * gr - 2.6 * seam, tone=1 + .04 * gr - .4 * seam + .04 * nz(62, 3, 3), warm=0 * gr, rough=.62 + .04 * gr, tile=90, bump=.8)


def metal():                                                                     # painted sheet with standing seams and light rust streaks
    n = 4; f = (U * n) % 1; d = np.minimum(f, 1 - f); seam = np.exp(-(d / .035) ** 2); streak = st(nz(72, 5, 4, .6, sy=7, sx=.6), .9, 2.) ; g = nz(73, 40, 3)
    return dict(h=2.8 * seam + .06 * g, tone=1 + .10 * seam + .03 * g - .22 * streak + .05 * nz(74, 2, 3), warm=.10 * streak, rough=.42 + .06 * g + .25 * streak, tile=160, bump=1.0)


def paint():                                                                     # smooth brushed paint: trim, posts, signs
    g = nz(81, 40, 4, .6, sy=.5); chip = st(nz(82, 9, 5, .65), 2.3, 2.6)
    return dict(h=.12 * g - .9 * chip, tone=1 + .03 * g + .05 * nz(83, 2, 3) - .22 * chip, warm=.05 * chip, rough=.45 + .05 * g + .2 * chip, tile=150, bump=.7)


def rock():                                                                      # layered sandstone, bands run level
    wob = .010 * nz(91, 2, 4); vv = (V + wob) % 1; rr = T.rng(8); lay = np.interp(np.arange(N) / N, np.linspace(0, 1, 25), np.append(rr.random(24), 0) * 0 + np.append((q := rr.random(24)), q[0]))
    L = lay[(vv * N).astype(int) % N] - .5; g = nz(92, 5, 6, .6); fine = nz(93, 40, 4, .7); crv = np.exp(-(nz(94, 4, 4, .55, sy=.35) / .10) ** 2)
    return dict(h=1.6 * L + 1.2 * g + .35 * fine - 1.4 * crv, tone=1 + .42 * L + .11 * g + .05 * fine - .20 * crv, warm=.10 * L, rough=.94 + 0 * g, tile=2600, bump=1.5)


def tile():                                                                      # 40 cm quarry tiles with grout
    n = 4; a, b = (U * n) % 1, (V * n) % 1; d = np.minimum(np.minimum(a, 1 - a), np.minimum(b, 1 - b)); gt = 1 - st(d, .012, .035); r = T.rng(4).random((n, n))[(V * n).astype(int) % n, (U * n).astype(int) % n]
    g = nz(101, 30, 4); return dict(h=-2.4 * gt + .15 * g, tone=1 + .24 * (r - .5) + .05 * g + .30 * gt, warm=.06 * (r - .5) - .03 * gt, rough=.42 + .06 * g + .4 * gt, tile=160, bump=1.0)


def carpet():
    g = nz(111, 200, 2, .9); return dict(h=.8 * g, tone=1 + .10 * g + .07 * nz(112, 3, 4), warm=0 * g, rough=.97 + 0 * g, tile=120, bump=1.1)


def plant():
    g = nz(121, 60, 3); sp = st(nz(122, 60, 2), 1.7, 2.2); return dict(h=.4 * g + 1.0 * sp, tone=1 + .08 * g + .5 * sp + .08 * nz(123, 4, 3), warm=.05 * sp, rough=.8 + 0 * g, tile=90, bump=.8)


def glass():
    return dict(h=.05 * nz(131, 3, 2), tone=1 + .05 * nz(132, 2, 3), warm=0 * U, rough=.10 + .02 * nz(133, 4, 3), tile=300, bump=.2)


ALL = [asphalt, concrete, stucco, sand, gravel, planks, siding, metal, paint, rock, tile, carpet, plant, glass]


def make(i):
    f = ALL[i]; s = f(); n = f.__name__; tone = np.clip(s['tone'], .15, 2.3); w = np.clip(s['warm'], -.15, .2)
    rgb = np.stack([tone * (1 + w), tone, tone * (1 - w)], -1); rgb = rgb / rgb.mean((0, 1)) * .4
    c = np.clip(rgb, 0, 1); srgb = np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055)
    h = s['h'] * s['bump']; gu = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / 2; gv = (np.roll(h, 1, 0) - np.roll(h, -1, 0)) / 2   # row 0 is v = 1
    nr = np.stack([np.clip(.5 - gu * .5, 0, 1), np.clip(.5 - gv * .5, 0, 1), np.clip(s['rough'], .04, 1)], -1)
    Image.fromarray((srgb * 255 + .5).astype(np.uint8)).save(f'{OUT}/{n}_D.png'); Image.fromarray((nr * 255 + .5).astype(np.uint8)).save(f'{OUT}/{n}_NR.png')
    return n, dict(tile=s['tile'], metallic=0.0, macro=n in ('asphalt', 'concrete', 'sand', 'gravel', 'rock'))


if __name__ == '__main__':
    with ProcessPoolExecutor(4) as ex: r = dict(ex.map(make, range(len(ALL))))
    json.dump(r, open(OUT + '/surfaces.json', 'w'), indent=1); print(r)
    W = Image.new('RGB', (7 * 256, 4 * 256))
    for i, n in enumerate(r):
        for j, k in enumerate(('D', 'NR')): W.paste(Image.open(f'{OUT}/{n}_{k}.png').resize((256, 256)), (256 * (i % 7), 256 * (2 * (i // 7) + j)))
    W.save('/tmp/ig/surf.jpg')
