"""Unique (UV 0-1) textures for Last Stop Motel. All brands are invented. Usage: python -I unique.py [name ...]
Each is drawn on a canvas with the real-world aspect of its surface, at 2x, then resized to the output size."""
import sys, time, math
sys.path.insert(0, '/home/claude/art/scripts/materials')
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from texlib import *

FD = '/usr/share/fonts/truetype/'
SANS_B = FD + 'dejavu/DejaVuSans-Bold.ttf'
SANS = FD + 'dejavu/DejaVuSans.ttf'
COND_B = FD + 'liberation/LiberationSans-Bold.ttf'
COND_BI = FD + 'liberation/LiberationSans-BoldItalic.ttf'
SERIF_B = FD + 'dejavu/DejaVuSerif-Bold.ttf'
SERIF = FD + 'liberation/LiberationSerif-Regular.ttf'
HAND = FD + 'freefont/FreeSerifItalic.ttf'
MONO = FD + 'liberation/LiberationMono-Regular.ttf'


def C(h):
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def font(path, size):
    return ImageFont.truetype(path, int(size))


def fit_font(path, text, max_w, size):
    f = font(path, size)
    while f.getlength(text) > max_w and size > 6:
        size *= .95; f = font(path, size)
    return f


def ctext(d, xy, text, f, fill, anchor='mm', **kw):
    d.text(xy, text, font=f, fill=fill, anchor=anchor, **kw)


def arr(im):
    return np.asarray(im, np.float32) / 255


def paper_noise(seed, h, w, amt=.012):
    return (band(seed, 150, 400, n=h, w=w) * .6 + band(seed + 1, 3, 8, n=h, w=w) * .5) * amt


def handwrite(img, xy, text, size, ink, seed, slant=0):
    """Fake handwriting: per-glyph jitter in size, rotation and baseline. Draws onto RGB image `img`."""
    r = rng(seed); x, y = xy
    for ch in text:
        if ch == ' ':
            x += size * r.uniform(.28, .38); continue
        s = size * r.uniform(.92, 1.08)
        f = font(HAND, s)
        w = int(f.getlength(ch)) + int(s)
        g = Image.new('L', (w + 8, int(s * 1.6)), 0)
        ImageDraw.Draw(g).text((4, int(s * .3)), ch, font=f, fill=255, stroke_width=max(1, int(s / 28)), stroke_fill=255)
        g = g.rotate(r.uniform(-6, 6) + slant, resample=Image.BICUBIC, expand=False)
        col = Image.new('RGB', g.size, ink)
        img.paste(col, (int(x), int(y + r.uniform(-.06, .06) * s - s * .3)), g)
        x += f.getlength(ch) * r.uniform(.96, 1.04)
    return x


