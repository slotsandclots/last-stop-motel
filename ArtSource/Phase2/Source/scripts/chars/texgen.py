"""Phase 1 character textures -> /home/claude/art/phase1/textures. Run: python -I texgen.py [names]"""
import sys, os
sys.path.insert(0, '/home/claude/art/scripts/materials'); sys.path.insert(0, '/home/claude/art/scripts/chars')
import numpy as np
import texlib as T
from texlib import band, fbm, blur, grid, sstep, hex3, rng, save, white, sample
import palette as PAL

T.TEX = '/home/claude/art/phase1/textures'; os.makedirs(T.TEX, exist_ok=True)
N = 1024


def neutral(base, mean=.9):
    """scale a noise field into a near-neutral light grey colour image."""
    return np.repeat(np.clip(mean + base, 0, 1)[..., None], 3, -1)


def skin():
    u, v = grid()
    mott = fbm(11, 3, 4) * .025 + band(12, 40, 90) * .01
    warm = fbm(13, 4, 3)
    col = np.stack([.95 + mott + warm * .008, .93 + mott - warm * .006, .91 + mott - warm * .01], -1)
    V = 1 - v                                     # texture v (up)
    # face map features (head-local metres)
    y = (u - (PAL.FACE_U0 + PAL.FACE_U1) / 2) / (PAL.FACE_U1 - PAL.FACE_U0) * PAL.FACE_SPAN
    z = (V - (PAL.FACE_V0 + PAL.FACE_V1) / 2) / (PAL.FACE_V1 - PAL.FACE_V0) * PAL.FACE_SPAN
    inface = (u < PAL.FACE_U1) & (V >= PAL.FACE_V0)
    def g(cy, cz, ry, rz): return np.exp(-(((y - cy) / ry) ** 2 + ((z - cz) / rz) ** 2))
    blush = (g(.046, -.03, .022, .016) + g(-.046, -.03, .022, .016)) * .9 + g(0, -.035, .012, .012) * .55 \
        + g(0, .055, .05, .02) * .15
    lid = (g(.032, .006, .016, .008) + g(-.032, .006, .016, .008)) * .5   # slightly darker/pinker upper lids
    tint = np.array([1.0, .80, .78])
    b = (blush * inface)[..., None]
    col = col * (1 - b * .16 + b * .16 * tint)
    l = (lid * inface)[..., None]
    col = col * (1 - .07 * l)
    rough = .52 + fbm(14, 6, 3) * .03 - g(0, -.03, .02, .03) * inface * .06 - g(0, .07, .06, .03) * inface * .04
    # lips zone
    def rect(r): return (u >= r[0] - .01) & (u <= r[2] + .01) & (V >= r[1] - .01) & (V <= r[3] + .01)
    lip = rect(PAL.LIP_RECT)
    lines = band(15, 30, 60, sx=.15) * .02
    lipc = np.stack([.80 + lines + mott, .55 + lines + mott, .53 + lines + mott], -1)
    col[lip] = lipc[lip]; rough = np.where(lip, .45 + lines, rough)
    dark = rect(PAL.DARK_RECT)
    col[dark] = np.array([.42, .27, .26]); rough = np.where(dark, .7, rough)
    h = band(16, 150, 300) * .4 + fbm(17, 20, 2) * .6
    save('skin', np.clip(col, 0, 1), np.clip(rough, 0, 1), 0, None, h, 0.12)


