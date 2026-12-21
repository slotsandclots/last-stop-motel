"""Tiling material textures (1024^2, 1 tile = 1 m). Usage: python -I tiling.py [name ...]"""
import sys, time
sys.path.insert(0, '/home/claude/art/scripts/materials')
import numpy as np
from PIL import Image, ImageDraw
from texlib import *

PX = N  # pixels per metre


def cavity_ao(h, r=6, k=1., lo=.55):
    return np.clip(1 - k * np.maximum(blur(h, r) - h, 0), lo, 1)


def finish(name, col, hexc, rough, rtarget, metal=0., ao=None, height=None, strength=1.):
    col = match_mean(col, hexc)
    rough = match_scalar(rough, rtarget) if np.ndim(rough) else rough
    save(name, col, rough, metal, ao, height, strength)


# ---------------------------------------------------------------- wood
def wood(name, hexc, rough, seed, rings, light, dark, waviness, strips=4, contrast=.65):
    """contrast: 1 = original phase-0 grain; review P2-7 asked for ~35% less (0.65), calmer swirls and
    broken-up long stripes on thin parts."""
    u, v = grid()
    sid = np.floor(v * strips).astype(int)
    r = rng(seed)
    offs = r.uniform(0, N, (strips, 2)); tone = r.uniform(-1, 1, strips)
    wv = waviness * .6  # calmer swirls
    wf = band(seed, 1.5, 5, sx=4) * wv + band(seed + 1, 6, 14, sx=3) * wv * .25
    xs = u * N + offs[sid, 0]; ys = v * N + offs[sid, 1]
    warp = sample(wf, xs, ys)
    t = v * rings + warp + r.uniform(0, 1, strips)[sid]
    ring = t - np.floor(t)
    late = sstep(.55, .92, ring) * (1 - sstep(.94, 1., ring))  # darker latewood band
    # break long continuous stripes: latewood strength drifts along the grain (u) every ~10-25 cm
    brk = np.clip(.62 + .38 * sample(band(seed + 6, 4, 10, sx=.35), xs, ys), .2, 1)
    late = late * brk
    fine = sample(band(seed + 2, 40, 120, sx=10), xs, ys)
    pores = np.clip(sample(band(seed + 3, 150, 400, sx=14), xs, ys) - 1.2, 0, None)
    lowt = fbm(seed + 4, 2, 3, sx=2) * .5
    g = np.clip(late * .75 + fine * .06 + lowt * .12 + tone[sid] * .07, 0, 1)
    L, D = hex3(light), hex3(dark); mid = (L + D) / 2
    col = lerp(mid + (L - mid) * contrast, mid + (D - mid) * contrast, g)
    col = col * (1 - .25 * contrast * np.clip(pores, 0, 1))[..., None]
    # glue joints between strips: very faint
    jd = np.abs(v * strips - np.round(v * strips)) * N / strips
    col *= (1 - .04 * np.exp(-(jd / .8) ** 2))[..., None]
    h = -late * .5 - pores * 1.2 + fine * .08 - np.exp(-(jd / .8) ** 2) * .6
    rgh = rough + late * .04 + np.clip(pores, 0, 1) * .1 + band(seed + 5, 4, 10) * .02
    finish(name, col, hexc, rgh, rough, 0, cavity_ao(h, 3, .2, .85), h, .9)


# ---------------------------------------------------------------- laminate
def laminate(name, hexc, rough, seed, speck_dark, speck_light, density=.035, nstrength=.25, peel=True):
    base = solid(hexc)
    mott = fbm(seed, 1.5, 3) * .006
    col = base * (1 + mott)[..., None]
    r = rng(seed)
    s = r.random((N, N))
    dots_d = blur((s < density * .6).astype(np.float32), .6)
    dots_l = blur((s > 1 - density * .4).astype(np.float32), .6)
    col = lerp(col, hex3(speck_dark), np.clip(dots_d * 1.6, 0, 1) * .45)
    col = lerp(col, hex3(speck_light), np.clip(dots_l * 1.6, 0, 1) * .45)
    # peel=False drops the low-frequency 'hammered / orange-peel' relief (review P2-8); only a faint fine grain stays
    h = band(seed + 1, 60, 160) * .15 + (fbm(seed + 2, 4, 3) * .3 if peel else 0)
    rgh = rough + band(seed + 3, 3, 10) * .02 + band(seed + 4, 30, 90) * .01
    finish(name, col, hexc, rgh, rough, 0, None, h, nstrength)