# ------------------------------------------------------------------ print_desert
def print_desert():
    W, H = 4096, 2620  # 136 x 87 cm canvas, output 2048x1024
    u, v = grid(H, W)
    # banded 70s sunset sky
    stops = [(0., '1F6E73'), (.1, '2F8580'), (.16, 'D99C86'), (.3, 'F3B98C'), (.44, 'F7C463'), (.58, 'F29A4E'), (.7, 'DC6A3C')]
    sky = np.zeros((H, W, 3), np.float32)
    for (a, ca), (b, cb) in zip(stops, stops[1:]):
        t = np.clip((v - a) / (b - a), 0, 1)
        m = (v >= a) & (v <= b)
        sky[m] = lerp(hex3(ca), hex3(cb), t[..., None])[m]
    sky[v > stops[-1][0]] = hex3(stops[-1][1])
    q = 9  # posterize the gradient into soft bands like a screen print
    sky = np.round(sky * q) / q * .7 + sky * .3
    col = sky
    # sun
    sx, sy, sr = .62, .6, .14
    d = np.sqrt(((u - sx) * W) ** 2 + ((v - sy) * H) ** 2) / (sr * H)
    col = lerp(col, hex3('FFE3A3'), 1 - sstep(.99, 1.01, d))
    col = lerp(col, hex3('FFF3D6'), (1 - sstep(.6, .62, d)) * .35)
    col = lerp(col, hex3('FFD58A'), np.exp(-((d - 1.0) / .5) ** 2) * (d > 1) * .25)
    # sun stripes (retro horizontal cut lines)
    for i, yy in enumerate((.645, .675, .7)):
        col = lerp(col, hex3('EE8A4A'), (d < 1.02) * (np.abs(v - yy) < .006 + i * .003) * .9)
    # layered mesas
    rr = rng(7)

    def mesa_profile(seed, base, tops):
        x = np.linspace(0, 1, W)
        y = np.full(W, base, np.float32)
        for (x0, x1, top) in tops:
            slope = .035 + rng(seed).uniform(0, .02)
            prof = top + np.clip(np.maximum(x0 - x, x - x1) / slope, 0, None) * (base - top) * .5
            y = np.minimum(y, np.clip(prof, top, base))
        n = np.interp(x, np.linspace(0, 1, 64), rng(seed).normal(0, 1, 64))
        return y + n * .004

    layers = [
        (11, .70, [(.05, .2, .58), (.34, .46, .6), (.78, .97, .56)], 'C9846E', 'D79A7E'),
        (12, .78, [(-.1, .12, .62), (.48, .7, .63), (.88, 1.1, .66)], 'B45A3A', 'C46B44'),
        (13, .86, [(.2, .38, .7), (.7, .82, .72)], '8E3F2C', '9E4A33'),
    ]
    for seed, base, tops, c0, c1 in layers:
        prof = mesa_profile(seed, base, tops)[None, :]
        m = sstep(-.0006, .0006, v - prof)
        shade = lerp(hex3(c1), hex3(c0), np.clip((v - prof) * 8, 0, 1))
        # vertical strata streaks on mesa faces
        strata = (np.sin(v * 160 + band(seed, 2, 8, n=H, w=W) * .8) > .6) * .06
        shade = shade * (1 - strata)[..., None]
        col = lerp(col, shade, m)
    # desert floor
    floor = lerp(hex3('C9784A'), hex3('8F4A2E'), np.clip((v - .86) / .14, 0, 1))
    col = lerp(col, floor, sstep(.859, .862, v))
    # foreground brush strokes on the floor
    col = col * (1 + (band(21, 6, 20, n=H, w=W, sx=6) * .03) * (v > .86))[..., None]
    img = Image.fromarray(to8(col))
    d = ImageDraw.Draw(img)
    # saguaro silhouette (left third) + small one on the right
    def saguaro(x, base, h, w, c, flip=1):
        r = w / 2
        d.rounded_rectangle([x - r, base - h, x + r, base + 20], r, fill=c)
        ax = x - flip * (r + w * .9)
        d.rounded_rectangle([ax - r * .8, base - h * .78, ax + r * .8, base - h * .38], r * .8, fill=c)
        d.rounded_rectangle([min(ax, x), base - h * .45, max(ax, x), base - h * .38 + r * .2], r * .5, fill=c)
        bx = x + flip * (r + w * .75)
        d.rounded_rectangle([bx - r * .75, base - h * .66, bx + r * .75, base - h * .3], r * .75, fill=c)
        d.rounded_rectangle([min(bx, x), base - h * .36, max(bx, x), base - h * .3 + r * .2], r * .5, fill=c)
    saguaro(int(.2 * W), int(.97 * H), int(.62 * H), int(.045 * W), C('2E2A24'))
    saguaro(int(.88 * W), int(.93 * H), int(.2 * H), int(.016 * W), C('5B3326'), -1)
    # little scrub bushes
    for i in range(14):
        x = rr.uniform(.02, .98) * W; y = rr.uniform(.88, .99) * H; s = rr.uniform(.008, .02) * W
        d.ellipse([x - s, y - s * .55, x + s, y + s * .3], fill=C('5E3A2A'))
    # soft painted border (print margin inside frame)
    col = arr(img)
    col = blur(col, 1.2)
    col = col * (1 + band(31, 60, 200, n=H, w=W) * .015)[..., None]
    mar = np.minimum(np.minimum(u, 1 - u) * W, np.minimum(v, 1 - v) * H)
    col = lerp(col, hex3('F4E6CC'), 1 - sstep(70, 74, mar))
    h = band(32, 200, 600, n=H, w=W) * .2 + band(33, 40, 120, n=H, w=W) * .3  # canvas grain
    col = soft_match(col, 'F0AE6A')
    save('print_desert', col, match_scalar(.6 + h * .02, .6), 0, None, h, .25, size=(2048, 1024))


