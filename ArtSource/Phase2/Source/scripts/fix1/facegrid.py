"""Face iteration: build characters WITHOUT skinning (head scale approximated geometrically), render front + 3/4
close-ups at the player's distance-ish lens. python -I facegrid.py out.png Name,Name,..."""
import sys; sys.path.insert(0, '/home/claude/art/scripts/fix1'); sys.path.insert(0, '/home/claude/art/scripts/chars')
from flib import *
import build as Bd, rig
from PIL import Image, ImageDraw
from ckit import sstep
out = sys.argv[1]; names = sys.argv[2].split(',') if len(sys.argv) > 2 else ['June', 'Ben', 'Maya', 'Ria', 'Cal', 'Sam', 'Dot']
views = sys.argv[3].split(',') if len(sys.argv) > 3 else ['f', 'q']
rig.skin = lambda arm, objs, f, **k: []
def hs(meshes, sc):
    for o in meshes:
        for v in o.data.vertices:
            w = float(sstep(1.50, 1.575, v.co.z)) if 'Prop' not in o.name else 0
            v.co.x = v.co.x * (1 + (sc - 1) * w); v.co.y = v.co.y * (1 + (sc - 1) * w)
            v.co.z = 1.55 + (v.co.z - 1.55) * (1 + (sc - 1) * w)
Bd.head_scale = hs
import charkit as C
C.check_rig = lambda *a, **k: []
tiles = []
for n in names:
    arm, meshes, info = Bd.build(n)
    counter_room(); bpy.data.objects['counter'].hide_render = True
    render_setup((340, 400), 20)
    for i, vw in enumerate(views):
        loc = {'f': (.95, 0, 1.67), 'q': (.66, .66, 1.67), 's': (0, -.95, 1.66), 'c': (1.5, 0, 1.65)}[vw]
        tg = (0, 0, 1.64) if vw != 'c' else (0, 0, 1.52)
        camera(loc, tg, 85 if vw != 'c' else 50, name=f'c{i}')
        p = f'/tmp/prev/_fg_{n}_{i}.png'; render(p); tiles.append((n, p))
W, H = 340, 400; k = len(views)
cols = min(len(tiles), 2 * k if len(names) > 1 else k) if False else len(names) * k
per_row = 4 * k if len(names) > 4 else len(tiles)
rows = (len(tiles) + per_row - 1) // per_row
im = Image.new('RGB', (W * per_row, H * rows), (40, 36, 34)); d = ImageDraw.Draw(im)
for i, (n, p) in enumerate(tiles):
    x, y = (i % per_row) * W, (i // per_row) * H
    im.paste(Image.open(p), (x, y)); d.text((x + 5, y + 4), n, fill=(30, 20, 20))
im.save(out); print('saved', out)