# ---------------------------------------------------------------- fabrics
def weave(period_cycles, seed, slub=.3):
    u, v = grid()
    a = 2 * np.pi * period_cycles
    warp_t = np.cos(u * a) * .5 + .5
    weft_t = np.cos(v * a) * .5 + .5
    over = np.sign(np.sin(u * a / 2 + .0001) * np.sin(v * a / 2 + .0001))  # plain-weave checker
    h = np.where(over > 0, warp_t * .6 + weft_t * .4, weft_t * .6 + warp_t * .4)
    h += band(seed, 30, 90, sx=8) * slub * .5 + band(seed + 1, 30, 90, sy=8) * slub * .5
    return h - h.mean()


BEDSPREAD_HEX = 'C8713F'  # mean of the sunrise pattern (artkit MATERIALS keeps the same value)


def bedspread():
    u, v = grid()
    cols, rows = 3, 4
    cy = v * rows; row = np.floor(cy).astype(int)
    cx = u * cols + (row % 2) * .5
    fx = cx - np.floor(cx) - .5; fy = cy - np.floor(cy)
    # arch centre at cell bottom (fy=1), distance in cell units (cell 33x25 cm -> aspect correct)
    dx = fx * (1 / cols); dy = (fy - .92) * (1 / rows)
    d = np.sqrt(dx * dx + dy * dy) / .125  # 1.0 = 12.5 cm
    up = dy < 0
    terra = hex3('BE5A31'); gold = hex3('F7B451'); cream = hex3('FFEECE'); teal = hex3('1F6E73')
    col = np.broadcast_to(terra, (N, N, 3)).copy()
    aa = 1.5 / (N * .125)  # antialias width in d units

    def ring(c, r0, r1):
        m = sstep(r0 - aa, r0 + aa, d) * (1 - sstep(r1 - aa, r1 + aa, d)) * up
        return lerp(c_, c, m)
    c_ = col
    sun = hex3('EE8F45')
    for c, r0, r1 in ((gold, .78, .98), (cream, .70, .76), (sun, .46, .68), (cream, .38, .44), (teal, .0, .30)):
        c_ = ring(c, r0, r1)
    col = c_
    # baseline stripe under each row of arches
    sd = np.abs(fy - .94) * (N / rows)
    col = lerp(col, gold, (1 - sstep(4, 6, sd)))
    # woven chenille texture + soft quilting stitch along the stripe
    h = weave(170, 11, .5) * .5 + band(12, 2, 6) * .6
    stitch = np.exp(-((fy - .97) * N / rows / 2.5) ** 2) * (np.sin(u * 2 * np.pi * 200) > -.2)
    h -= stitch * 1.2 + (1 - sstep(4, 6, sd)) * .3
    shade = 1 + h * .03
    col = col * shade[..., None]
    col = col * (1 + fbm(13, 3, 3) * .02)[..., None]
    rgh = .9 + band(14, 100, 300) * .03
    finish('fabric_bedspread', col, BEDSPREAD_HEX, rgh, .9, 0, cavity_ao(h, 4, .3, .75), h, 1.4)