def hair():
    """Review #12: dark hair must not read ashy: lower, calmer roughness (0.62 avg), half the normal strength,
    BaseColor darkened 25% towards the roots (V gradient) and AO 0.6 at the roots."""
    u, v = grid()
    s1 = band(21, 30, 90, sx=1, sy=40)            # long streaks along v
    s2 = band(22, 120, 300, sx=1, sy=60)
    clump = band(23, 4, 10, sx=1, sy=20)
    h = s1 * .5 + s2 * .35 + clump * .4
    V = 1 - v                                     # V = 0 at the root
    root = .75 + .25 * sstep(0, .5, V)
    val = np.clip(.88 + h * .05, 0, 1) * root
    col = np.stack([val * 1.0, val * .985, val * .97], -1)
    rough = np.clip(.62 + s2 * .025 - clump * .015, 0, 1)
    ao = np.clip((.6 + .4 * sstep(0, .4, V)) * (.95 + h * .04), 0, 1)
    save('hair', col, rough, 0, ao, h, 0.45)


def twill():
    """Review #13: half the weave normal, roughness 0.72-0.78, +-4% low-frequency value variation."""
    u, v = grid()
    d = np.sin((u * N + v * N) * 2 * np.pi / 3.0)                # 3 mm diagonal wale
    mott = fbm(31, 3, 4) * .02 + band(32, 60, 160) * .012
    low = fbm(34, 1, 3); low = low / max(np.abs(low).max(), 1e-6) * .04
    h = d * .5 + band(33, 200, 400) * .5
    col = neutral(mott * .6 + d * .008 + low * .88, .88)
    save('fabric_twill', col, np.clip(.75 + mott * .8 + low * .4, .72, .78), 0, None, h, 0.11)


def cotton():
    u, v = grid()
    w = np.sin(u * N * np.pi / 1.0) * np.sin(v * N * np.pi / 1.0)
    mott = fbm(41, 3, 4) * .015 + band(42, 100, 250) * .01
    low = fbm(44, 1, 3); low = low / max(np.abs(low).max(), 1e-6) * .04
    col = neutral(mott + w * .004 + low * .9, .92)
    save('fabric_cotton', col, np.clip(.8 + mott, 0, 1), 0, None, w * .4 + band(43, 200, 450) * .6, .1)


def denim():
    u, v = grid()
    d = np.sin((u * N * .5 - v * N) * 2 * np.pi / 4.0)          # left-hand twill, 4 px
    slub = band(51, 8, 30, sx=.06, sy=1) * .035                 # vertical streaks (yarn slubs)
    speck = np.clip(band(52, 250, 500) - 1.6, 0, None) * .05
    mott = fbm(53, 2, 4) * .03
    val = .86 + d * .02 + slub + speck + mott
    col = np.stack([val * .99, val * 1.0, val * 1.01], -1)
    save('denim', np.clip(col, 0, 1), np.clip(.8 + mott, 0, 1), 0, None, d * .6 + band(54, 200, 400) * .4, .3)


def leather():
    cells = band(61, 120, 220); cells2 = band(62, 40, 90)
    h = -np.abs(cells) * .7 + cells2 * .3
    mott = fbm(63, 3, 4) * .03
    col = neutral(mott + h * .015, .88)
    save('leather', col, np.clip(.55 + h * .05 + mott, 0, 1), 0, np.clip(1 + h * .06, 0, 1), h, .5)


def plastic():
    mott = fbm(71, 3, 3) * .01
    col = neutral(mott, .9)
    save('plastic_char', col, np.clip(.35 + band(72, 30, 80) * .02, 0, 1), 0, None, band(73, 300, 500), .3)