def soft_match(col, hexc, k=1., w=None):
    """Shift the mean towards the target (additive, keeps contrast). w: optional 0..1 mask of pixels allowed to move."""
    t = hex3(hexc)
    w = np.ones(col.shape[:2], np.float32) if w is None else w
    for _ in range(3):
        m = col.reshape(-1, 3).mean(0, dtype=np.float64)
        col = np.clip(col + ((t - m) * k / max(w.mean(), 1e-3)) * w[..., None], 0, 1)
    return col


# ------------------------------------------------------------------ clipboard_sheet
def clipboard_sheet():
    W, H = 2048, 2650  # letter-ish portrait sheet (0.77:1), output 1024x1024
    img = Image.new('RGB', (W, H), C('FFF5D8')); d = ImageDraw.Draw(img)
    navy = C('163845'); teal = C('1F6E73'); rust = C('B93F29'); grey = C('8C8A84')
    top = 330  # clip area
    d.rectangle([110, top, W - 110, top + 250], fill=teal)
    ctext(d, (W / 2, top + 125), 'ROOM INSPECTION', fit_font(SANS_B, 'ROOM INSPECTION', W - 320, 160), C('FFEECE'))
    f = font(SANS_B, 74); fs = font(SANS, 62)
    y = top + 360
    d.text((130, y), 'ROOM', font=f, fill=navy, anchor='ls'); d.line([380, y + 10, 900, y + 10], fill=navy, width=6)
    d.text((1000, y), 'DATE', font=f, fill=navy, anchor='ls'); d.line([1240, y + 10, W - 130, y + 10], fill=navy, width=6)
    img_after = []
    y += 200
    items = ['Bed', 'Trash', 'Vanity', 'Towels & soap']
    fb = font(SANS_B, 118)
    for i, it in enumerate(items):
        yy = y + i * 300
        d.rounded_rectangle([140, yy - 110, 300, yy + 50], 18, outline=navy, width=16)
        d.text((380, yy), it, font=fb, fill=navy, anchor='ls')
        d.line([380, yy + 60, W - 140, yy + 60], fill=grey, width=5)
    yy = y + 4 * 300 - 40
    d.text((140, yy), 'NOTES', font=f, fill=navy, anchor='ls')
    for k in range(2):
        d.line([140, yy + 110 + k * 120, W - 140, yy + 110 + k * 120], fill=grey, width=5)
    d.text((W / 2, H - 90), 'LAST STOP MOTEL  ·  HOUSEKEEPING', font=font(SANS_B, 58), fill=rust, anchor='ms')
    col = arr(img)
    col = col * (1 + paper_noise(41, H, W))[..., None]
    col = blur(col, .6)
    ink = 1 - arr(img.convert('L'))
    h = band(42, 200, 600, n=H, w=W) * .15 - blur(ink, 1.5) * .3
    col = soft_match(col, 'FFF1CC')
    save('clipboard_sheet', col, match_scalar(.8 + band(43, 3, 8, n=H, w=W) * .02 - ink * .1, .8), 0, None, h, .3,
         size=(1024, 1024))