def carpet():
    u, v = grid()
    k = 4  # 25 cm repeat
    a = (u + v) * k; b = (u - v) * k
    da = np.abs(a - np.round(a)); db = np.abs(b - np.round(b))  # distance to diagonal lattice lines
    cu = u * k - np.floor(u * k) - .5; cv = v * k - np.floor(v * k) - .5
    lw = 6 / (N / k)  # line width in cell units
    brown = hex3('5C3B2C'); teal = hex3('2E7778'); tl = hex3('4F9693'); tan = hex3('9C7A58')
    col = np.broadcast_to(teal, (N, N, 3)).copy()
    # double brown lattice
    for off in (-.035, .035):
        m = np.maximum(1 - sstep(lw * .5, lw * .5 + .008, np.abs(da - abs(off))),
                       1 - sstep(lw * .5, lw * .5 + .008, np.abs(db - abs(off))))
        col = lerp(col, brown, m)
    # brown outline around the centre diamond
    dm0 = np.abs(cu) + np.abs(cv)
    col = lerp(col, brown, (1 - sstep(.205, .215, dm0)) * sstep(.185, .195, dm0))
    # inner lighter-teal diamond with brown core square at cell centre
    dm = np.abs(cu) + np.abs(cv)
    col = lerp(col, tl, (1 - sstep(.17, .18, dm)) * sstep(.08, .09, dm))
    sq = np.maximum(np.abs(cu), np.abs(cv))
    col = lerp(col, tan, 1 - sstep(.045, .055, sq))
    # lattice crossings at cell corners/edges get small tan dots
    ca = np.abs(np.abs(cu) - .5) + np.abs(cv)
    cb = np.abs(cu) + np.abs(np.abs(cv) - .5)
    col = lerp(col, tan, 1 - sstep(.05, .06, np.minimum(ca, cb)))
    col = blur(col, .7)
    pile = band(21, 250, 500) * .7 + band(22, 80, 200) * .3
    col = col * (1 + pile * .045)[..., None] * (1 + fbm(23, 2, 3) * .03)[..., None]
    h = pile * .6 + band(24, 20, 50) * .3
    rgh = .95 + band(25, 200, 400) * .02
    finish('carpet_motel', col, '358182', rgh, .95, 0, cavity_ao(h, 2, .35, .7), h, 1.)


def linen(name, hexc, rough, seed, stains=0):
    u, v = grid()
    h = weave(256, seed, .35) * .35 + fbm(seed + 1, 3, 3) * .8
    col = solid(hexc) * (1 + h * .012 + band(seed + 2, 40, 120, sx=6) * .006)[..., None]
    ao = cavity_ao(h, 3, .2, .85)
    if stains:
        col, ao = dirty_linen(col, ao, u, v, seed)
    rgh = rough + band(seed + 5, 3, 8) * .02
    finish(name, col, hexc, rgh, rough, 0, ao, h, .9)


def _blot(u, v, px, py, rx, ry, seed, ang=0., wob=.22):
    """Soft-edged blot distance field (1.0 = edge), wrapped, rotated, with a noisy outline."""
    dx = (u - px + .5) % 1 - .5; dy = (v - py + .5) % 1 - .5
    ca, sa = np.cos(ang), np.sin(ang)
    x = (dx * ca + dy * sa) / rx; y = (-dx * sa + dy * ca) / ry
    return np.sqrt(x * x + y * y) * (1 + wob * sample(band(seed, 3, 7), u * N, v * N))


def dirty_linen(col, ao, u, v, seed):
    """Used sheets that read as dirty at 3 m: dingy grey-yellow mottling, a coffee ring, a coffee drip trail,
    a yellowed sweat patch, a lipstick smear and a grey water mark (each 10-25 cm across, 1 tile = 1 m)."""
    ding = np.clip(fbm(seed + 20, 2.5, 4) * .5 + .5, 0, 1)
    col = lerp(col, hex3('B3A27E'), ding * .35)                    # dingy, uneven yellow-grey
    col = lerp(col, hex3('9E9584'), np.clip(fbm(seed + 21, 6, 3), 0, 1) * .18)  # grey grime
    ao = ao * (1 - .18 * ding)
    # coffee ring ~18 cm across: dark rim, light-brown body
    d = _blot(u, v, .27, .30, .09, .085, seed + 30, .3, .12)
    col = lerp(col, hex3('B08A5A'), (1 - sstep(.75, 1., d)) * .55)
    col = lerp(col, hex3('6E4626'), np.exp(-((d - .95) / .06) ** 2) * .85)
    # second, overlapping partial ring (cup set down twice)
    d2 = _blot(u, v, .35, .37, .085, .085, seed + 31, 0, .1)
    col = lerp(col, hex3('7A522F'), np.exp(-((d2 - .95) / .05) ** 2) * (u > .33) * .6)
    # coffee drip trail
    d3 = _blot(u, v, .40, .46, .10, .022, seed + 32, .9, .3)
    col = lerp(col, hex3('94683C'), (1 - sstep(.6, 1., d3)) * .6)
    # yellowed sweat patch ~25 cm, soft edge
    d4 = _blot(u, v, .72, .62, .13, .10, seed + 33, -.4, .3)
    col = lerp(col, hex3('C7A548'), (1 - sstep(.3, 1., d4)) * .55)
    col = lerp(col, hex3('A88A3A'), np.exp(-((d4 - .9) / .1) ** 2) * .3)
    # lipstick smear ~14 cm: elongated, two strokes
    for k, (px, py, a) in enumerate(((.70, .20, .5), (.735, .225, .65))):
        d5 = _blot(u, v, px, py, .065, .016, seed + 34 + k, a, .25)
        col = lerp(col, hex3('B32638'), (1 - sstep(.5, 1., d5)) * (.85 - .25 * k))
    # grey water mark with tide line ~20 cm
    d6 = _blot(u, v, .16, .80, .10, .08, seed + 36, 1.2, .25)
    col = lerp(col, hex3('8F8A80'), (1 - sstep(.8, 1., d6)) * .22)
    col = lerp(col, hex3('6F6A60'), np.exp(-((d6 - .97) / .05) ** 2) * .45)
    col = col * (1 + fbm(seed + 4, 3, 3) * .025)[..., None]
    return col, ao