def atlas():
    img = np.zeros((N, N, 3), np.float32); rough = np.full((N, N), .5, np.float32)
    metal = np.zeros((N, N), np.float32); hgt = np.zeros((N, N), np.float32)
    noise = fbm(81, 6, 3)
    # eyes
    C = PAL.EYE_CELL
    yy, xx = np.mgrid[0:C, 0:C].astype(np.float32) + .5
    dx, dy = (xx - C / 2) / (C / 2), -(yy - C / 2) / (C / 2)       # dy up
    r = np.sqrt(dx * dx + dy * dy); ang = np.arctan2(dy, dx)
    deg = r * PAL.EYE_FRONT_DEG
    ri = PAL.IRIS_DEG; rp = ri * PAL.PUPIL_FRAC
    irises = {'brown_dark': ('3A2418', '6B4428'), 'brown_warm': ('5A3418', '9A6330'),
              'hazel': ('4F5228', '8C7A3A'), 'blue_grey': ('3E5566', '7D98A8')}
    rr = rng(82)
    fib = np.stack([band(83 + k, 3, 9, n=C) for k in range(2)])
    for k, name in enumerate(PAL.IRIS):
        dark, light = (hex3(h) for h in irises[name])
        t = np.clip(deg / ri, 0, 1)
        f = sample(fib[k % 2], (ang / (2 * np.pi) % 1) * C * 1.0, t * 8)  # radial fibres
        radial = np.sin(ang * 40 + f * 2) * .5 + .5
        iris = dark + (light - dark) * np.clip((t * 1.3 - .25 + radial * .25 + f * .1), 0, 1)[..., None]
        limbal = sstep(.78, 1.0, t)[..., None]
        iris = iris * (1 - limbal * .65)
        collar = np.exp(-((t - .5) / .12) ** 2)[..., None] * .18          # lighter ring around pupil
        iris = iris + (light - iris) * collar
        sclera = np.array([.93, .91, .88]) * (1 - .22 * sstep(55, 90, deg))[..., None]
        vein = np.clip(band(84, 6, 14, n=C) - 1.8, 0, None) * sstep(40, 85, deg) * .15
        sclera = sclera * (1 - vein[..., None] * np.array([0, .6, .6]))
        c = np.where((deg < ri)[..., None], iris, sclera)
        edge = sstep(ri - 1.2, ri + .8, deg)[..., None]
        c = iris * (1 - edge) + sclera * edge
        pup = 1 - sstep(rp - .8, rp + .4, deg)
        c = c * (1 - pup[..., None]) + np.array([.02, .02, .025]) * pup[..., None]
        # catchlights (upper left of the pupil as seen from the front: +u = character's left... keep in image space)
        for (cx, cy, cr, a) in ((-.42, .42, 2.6, 1.0), (.4, -.38, 1.2, .55)):
            d2 = np.sqrt(((deg * np.cos(ang)) - cx * ri) ** 2 + ((deg * np.sin(ang)) - cy * ri) ** 2)
            cl = (1 - sstep(cr * .6, cr, d2)) * a
            c = c * (1 - cl[..., None]) + np.array([1, 1, 1]) * cl[..., None]
        x0 = k * C
        img[0:C, x0:x0 + C] = c
        rough[0:C, x0:x0 + C] = .12
        hgt[0:C, x0:x0 + C] = np.where(deg < ri, radial * .3 - pup * .5, 0)
    # swatches
    for i, (name, hx, ro, me) in enumerate(PAL.SWATCHES):
        cc, rw = i % PAL.COLS, i // PAL.COLS
        x0, y0 = cc * PAL.SW, C + rw * PAL.SW
        base = hex3(hx)
        n = noise[y0:y0 + PAL.SW, x0:x0 + PAL.SW]
        img[y0:y0 + PAL.SW, x0:x0 + PAL.SW] = np.clip(base * (1 + n[..., None] * .025), 0, 1)
        rough[y0:y0 + PAL.SW, x0:x0 + PAL.SW] = ro
        metal[y0:y0 + PAL.SW, x0:x0 + PAL.SW] = me
    # unused area: neutral grey
    used = C + ((len(PAL.SWATCHES) + PAL.COLS - 1) // PAL.COLS) * PAL.SW
    img[used:] = .5
    save('char_atlas', img, rough, metal, None, hgt, 1.0)


ALL = dict(skin=skin, hair=hair, fabric_twill=twill, fabric_cotton=cotton, denim=denim, leather=leather,
           plastic_char=plastic, char_atlas=atlas)
if __name__ == '__main__':
    for n in (sys.argv[1:] or ALL):
        ALL[n]()