# ------------------------------------------------------------------ ledger_page
def ledger_page():
    W, H = 3584, 2048  # open book 56 x 32 cm (1.75:1), output 1024x1024
    u, v = grid(H, W)
    paper = hex3('FFF1D4')
    col = np.broadcast_to(paper, (H, W, 3)).copy()
    gx = np.abs(u - .5) * W  # distance from gutter in px
    col = col * (1 - .22 * np.exp(-(gx / 90) ** 2) - .05 * np.exp(-(gx / 400) ** 2))[..., None]
    edge = np.minimum(np.minimum(u, 1 - u) * W, np.minimum(v, 1 - v) * H)
    col = lerp(col, hex3('C9A97A'), 1 - sstep(0, 26, edge))  # page block edge
    col = col * (1 + paper_noise(51, H, W, .015))[..., None]
    img = Image.fromarray(to8(col)); d = ImageDraw.Draw(img)
    blue = C('7FA3B8'); red = C('C0503A'); navy = C('163845')
    L0, R0 = 150, W // 2 + 110  # page left edges
    pw = W // 2 - 260
    ruled_top, step, nrows = 420, 118, 13
    for px in (L0, R0):
        for k in range(nrows + 1):
            yy = ruled_top + k * step
            d.line([px, yy, px + pw, yy], fill=blue, width=5)
        # column rules: date | name | room | paid
        for cx in (230, 1180, 1420):
            d.line([px + cx, ruled_top - 110, px + cx, ruled_top + nrows * step], fill=red, width=6)
        d.line([px, ruled_top - 4, px + pw, ruled_top - 4], fill=red, width=7)
        hf = font(COND_B, 58)
        for cx0, cx1, t in ((0, 230, 'DATE'), (230, 1180, 'GUEST NAME'), (1180, 1420, 'ROOM'), (1420, pw, 'PAID')):
            ctext(d, (px + (cx0 + cx1) / 2, ruled_top - 50), t, hf, navy)
    ctext(d, (L0 + pw / 2, 180), 'GUEST REGISTER', font(SERIF_B, 120), navy)
    ctext(d, (R0 + pw / 2, 190), 'Last Stop Motel', font(HAND, 110), C('6B4130'))
    entries = [('6/12', 'Dale Huckaby', '104', 'cash'), ('6/12', 'R. & J. Ortega', '101', 'paid'),
               ('6/13', 'Marvin Petty', '107', 'cash'), ('6/13', 'Lou Ann Fisk', '102', 'paid'),
               ('6/14', 'T. Whitcomb', '105', 'cash'), ('6/14', 'Gus & Fern Albee', '103', 'paid'),
               ('6/15', 'Wendell Crane', '106', 'cash')]
    inks = [C('1E3A6E'), C('22252A'), C('1E3A6E'), C('3A2F6B')]
    for i, (dt, nm, rm, pd) in enumerate(entries):
        px = L0 if i < 5 else R0; row = i if i < 5 else i - 5
        yy = ruled_top + row * step + 18
        ink = inks[i % 4]; s = 84
        handwrite(img, (px + 25, yy), dt, s, ink, 100 + i)
        handwrite(img, (px + 270, yy), nm, s, ink, 200 + i)
        handwrite(img, (px + 1235, yy), rm, s, ink, 300 + i)
        handwrite(img, (px + 1450, yy), pd, s * .9, ink, 400 + i)
    col = arr(img)
    ink = np.clip(1 - arr(img.convert('L')) / .75, 0, 1)
    h = band(52, 200, 600, n=H, w=W) * .12 - np.exp(-(gx / 90) ** 2) * 6 - (1 - sstep(0, 26, edge)) * 2
    col = soft_match(col, 'FCEBC9')
    save('ledger_page', col, match_scalar(.8 + band(53, 3, 8, n=H, w=W) * .02, .8), 0, None, h, .3, size=(1024, 1024))


# ------------------------------------------------------------------ keytag_101
def keytag_101():
    S = 2048
    u, v = grid(S)
    dia = np.abs(u - .5) + np.abs(v - .5)  # diamond distance, 0.5 = tag outline
    orange = hex3('D85E37'); cream = hex3('FFEECE')  # ~10% lower value than phase 0 (review P1-2)
    col = np.broadcast_to(orange, (S, S, 3)).copy()
    col = col * (1 + band(61, 2, 6, n=S) * .007)[..., None]
    groove = (1 - sstep(.004, .007, np.abs(dia - .455)))  # inset border line
    col = lerp(col, cream, groove)
    img = Image.fromarray(to8(col)); d = ImageDraw.Draw(img)
    cr = C('FFEECE')
    ctext(d, (S / 2, S * .45), '101', font(SANS_B, S * .25), cr)
    f2 = fit_font(SANS_B, 'LAST STOP MOTEL', S * .56, S * .062)
    ctext(d, (S / 2, S * .585), 'LAST STOP MOTEL', f2, cr)
    f3 = fit_font(SANS, 'DROP IN ANY MAILBOX', S * .30, S * .03)
    ctext(d, (S / 2, S * .665), 'DROP IN ANY MAILBOX', f3, cr)
    ctext(d, (S / 2, S * .7), 'POSTAGE GUARANTEED', f3, cr)
    # brass grommet for the key ring
    gx, gy, ro, ri = S / 2, S * .2, S * .055, S * .03
    d.ellipse([gx - ro, gy - ro, gx + ro, gy + ro], fill=C('C9A24A'))
    d.ellipse([gx - ri, gy - ri, gx + ri, gy + ri], fill=C('3A2A20'))
    col = arr(img)
    textm = np.clip((arr(img.convert('L')) - .55) / .3, 0, 1) * (1 - groove) * (dia < .445)
    gd = np.sqrt(((u - .5) * S) ** 2 + ((v - .2) * S) ** 2)
    grom = (gd < ro) & (gd > ri)
    h = -blur(textm + groove, 2) * 1.5 + grom * 2. - (gd < ri) * 3 + band(62, 100, 300, n=S) * .05
    metal = np.where(grom, 1., 0.).astype(np.float32)
    rgh = np.where(grom, .3, .4 + textm * .1).astype(np.float32)
    col = soft_match(col, 'D75A35')
    save('keytag_101', col, match_scalar(rgh, .4), metal, None, h, 1.5, size=(1024, 1024))