def towel(name, hexc, seed):
    loops = band(seed, 110, 220)
    clumps = band(seed + 1, 40, 90)
    rows = np.cos(grid()[1] * 2 * np.pi * 170) * .25  # faint pile rows
    h = loops * .7 + clumps * .45 + rows
    col = solid(hexc) * (1 + h * .02)[..., None]
    col = col * (1 + fbm(seed + 2, 2, 3) * .006)[..., None]
    ao = cavity_ao(h, 2, .18, .7)
    col = col * (.8 + .2 * ao)[..., None]
    rgh = .95 + band(seed + 3, 80, 200) * .02
    finish(name, col, hexc, rgh, .95, 0, ao, h, 1.6)


def lampshade():
    h = weave(200, 41, .25) * .5 + fbm(42, 3, 3) * .3
    col = solid('EFE3C8') * (1 + h * .02 + band(43, 30, 90, sx=10) * .005)[..., None]
    rgh = .9 + band(44, 3, 8) * .02
    finish('lampshade_fabric', col, 'EFE3C8', rgh, .9, 0, cavity_ao(h, 3, .2, .85), h, .9)


# ---------------------------------------------------------------- metals
def scratches(seed, count, length=(.05, .25), width=1):
    """Thin straight-ish scratch lines, wrapped. Returns 0..1 HxW."""
    S = 3 * N
    im = Image.new('L', (S, S), 0); dr = ImageDraw.Draw(im)
    r = rng(seed)
    for _ in range(count):
        x, y = r.uniform(N, 2 * N, 2); ang = r.normal(0, .25) + (np.pi / 2 if r.random() < .2 else 0)
        L = r.uniform(*length) * N
        dr.line([(x, y), (x + np.cos(ang) * L, y + np.sin(ang) * L)], fill=int(r.uniform(90, 255)), width=width)
    a = np.asarray(im, np.float32) / 255
    a = a.reshape(3, N, 3, N).sum((0, 2))
    return np.clip(blur(a, .5), 0, 1)


def metal(name, hexc, rough, seed, brushed=1., tarnish=None, peel=0.):
    brush = band(seed, 120, 500, sx=16)
    brush2 = band(seed + 1, 20, 60, sx=12)
    sc = scratches(seed + 2, 60)
    col = solid(hexc) * (1 + (brush * .012 + brush2 * .01) * brushed + fbm(seed + 3, 1.5, 2) * .006)[..., None]
    if tarnish:
        t = np.clip(fbm(seed + 4, 1.5, 3) * .5 + .1, 0, 1)
        col = lerp(col, hex3(tarnish), t * .15)
    col = lerp(col, col * 1.08, sc * .5)
    rgh = rough + (brush * .03 + brush2 * .02) * brushed + sc * .08 + fbm(seed + 5, 2, 3) * .03
    if tarnish:
        rgh = rgh + np.clip(fbm(seed + 4, 2, 4) * .6 + .1, 0, 1) * .08
    h = brush * .08 * brushed - sc * .4
    if peel:
        h = h + band(seed + 6, 60, 180) * peel
    finish(name, col, hexc, rgh, rough, 1, None, h, .6)


