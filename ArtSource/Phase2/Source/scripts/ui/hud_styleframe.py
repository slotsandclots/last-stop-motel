"""HUD style frame for Last Stop Motel (desk check-in moment). Pillow only.
Run: /home/claude/bvenv/bin/python -I /home/claude/art/scripts/ui/hud_styleframe.py
Writes ui/hud_styleframe.png (1920x1080) and ui/icons_sheet.png. All drawing at 2x, then downsampled."""
import math
from PIL import Image, ImageDraw, ImageFilter, ImageFont

UI = '/home/claude/art/phase0/ui'
FONTS = UI + '/fonts'
BG = '/mnt/project-files/CheckIn.png'
W, H, S = 1920, 1080, 2  # S = supersample

C = dict(navy='#08202A', navy2='#0F3340', navy3='#164252', line='#24566A', cream='#FFEECE', cream2='#E9D9B8',
         muted='#9DB5B8', gold='#F7B451', gold_hi='#FFD27A', gold_lo='#C9832C', mint='#6FD8B2', mint_d='#1F6E5E',
         rust='#EE7D5F', rust_d='#B93F29', teal='#1D8283', shadow=(0, 0, 0, 120))


def rgba(c, a=255):
    if isinstance(c, tuple): return c if len(c) == 4 else c + (a,)
    c = c.lstrip('#'); return (int(c[0:2], 16), int(c[2:4], 16), int(c[4:6], 16), a)


def font(fam, w, px):
    f = {'oswald': 'Oswald', 'barlow': 'BarlowCondensed'}[fam]
    return ImageFont.truetype(f'{FONTS}/{f}-{w}.ttf', int(px * S))


def s(*v): return [int(x * S) for x in v]


def text(d, xy, t, f, fill, anchor='la', track=0.0):
    """Draw text at 1x coordinates; track = letter spacing in em (for caps labels)."""
    x, y = xy[0] * S, xy[1] * S
    if not track:
        d.text((x, y), t, font=f, fill=rgba(fill), anchor=anchor); return d.textlength(t, font=f) / S
    sp = track * f.size
    total = sum(d.textlength(ch, font=f) for ch in t) + sp * (len(t) - 1)
    if anchor[0] == 'r': x -= total
    elif anchor[0] == 'm': x -= total / 2
    for ch in t:
        d.text((x, y), ch, font=f, fill=rgba(fill), anchor='l' + anchor[1]); x += d.textlength(ch, font=f) + sp
    return total / S


def tw(d, t, f, track=0.0):
    return (d.textlength(t, font=f) + track * f.size * (len(t) - 1)) / S


LAYER = {}


def rrect(d, box, r, fill=None, outline=None, width=0):
    """Rounded rect; translucent fills/outlines are alpha-blended over what is already drawn."""
    f = rgba(fill) if fill else None; o = rgba(outline) if outline else None
    if (f and f[3] < 255) or (o and o[3] < 255):
        lay = LAYER['L']; x0, y0, x1, y1 = s(*box); pad = 2
        tmp = Image.new('RGBA', (x1 - x0 + 2 * pad, y1 - y0 + 2 * pad), (0, 0, 0, 0))
        ImageDraw.Draw(tmp).rounded_rectangle((pad, pad, x1 - x0 + pad, y1 - y0 + pad), radius=r * S, fill=f, outline=o, width=int(width * S))
        lay.alpha_composite(tmp, (x0 - pad, y0 - pad)); return
    d.rounded_rectangle(s(*box), radius=r * S, fill=f, outline=o, width=int(width * S))


def drop_shadow(layer, box, r, off=(0, 8), blur=18, alpha=120):
    sh = Image.new('RGBA', layer.size, (0, 0, 0, 0)); sd = ImageDraw.Draw(sh)
    sd.rounded_rectangle(s(box[0] + off[0], box[1] + off[1], box[2] + off[0], box[3] + off[1]), radius=r * S, fill=(0, 0, 0, alpha))
    sh = sh.filter(ImageFilter.GaussianBlur(blur * S)); layer.alpha_composite(sh)