# ------------------------------------------------------------------ soda_label
def soda_label():
    W, H = 2048 * 2, 1024 * 2  # authored 2:1 (circumference x height), output squashed to 1024x1024
    u, v = grid(H, W)
    red = hex3('C2452B'); cream = hex3('FFEECE'); gold = hex3('F7B451'); silver = hex3('C9CDD0'); dk = hex3('7E2A1C')
    col = np.broadcast_to(red, (H, W, 3)).copy()
    # silver rims top & bottom (bare aluminium)
    rim = (v < .045) | (v > .955)
    # cream wave band
    wave = .5 + .06 * np.sin(u * 2 * np.pi * 2)
    band_m = (np.abs(v - wave) < .12)
    col = lerp(col, hex3('A93A25'), sstep(.12, .115, np.abs(v - wave)))  # darker red band behind the logo
    col = lerp(col, gold, (np.abs(np.abs(v - wave) - .14) < .01).astype(np.float32))
    # thin stripes near rims
    for y0 in (.085, .915):
        col = lerp(col, gold, (np.abs(v - y0) < .008).astype(np.float32))
    col[rim] = silver
    img = Image.fromarray(to8(col)); d = ImageDraw.Draw(img)
    fb = fit_font(COND_BI, 'DESERT FIZZ', W * .4, H * .15)
    for cx in (.25, .75):
        x = cx * W; y = (.5 + .06 * math.sin(cx * 2 * math.pi * 2)) * H
        ctext(d, (x, y - H * .02), 'DESERT FIZZ', fb, C('FFEECE'), stroke_width=10,
              stroke_fill=tuple(int(c * 255) for c in dk))
        ctext(d, (x, y + H * .055), 'SPARKLING  PRICKLY PEAR SODA', fit_font(SANS_B, 'SPARKLING  PRICKLY PEAR SODA', W * .26, H * .032), C('F7B451'))
        # sun badge above the band
        sx, sy, r = x, H * .19, H * .07
        d.ellipse([sx - r, sy - r, sx + r, sy + r], fill=C('F7B451'))
        for k in range(3):
            yy = sy + r * (.2 + k * .25)
            d.rectangle([sx - r, yy, sx + r, yy + r * .09], fill=C('C2452B'))
    for cx in (0., .5, 1.):
        ctext(d, (cx * W, H * .83), '12 FL OZ  ·  355 mL', font(SANS_B, H * .04), C('FFEECE'))
    col = arr(img)
    metal = np.where(rim, 1., .62).astype(np.float32)
    rgh = np.where(rim, .22, .32).astype(np.float32) + band(71, 200, 600, n=H, w=W, sx=8) * .02
    h = (np.abs(v - .045) < .004) * -2. + (np.abs(v - .955) < .004) * -2. + band(72, 200, 600, n=H, w=W, sx=8) * .05
    redm = (np.minimum(np.abs(col - hex3('C2452B')).sum(-1), np.abs(col - hex3('A93A25')).sum(-1)) < .12).astype(np.float32)
    col = soft_match(col, 'BC462C', w=redm)
    save('soda_label', col, match_scalar(rgh, .3), match_scalar(metal, .6), None, h, .6, size=(1024, 1024))


