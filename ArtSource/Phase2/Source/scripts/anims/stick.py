"""Quick stick-figure filmstrips (Pillow) for iterating on poses without rendering."""
import numpy as np
from PIL import Image, ImageDraw
from core import ORDER

COL = {'l': (40, 120, 220), 'r': (220, 70, 50), 'c': (40, 40, 40)}


def draw(poses, path, view='side', scale=300, w=260, h=600, ground_shift=None, extra=None):
    """poses: list of (label, Pose). view: side (x right), front (camera at +X looking back: +Y on the right),
    top. ground_shift: per-pose x offset of floor marks (to see planted feet)."""
    img = Image.new('RGB', (w * len(poses), h), (250, 248, 240)); d = ImageDraw.Draw(img)
    for i, (lab, ps) in enumerate(poses):
        ox = i * w + w // 2; oy = h - 30

        def P(v):
            if view == 'side': return (ox + v[0] * scale, oy - v[2] * scale)
            if view == 'front': return (ox + v[1] * scale, oy - v[2] * scale)
            return (ox + v[1] * scale, h // 2 - v[0] * scale)
        d.line([(i * w, oy), (i * w + w, oy)], fill=(150, 150, 150), width=1)
        if ground_shift is not None and view == 'side':
            for k in range(-10, 11):
                x = k * .2 + ground_shift[i] % .2
                d.line([P((x, 0, 0)), P((x, 0, -.03))], fill=(120, 120, 120), width=2)
        order = sorted(ORDER, key=lambda n: (n.endswith('_r') if view == 'side' else 0))
        for n in order:
            if n not in ps.H or n == 'root': continue
            side = n[-1] if n[-2:] in ('_l', '_r') else 'c'
            c = COL[side]
            if view == 'side' and side == 'r': c = tuple(int(x * .5 + 125) for x in c)
            d.line([P(ps.H[n]), P(ps.tail(n))], fill=c, width=5 if side != 'c' else 7)
        for s in 'lr':  # heel
            from core import HEEL_OFS, HEAD
            if f'foot_{s}' in ps.H:
                hp = ps.pt(f'foot_{s}', HEAD[f'foot_{s}'] + HEEL_OFS)
                d.line([P(ps.H[f'foot_{s}']), P(hp), P(ps.H[f'ball_{s}'])], fill=COL[s], width=2)
        hd = ps.H['head']; nose = ps.pt('head', HEAD['head'] + np.array([.12, 0, .09]))
        d.line([P(ps.pt('head', HEAD['head'] + np.array([0, 0, .09]))), P(nose)], fill=(0, 0, 0), width=3)
        d.text((i * w + 6, 6), lab, fill=(0, 0, 0))
        if extra: extra(d, P, i)
    img.save(path)