# ---------------------------------------------------------------- plastics / ceramic / paint
def plastic(name, hexc, rough, seed):
    h = band(seed, 80, 220) * .25 + fbm(seed + 1, 3, 3) * .2
    col = solid(hexc) * (1 + fbm(seed + 2, 1.5, 2) * .006 + band(seed + 3, 150, 400) * .003)[..., None]
    rgh = rough + fbm(seed + 4, 3, 3) * .03 + band(seed + 5, 60, 150) * .01
    finish(name, col, hexc, rgh, rough, 0, None, h, .3)


def ceramic():
    h = fbm(51, 2, 3) * .6 + band(52, 30, 80) * .05
    col = solid('F4F1EA') * (1 + fbm(53, 2, 3) * .008)[..., None]
    rgh = .2 + fbm(54, 3, 3) * .02
    finish('ceramic_white', col, 'F4F1EA', rgh, .2, 0, None, h, .15)


def door_paint():
    u, v = grid()
    strokes = band(61, 30, 120, sy=12)  # vertical brush strokes
    grain_t = u * 40 + band(62, 1.5, 4, sy=4) * 1.5
    grain = sstep(.7, .95, grain_t - np.floor(grain_t))
    fade = np.clip(fbm(63, 2, 4) * .5, -1, 1)
    col = solid('1D8283') * (1 + strokes * .012 + fade * .015 - grain * .015)[..., None]
    col = lerp(col, hex3('5FA5A0'), np.clip(fade, 0, 1) * .07)  # sun-bleached patches
    h = strokes * .25 - grain * .35 + band(64, 80, 200) * .05
    rgh = .5 + strokes * .02 + np.clip(fade, 0, 1) * .08
    finish('paint_door_teal', col, '1D8283', rgh, .5, 0, None, h, .6)


def stucco():
    u, v = grid()
    knock = band(71, 18, 45)
    flat = sstep(.15, .45, knock)  # knock-down plateaus
    h = flat * 1.0 + fbm(72, 30, 3) * .25 + band(73, 200, 450) * .12
    fade = fbm(74, 1.5, 4)
    faded = hex3('E4A27A')
    col = solid('CD7342')
    col = lerp(col, faded, np.clip(fade * .4 + .25, 0, 1) * .4)
    col = lerp(col, hex3('A9532E'), np.clip(-fade - .6, 0, 1) * .3)  # weather streak darker
    streak = band(75, 2, 6, sy=10)  # vertical run-off streaks
    col = col * (1 - np.clip(streak - 1, 0, 1) * .05)[..., None]
    ao = cavity_ao(h, 5, .45, .6)
    col = col * (.75 + .25 * ao)[..., None] * (1 + band(76, 250, 500) * .02)[..., None]
    rgh = .85 + (1 - flat) * .05 + np.clip(fade, 0, 1) * .03
    finish('stucco_terracotta', col, 'CD7342', rgh, .85, 0, ao, h, 2.2)


def paper():
    f = band(81, 150, 450, sx=3) * .6 + band(82, 150, 450, sy=3) * .4
    h = f * .2 + fbm(83, 4, 3) * .4
    col = solid('FBF5E8') * (1 + f * .008 + fbm(84, 3, 3) * .008)[..., None]
    rgh = .8 + band(85, 4, 10) * .02
    finish('paper_white', col, 'FBF5E8', rgh, .8, 0, None, h, .25)