# ------------------------------------------------------------------ takeout_print
def takeout_print():
    S = 2048
    u, v = grid(S)
    col = np.broadcast_to(hex3('FBEBD6'), (S, S, 3)).copy()
    col = col * (1 + paper_noise(81, S, S, .018) + band(82, 100, 300, n=S, sx=4) * .008)[..., None]
    # grease stains soaked through the lid (review P2-5): translucent amber body with a darker tide line
    wob = band(83, 3, 6, n=S) * .12
    gd = np.sqrt((u - .76) ** 2 + ((v - .78) * 1.2) ** 2) / .13 + wob
    col = lerp(col, hex3('C99A5E'), (1 - sstep(.6, 1, gd)) * .62)
    col = lerp(col, hex3('A9773F'), np.exp(-((gd - .95) / .06) ** 2) * .55)
    gd2 = np.sqrt(((u - .2) * 1.3) ** 2 + (v - .22) ** 2) / .09 + wob
    col = lerp(col, hex3('CFA468'), (1 - sstep(.6, 1, gd2)) * .5)
    col = lerp(col, hex3('B0834A'), np.exp(-((gd2 - .95) / .07) ** 2) * .4)
    img = Image.fromarray(to8(col)); d = ImageDraw.Draw(img)
    rust = C('B93F29'); teal = C('1F6E73'); gold = C('F7B451')
    # checker border stripe top and bottom (diner style)
    sq = S // 32
    for yb in (S * .04, S * .96 - sq):
        for i in range(32):
            if i % 2 == 0:
                d.rectangle([i * sq, yb, i * sq + sq, yb + sq], fill=rust)
        d.line([0, yb - 14, S, yb - 14], fill=rust, width=6); d.line([0, yb + sq + 14, S, yb + sq + 14], fill=rust, width=6)
    # badge: sun over mesa in a circle
    cx, cy, R = S / 2, S * .38, S * .2
    d.ellipse([cx - R, cy - R, cx + R, cy + R], fill=teal)
    d.ellipse([cx - R * .88, cy - R * .88, cx + R * .88, cy + R * .88], fill=C('FBEBD6'))
    r2 = R * .4
    d.ellipse([cx - r2, cy - R * .45 - r2, cx + r2, cy - R * .45 + r2], fill=gold)
    d.polygon([(cx - R * .88, cy + R * .25), (cx - R * .55, cy + R * .25), (cx - R * .42, cy - R * .12), (cx + R * .05, cy - R * .12),
               (cx + R * .18, cy + R * .1), (cx + R * .35, cy + R * .1), (cx + R * .45, cy - R * .02), (cx + R * .7, cy - R * .02),
               (cx + R * .88, cy + R * .25), (cx + R * .88, cy + R * .88), (cx - R * .88, cy + R * .88)], fill=rust)
    # re-cut the circle edge: restore the background outside the inner disc, then redraw the ring
    ring = Image.new('L', (S, S), 255); ImageDraw.Draw(ring).ellipse([cx - R * .88, cy - R * .88, cx + R * .88, cy + R * .88], fill=0)
    ring.paste(0, (0, 0, S, int(cy - R * 1.2))); ring.paste(0, (0, int(cy + R * 1.2), S, S))
    img.paste(Image.fromarray(to8(col)), (0, 0), ring)
    d.ellipse([cx - R, cy - R, cx + R, cy + R], outline=teal, width=int(R * .12))
    ctext(d, (S / 2, S * .69), 'MESA GRILL', fit_font(SERIF_B, 'MESA GRILL', S * .8, S * .15), rust)
    ctext(d, (S / 2, S * .79), 'BURGERS  ·  FRIES  ·  SHAKES', fit_font(SANS_B, 'BURGERS  ·  FRIES  ·  SHAKES', S * .72, S * .05), teal)
    ctext(d, (S / 2, S * .855), 'OPEN LATE ON THE OLD HIGHWAY', fit_font(SANS, 'OPEN LATE ON THE OLD HIGHWAY', S * .56, S * .035), teal)
    col = arr(img)
    # slight ink misregistration softness
    col = blur(col, 1.)
    h = band(84, 150, 400, n=S) * .15 + band(85, 30, 80, n=S, sx=6) * .1
    col = soft_match(col, 'F7E1C8', .5)
    save('takeout_print', col, match_scalar(.8 + band(86, 3, 8, n=S) * .02 - (1 - sstep(.6, 1, gd)) * .3 - (1 - sstep(.6, 1, gd2)) * .25, .8), 0, None, h, .3,
         size=(1024, 1024))