def panel(layer, box, accent='top', alpha=238):
    drop_shadow(layer, box, 16)
    d = ImageDraw.Draw(layer)
    rrect(d, box, 16, fill=rgba(C['navy'], alpha), outline=C['line'], width=2)
    x0, y0, x1, y1 = box
    if accent == 'top':
        d.rounded_rectangle(s(x0, y0, x1, y0 + 14), radius=16 * S, fill=rgba(C['gold']))
        d.rectangle(s(x0 + 1, y0 + 7, x1 - 1, y0 + 14), fill=rgba(C['navy'], alpha))
        d.rectangle(s(x0 + 1, y0 + 6, x1 - 1, y0 + 8), fill=rgba(C['gold']))
    elif accent == 'left':
        d.rounded_rectangle(s(x0, y0, x0 + 16, y1), radius=16 * S, fill=rgba(C['gold']))
        d.rectangle(s(x0 + 8, y0 + 1, x0 + 16, y1 - 1), fill=rgba(C['navy'], alpha))
        d.rectangle(s(x0 + 6, y0 + 1, x0 + 8, y1 - 1), fill=rgba(C['gold']))
    return d


# ------------------------------------------------------------------ icons (drawn in a unit box 0..1)
def icon(name, size, col, bg=None):
    """Returns an RGBA icon image size x size (at 1x), drawn at 8x then downsampled."""
    k = 8; n = size * k; im = Image.new('RGBA', (n, n), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    P = lambda *v: [int(x * n) for x in v]
    c = rgba(col); hole = rgba(bg) if bg else (0, 0, 0, 0)
    lw = max(1, int(n * .09))
    if name == 'cash':  # coin with $ notch: gold disc, inner ring, S-bar
        d.ellipse(P(.06, .06, .94, .94), fill=c); d.ellipse(P(.17, .17, .83, .83), outline=hole, width=int(n * .05))
        d.rounded_rectangle(P(.46, .24, .54, .76), radius=int(n * .03), fill=hole)
        d.arc(P(.32, .30, .66, .52), 90, 340, fill=hole, width=int(n * .08)); d.arc(P(.34, .48, .68, .70), 270, 160, fill=hole, width=int(n * .08))
    elif name == 'day':  # sun: disc + 8 rays
        d.ellipse(P(.29, .29, .71, .71), fill=c)
        for i in range(8):
            a = i * math.pi / 4; cx, cy = .5 + .36 * math.cos(a), .5 + .36 * math.sin(a)
            d.line(P(.5 + .26 * math.cos(a), .5 + .26 * math.sin(a), cx + .08 * math.cos(a), cy + .08 * math.sin(a)), fill=c, width=int(n * .085))
    elif name == 'star':
        pts = []
        for i in range(10):
            r = .46 if i % 2 == 0 else .2; a = -math.pi / 2 + i * math.pi / 5
            pts.append((n * (.5 + r * math.cos(a)), n * (.53 + r * math.sin(a))))
        d.polygon(pts, fill=c)
    elif name == 'room':  # key with round bow
        d.ellipse(P(.06, .18, .46, .58), fill=c); d.ellipse(P(.17, .29, .35, .47), fill=hole)
        d.rectangle(P(.40, .33, .94, .43), fill=c); d.rectangle(P(.74, .43, .82, .60), fill=c); d.rectangle(P(.86, .43, .94, .54), fill=c)
    elif name == 'bag':  # suitcase
        d.rounded_rectangle(P(.36, .12, .64, .30), radius=int(n * .06), outline=c, width=int(n * .07))
        d.rounded_rectangle(P(.08, .27, .92, .86), radius=int(n * .1), fill=c)
        d.rectangle(P(.08, .50, .92, .55), fill=hole); d.rectangle(P(.44, .46, .56, .60), fill=c)
    elif name == 'sheets':  # folded linen stack
        for i, y in enumerate((.58, .38, .18)):
            d.rounded_rectangle(P(.1, y, .9, y + .2), radius=int(n * .07), fill=c)
            d.rectangle(P(.1, y + .14, .9, y + .16), fill=hole)
        d.rectangle(P(.62, .18, .7, .78), fill=hole)
    elif name == 'cleaner':  # spray bottle
        d.rounded_rectangle(P(.28, .42, .72, .94), radius=int(n * .1), fill=c)
        d.rectangle(P(.40, .28, .60, .44), fill=c); d.polygon(P(.26, .10, .66, .10, .66, .30, .26, .30), fill=c)
        d.polygon(P(.66, .14, .84, .18, .66, .24), fill=c); d.line(P(.30, .30, .22, .48), fill=c, width=int(n * .06))
        d.rectangle(P(.36, .58, .64, .74), fill=hole)
        for y in (.08, .2, .32): d.ellipse(P(.88, y, .94, y + .06), fill=c)
    elif name == 'towels':  # two rolled/folded towels hanging
        d.rounded_rectangle(P(.06, .12, .94, .24), radius=int(n * .05), fill=c)
        d.rounded_rectangle(P(.14, .24, .48, .88), radius=int(n * .06), fill=c); d.rounded_rectangle(P(.52, .24, .86, .76), radius=int(n * .06), fill=c)
        d.rectangle(P(.14, .72, .48, .76), fill=hole); d.rectangle(P(.52, .60, .86, .64), fill=hole)
    elif name == 'delivery':  # box with tape
        d.polygon(P(.5, .08, .92, .28, .5, .48, .08, .28), fill=c)
        d.polygon(P(.08, .32, .48, .52, .48, .94, .08, .74), fill=c); d.polygon(P(.52, .52, .92, .32, .92, .74, .52, .94), fill=c)
        d.line(P(.29, .18, .71, .38), fill=hole, width=int(n * .07))
    elif name == 'goal':  # flag on pole
        d.rectangle(P(.14, .08, .22, .94), fill=c); d.polygon(P(.22, .10, .88, .26, .22, .52), fill=c)
        d.ellipse(P(.08, .86, .28, .98), fill=c)
    elif name == 'quiet':  # crescent moon
        d.ellipse(P(.1, .1, .9, .9), fill=c); d.ellipse(P(.32, .0, 1.08, .74), fill=hole)
    elif name == 'mouse':
        d.rounded_rectangle(P(.24, .06, .76, .94), radius=int(n * .26), outline=c, width=int(n * .07))
        d.line(P(.5, .06, .5, .42), fill=c, width=int(n * .06)); d.line(P(.24, .42, .76, .42), fill=c, width=int(n * .06))
        d.pieslice(P(.5, .06, 1.02, .78), 180, 270, fill=c)
    elif name == 'person':
        d.ellipse(P(.32, .06, .68, .42), fill=c); d.pieslice(P(.12, .48, .88, 1.24), 180, 360, fill=c)
    return im.resize((size, size), Image.LANCZOS)


def paste_icon(layer, name, xy, size, col, bg=None):
    ic = icon(name, size * S, col, bg); layer.alpha_composite(ic, (int(xy[0] * S), int(xy[1] * S)))


def sparkle(d, cx, cy, r, col):
    pts = []
    for i in range(8):
        rr = r if i % 2 == 0 else r * .28; a = -math.pi / 2 + i * math.pi / 4
        pts.append(((cx + rr * math.cos(a)) * S, (cy + rr * math.sin(a)) * S))
    d.polygon(pts, fill=rgba(col))


# ------------------------------------------------------------------ frame
def build(out=UI + '/hud_styleframe.png', variant=2):
    bg = Image.open(BG).convert('RGB').resize((W, H), Image.LANCZOS)
    # Knock back the old baked-in panels so no old text peeks out behind the new ones.
    for box in ((994, 64, 1864, 1020), (85, 712, 918, 935)):
        reg = bg.crop(box).filter(ImageFilter.GaussianBlur(22))
        reg = Image.blend(reg, Image.new('RGB', reg.size, (8, 32, 42)), .55); bg.paste(reg, box)
    base = bg.convert('RGBA')
    L = Image.new('RGBA', (W * S, H * S), (0, 0, 0, 0)); LAYER['L'] = L

    # ---------------- top-left status (Arrival panel, re-laid for the desk view)
    bx = (36, 30, 706, 196)
    d = panel(L, bx, accent='left')
    paste_icon(L, 'day', (68, 50), 30, C['gold'])
    text(d, (106, 49), 'DAY 01', font('oswald', 600, 26), C['gold'], track=.06)
    text(d, (196, 52), 'LAST STOP MOTEL', font('oswald', 500, 21), C['muted'], track=.12)
    paste_icon(L, 'goal', (70, 92), 24, C['cream'])
    text(d, (104, 88), 'Check in your first guest', font('barlow', 600, 30), C['cream'])
    # room chips
    chips = [('101', 'DIRTY', C['rust']), ('102', 'DIRTY', C['rust']), ('103', 'READY', C['mint']), ('104', 'IN USE', C['muted'])]
    x = 68
    for num, st, col in chips:
        w = 138; rrect(d, (x, 136, x + w, 176), 9, fill=rgba(C['navy2']), outline=col, width=2)
        d.ellipse(s(x + 12, 150, x + 24, 162), fill=rgba(col))
        text(d, (x + 32, 156), num, font('oswald', 600, 22), C['cream'], anchor='lm')
        text(d, (x + 76, 157), st, font('barlow', 600, 19), col, anchor='lm', track=.06)
        x += w + 9

    # ---------------- celebratory cash readout (top centre-left, the reward focus)
    cb = (726, 30, 960, 132)
    drop_shadow(L, cb, 51)
    d = ImageDraw.Draw(L)
    rrect(d, cb, 51, fill=C['navy'], outline=C['gold'], width=3)
    rrect(d, (cb[0] + 7, cb[1] + 7, cb[2] - 7, cb[3] - 7), 44, outline=rgba(C['gold'], 90), width=1)
    paste_icon(L, 'cash', (748, 47), 66, C['gold'], C['navy'])
    f = font('oswald', 700, 64)
    # gold "embossed" figure: dark drop, light top edge, gold body
    text(d, (826, 81 + 3), '$150', f, '#5A3410', anchor='lm')
    text(d, (826, 81 - 1), '$150', f, C['gold_hi'], anchor='lm')
    text(d, (826, 81), '$150', f, C['gold'], anchor='lm')
    for (cx, cy, r, col) in ((952, 36, 13, C['gold_hi']), (972, 66, 7, C['cream']), (732, 124, 8, C['gold_hi']), (940, 132, 6, C['gold'])):
        sparkle(d, cx, cy, r, col)
    # pending delta pill
    fpl = font('oswald', 500, 17); pw = tw(d, '+$75 ON CHECK-IN', fpl, .05) + 30; pcx = (cb[0] + cb[2]) / 2
    rrect(d, (pcx - pw / 2, 140, pcx + pw / 2, 174), 17, fill=C['mint_d'], outline=C['mint'], width=2)
    text(d, (pcx, 157), '+$75 ON CHECK-IN', fpl, C['mint'], anchor='mm', track=.05)

    # ---------------- assign-a-room panel (right)
    P0 = (990, 52, 1868, 1024)
    d = panel(L, P0, accent='top')
    x0 = P0[0] + 40; x1 = P0[2] - 40
    text(d, (x0, 92), 'FRONT DESK', font('oswald', 500, 22), C['gold'], track=.14)
    text(d, (x0 + tw(d, 'FRONT DESK', font('oswald', 500, 22), .14) + 14, 92), '·  DAY 01', font('oswald', 500, 22), C['muted'], track=.1)
    text(d, (x0, 124), 'Assign a room', font('oswald', 600, 56), C['cream'])
    text(d, (x0, 206), 'One night  ·  Pick a ready room to confirm the rate.', font('barlow', 500, 29), C['cream2'])
    # column heads
    hy = 258; fh = font('oswald', 500, 20)
    text(d, (x0 + 22, hy), 'ROOM', fh, C['muted'], track=.14); text(d, (x0 + 150, hy), 'STATUS', fh, C['muted'], track=.14)
    text(d, (x1 - 22, hy), 'NIGHTLY', fh, C['muted'], anchor='ra', track=.14)
    rows = [('101', 'DIRTY', 'Near office', '$65', 'dirty'), ('102', 'DIRTY', 'Near office', '$70', 'dirty'),
            ('103', 'READY', 'Quiet end', '$75', 'sel'), ('104', 'SAM BROOKS', 'In house', '$80', 'occ')]
    y = 290
    for num, st, note, price, kind in rows:
        h = 112 if kind == 'sel' else 76
        if kind == 'sel':
            drop_shadow(L, (x0, y, x1, y + h), 12, off=(0, 6), blur=10, alpha=140); d = ImageDraw.Draw(L)
            rrect(d, (x0, y, x1, y + h), 12, fill='#185A55', outline=C['mint'], width=3)
            d.rounded_rectangle(s(x0, y, x0 + 12, y + h), radius=12 * S, fill=rgba(C['mint']))
        else:
            rrect(d, (x0, y, x1, y + h), 12, fill=C['navy2'] if kind != 'occ' else '#0B2932', outline=C['navy3'], width=2)
        cy = y + (40 if kind == 'sel' else h / 2)
        numcol = C['cream'] if kind != 'occ' else C['muted']
        text(d, (x0 + 26, cy), num, font('oswald', 600, 40), numcol, anchor='lm')
        # status pill with icon
        px = x0 + 150
        if kind == 'dirty': col, ic = C['rust'], 'sheets'
        elif kind == 'sel': col, ic = C['mint'], 'star'
        else: col, ic = C['muted'], 'person'
        fp = font('oswald', 500, 21); pw = tw(d, st, fp, .08) + 58
        rrect(d, (px, cy - 19, px + pw, cy + 19), 19, fill=rgba(col, 38), outline=col, width=2)
        paste_icon(L, ic, (px + 12, cy - 11), 22, col)
        text(d, (px + 42, cy + 1), st, fp, col, anchor='lm', track=.08)
        text(d, (px + pw + 18, cy), note, font('barlow', 500, 29), C['cream'] if kind != 'occ' else C['muted'], anchor='lm')
        text(d, (x1 - 24, cy), price, font('oswald', 600, 40), C['gold'] if kind != 'occ' else C['muted'], anchor='rm')
        if kind == 'sel':
            fy = y + 86
            text(d, (px, fy), 'GOOD FIT', font('oswald', 600, 20), C['mint'], anchor='lm', track=.1)
            sx = px + 102
            for i in range(5): paste_icon(L, 'star', (sx + i * 25, fy - 11), 22, C['gold'])
            text(d, (sx + 5 * 25 + 10, fy), '+ $10 tip', font('barlow', 600, 26), C['gold_hi'], anchor='lm')
        y += h + 12
    # match callout
    my = y + 8
    rrect(d, (x0, my, x1, my + 78), 12, fill=rgba(C['gold'], 34), outline=rgba(C['gold'], 150), width=2)
    paste_icon(L, 'goal', (x0 + 22, my + 20), 38, C['gold'])
    text(d, (x0 + 78, my + 10), 'Matches Ben’s request', font('oswald', 500, 28), C['gold'])
    text(d, (x0 + 78, my + 44), 'Expect 5 stars and a $10 tip.', font('barlow', 500, 27), C['cream'])
    # primary CTA: chunky gold button with darker lip
    by = my + 98; bh = 94
    drop_shadow(L, (x0, by, x1, by + bh), 14, off=(0, 10), blur=12, alpha=150); d = ImageDraw.Draw(L)
    rrect(d, (x0, by + 8, x1, by + bh), 14, fill=C['gold_lo'])
    rrect(d, (x0, by, x1, by + bh - 8), 14, fill=C['gold'])
    rrect(d, (x0 + 5, by + 4, x1 - 5, by + 26), 10, fill=rgba('#FFFFFF', 46))
    fb = font('oswald', 600, 40); label = 'CHECK IN  ·  ROOM 103  ·  $75'
    paste_icon(L, 'room', (x0 + 40, by + 26), 40, C['navy'], C['gold'])
    text(d, ((x0 + x1) / 2 + 20, by + bh / 2 - 4), label, fb, C['navy'], anchor='mm', track=.04)
    rrect(d, (x1 - 76, by + 22, x1 - 28, by + 66), 8, fill=C['gold_hi'], outline=C['navy'], width=3)
    text(d, (x1 - 52, by + 44), 'E', font('oswald', 700, 26), C['navy'], anchor='mm')
    # secondary
    sy = by + bh + 16
    rrect(d, (x0, sy, x1, sy + 64), 12, fill=C['navy2'], outline=C['line'], width=2)
    paste_icon(L, 'day', (x0 + 34, sy + 16), 32, C['cream2'])
    text(d, ((x0 + x1) / 2, sy + 32), 'Skip to next morning', font('oswald', 500, 30), C['cream'], anchor='mm', track=.03)
    # footer hint
    fy = sy + 98
    paste_icon(L, 'mouse', ((x0 + x1) / 2 - 92, fy - 15), 30, C['muted'])
    text(d, ((x0 + x1) / 2 - 56, fy), 'Right mouse  ·  Leave desk', font('barlow', 500, 26), C['muted'], anchor='lm')

    # ---------------- guest card (bottom-left)
    G = (60, 704, 920, 1010)
    d = panel(L, G, accent='left')
    gx = G[0] + 46
    # portrait badge
    rrect(d, (gx, 734, gx + 92, 826), 46, fill=C['navy3'], outline=C['gold'], width=3)
    paste_icon(L, 'person', (gx + 20, 752), 52, C['cream2'])
    text(d, (gx + 118, 734), 'Ben Ortiz', font('oswald', 600, 50), C['cream'])
    rw = tw(d, 'FIELD ENGINEER', font('oswald', 500, 20), .12) + 28
    rrect(d, (gx + 118, 800, gx + 118 + rw, 832), 16, fill=rgba(C['gold'], 36), outline=C['gold'], width=2)
    text(d, (gx + 132, 817), 'FIELD ENGINEER', font('oswald', 500, 20), C['gold'], anchor='lm', track=.12)
    # speech line
    qy = 852
    rrect(d, (gx, qy, G[2] - 40, qy + 64), 12, fill=C['cream'])
    d.polygon([(int((gx + 40) * S), int(qy * S)), (int((gx + 62) * S), int((qy - 14) * S)), (int((gx + 70) * S), int(qy * S))], fill=rgba(C['cream']))
    text(d, (gx + 22, qy + 32), '“Early start tomorrow. Somewhere quiet?”', font('barlow', 600, 32), C['navy'], anchor='lm')
    # tags
    tx = gx; ty = 940
    for ic, label, col in (('bag', 'WALK-IN', C['cream2']), ('cash', 'BUDGET $85', C['gold']), ('quiet', 'WANTS QUIET', C['mint'])):
        ft = font('oswald', 500, 21); w = tw(d, label, ft, .08) + 62
        rrect(d, (tx, ty, tx + w, ty + 44), 22, fill=C['navy2'], outline=col, width=2)
        paste_icon(L, ic, (tx + 14, ty + 10), 24, col, C['navy2'])
        text(d, (tx + 46, ty + 23), label, ft, col, anchor='lm', track=.08)
        tx += w + 12

    L = L.resize((W, H), Image.LANCZOS)
    base.alpha_composite(L)
    base.convert('RGB').save(out)
    return out


def icon_sheet(out=UI + '/icons_sheet.png'):
    names = ['cash', 'day', 'star', 'room', 'bag', 'sheets', 'cleaner', 'towels', 'delivery', 'goal', 'quiet', 'mouse', 'person']
    sz = 96; pad = 36; cols = len(names)
    im = Image.new('RGBA', (cols * (sz + pad) + pad, sz + 2 * pad + 40), rgba(C['navy']))
    d = ImageDraw.Draw(im); f = ImageFont.truetype(f'{FONTS}/Oswald-500.ttf', 16)
    for i, n in enumerate(names):
        x = pad + i * (sz + pad); im.alpha_composite(icon(n, sz, C['cream'], C['navy']), (x, pad))
        d.text((x + sz / 2, pad + sz + 22), n.upper(), font=f, fill=rgba(C['gold']), anchor='mm')
    im.convert('RGB').save(out); return out


if __name__ == '__main__':
    print(build()); print(icon_sheet())