def cardboard():
    u, v = grid()
    flute = np.cos(v * 2 * np.pi * 128) * .5 + .5  # 8 mm corrugation pitch
    fibres = band(91, 80, 300, sx=8)
    r = rng(92); s = r.random((N, N))
    speck = blur((s < .006).astype(np.float32), .8) * 2
    lowc = fbm(93, 2, 4)
    col = solid('C99A62') * (1 + fibres * .03 + lowc * .01 + (flute - .5) * .05)[..., None]
    col = lerp(col, hex3('7E5C36'), np.clip(speck, 0, 1) * .5)
    col = lerp(col, hex3('D9B27E'), np.clip(lowc - .8, 0, 1) * .08)
    h = flute * .45 + fibres * .12
    rgh = .85 + fibres * .03 + lowc * .02
    finish('cardboard', col, 'C99A62', rgh, .85, 0, cavity_ao(h, 4, .2, .85), h, .8)


def rubber():
    h = band(101, 200, 500) * .3 + fbm(102, 4, 3) * .2
    col = solid('1E2324') * (1 + h * .06)[..., None]
    rgh = .8 + band(103, 40, 120) * .03
    finish('rubber_dark', col, '1E2324', rgh, .8, 0, None, h, .5)


def vinyl():
    n1 = band(111, 90, 180); n2 = band(112, 200, 400)
    crease = np.exp(-(n1 / .35) ** 2)  # network of creases (ridged noise)
    h = -crease * .8 + n2 * .1 + fbm(113, 3, 3) * .3
    col = solid('A8382A') * (1 - crease * .08 + fbm(114, 2, 3) * .02)[..., None]
    rgh = .45 + crease * .08 + fbm(115, 3, 3) * .03
    finish('vinyl_red', col, 'A8382A', rgh, .45, 0, cavity_ao(h, 2, .3, .8), h, 1.)


def flat(name, hexc, rough, metal_):
    save(name, solid(hexc), rough, metal_)


JOBS = {
    'wood_walnut': lambda: wood('wood_walnut', '6B4130', .55, 1, 34, '7E5039', '4A2B1E', .4),
    'wood_oak': lambda: wood('wood_oak', 'B97546', .5, 2, 26, 'C9864F', '91562F', .55),
    'laminate_cream': lambda: laminate('laminate_cream', 'F2E6CC', .35, 3, 'B9A27C', 'FFFDF6'),
    'laminate_teal': lambda: laminate('laminate_teal', '1F6E73', .4, 4, '124448', '6FA9A6', nstrength=.06, peel=False),
    'fabric_bedspread': bedspread,
    'linen_white': lambda: linen('linen_white', 'F6EFE2', .85, 5),
    'linen_used': lambda: linen('linen_used', 'CDBF9F', .9, 6, stains=1),
    'towel_white': lambda: towel('towel_white', 'FFF6E6', 7),
    'towel_teal': lambda: towel('towel_teal', '7FC1B4', 8),
    'carpet_motel': carpet,
    'metal_chrome': lambda: metal('metal_chrome', 'D8DCDD', .15, 9),
    'metal_brass': lambda: metal('metal_brass', 'C9A24A', .3, 10, tarnish='9C7A3C'),
    'metal_black': lambda: metal('metal_black', '2A2D31', .45, 11, brushed=.3, peel=.15),
    'plastic_beige': lambda: plastic('plastic_beige', 'D8CFB8', .45, 12),
    'plastic_black': lambda: plastic('plastic_black', '26282B', .4, 13),
    'plastic_teal': lambda: plastic('plastic_teal', '32575C', .45, 14),
    'plastic_red': lambda: plastic('plastic_red', 'B93F29', .4, 15),
    'plastic_gold': lambda: plastic('plastic_gold', 'E8A53C', .4, 16),
    'ceramic_white': ceramic,
    'mirror': lambda: flat('mirror', 'FFFFFF', .02, 1),
    'glass': lambda: flat('glass', 'BFD7DA', .05, 0),
    'screen_dark': lambda: flat('screen_dark', '1B2930', .2, 0),
    'bulb_frosted': lambda: plastic('bulb_frosted', 'FFF4DE', .35, 17),
    'paint_door_teal': door_paint,
    'stucco_terracotta': stucco,
    'paper_white': paper,
    'cardboard': cardboard,
    'lampshade_fabric': lampshade,
    'rubber_dark': rubber,
    'vinyl_red': vinyl,
}

if __name__ == '__main__':
    names = sys.argv[1:] or list(JOBS)
    for n in names:
        t = time.time(); JOBS[n](); print(f'   ({time.time() - t:.1f}s)')