# ------------------------------------------------------------------ plaque_front_desk
def plaque_front_desk():
    W, H = 3072, 1024  # plaque authored 3:1, output 1024x1024
    u, v = grid(H, W)
    ex = np.minimum(u, 1 - u) * W; ey = np.minimum(v, 1 - v) * H
    e = np.minimum(ex, ey)  # px from plaque edge
    bev = 60
    hb = np.clip(e / bev, 0, 1); hb = np.sin(hb * np.pi / 2)  # rounded bevel height
    teal = hex3('1A6262')
    col = np.broadcast_to(teal, (H, W, 3)).copy()
    # bevel shading baked lightly (light from top-left)
    gy = np.where(v < .5, 1, -1) * (ey < ex) * (e < bev)
    gx = np.where(u < .5, 1, -1) * (ex <= ey) * (e < bev)
    shade = (gy * .55 + gx * .3) * (1 - hb)
    col = col * (1 + shade * .35)[..., None]
    col = col * (1 + band(91, 2, 6, n=H, w=W) * .015 + band(92, 100, 300, n=H, w=W) * .006)[..., None]
    img = Image.fromarray(to8(col)); d = ImageDraw.Draw(img)
    cream = C('FFEECE')
    inset = 120
    d.rounded_rectangle([inset, inset, W - inset, H - inset], 40, outline=cream, width=14)
    f = fit_font(SERIF_B, 'FRONT DESK', W * .68, H * .42)
    ctext(d, (W / 2 + 4, H / 2 + 8), 'FRONT DESK', f, C('0E3B3B'))  # tiny drop shadow under raised letters
    ctext(d, (W / 2, H / 2), 'FRONT DESK', f, cream)
    for x in (inset + 150, W - inset - 150):  # diamond ornaments
        r = 55; d.polygon([(x, H / 2 - r), (x + r, H / 2), (x, H / 2 + r), (x - r, H / 2)], fill=C('F7B451'))
    col = arr(img)
    lum = arr(img.convert('L'))
    letters = np.clip((lum - .45) / .3, 0, 1) * (e > bev)
    h = hb * 30 + blur(letters, 2) * 3 + band(93, 100, 300, n=H, w=W) * .05
    rgh = .4 - letters * .08 + band(94, 3, 8, n=H, w=W) * .02
    col = soft_match(col, '165959', .9)
    save('plaque_front_desk', col, match_scalar(rgh, .4), 0, None, h, .5, size=(1024, 1024))


# ------------------------------------------------------------------ screen_tv
def screen_tv():
    """Room_TV glass (review P2-6): not flat black. Dark teal-grey picture tube with a faint warm window
    reflection sweeping from the upper left, a soft lower-right falloff and darker corners. UV 0-1 over the
    visible glass (authored 16:9-ish 1.32 x 0.70 m, output 1024x1024)."""
    W, H = 2640, 1400
    u, v = grid(H, W)
    base = hex3('1B2629'); warm = hex3('4A3E34'); cool = hex3('24363A')
    t = np.clip((u * .62 + (1 - v) * .38), 0, 1)  # 0 lower-left .. 1 upper-right, mixed with height
    col = lerp(base[None, None, :] * np.ones((H, W, 1), np.float32), cool, sstep(.2, .9, 1 - v) * .5)
    # broad warm reflection band from the upper left (a lamp-lit room on old glass), soft and low contrast
    b = np.exp(-(((u * 1.0 - (1 - v) * .55) - .12) / .22) ** 2) * sstep(.0, .5, 1 - v)
    col = lerp(col, warm, b * .55)
    # thin secondary streak
    b2 = np.exp(-(((u - (1 - v) * .55) - .42) / .035) ** 2) * sstep(.2, .7, 1 - v)
    col = lerp(col, hex3('3C3A36'), b2 * .35)
    # corner darkening like a tube face
    ex = np.abs(u - .5) * 2; ey = np.abs(v - .5) * 2
    vig = np.clip((ex ** 4 + ey ** 4) ** .5, 0, 1)
    col = col * (1 - .35 * vig)[..., None]
    col = col * (1 + band(101, 200, 600, n=H, w=W) * .01)[..., None]
    col = soft_match(col, '202A2D', .8)
    rgh = .12 + band(102, 3, 8, n=H, w=W) * .01
    save('screen_tv', col, match_scalar(rgh, .12), 0, None, None, 1., size=(1024, 1024))


JOBS = {f.__name__: f for f in (print_desert, clipboard_sheet, ledger_page, keytag_101, soda_label, takeout_print,
                                 plaque_front_desk, screen_tv)}
if __name__ == '__main__':
    for n in sys.argv[1:] or list(JOBS):
        t = time.time(); JOBS[n](); print(f'   ({time.time() - t:.1f}s)')
