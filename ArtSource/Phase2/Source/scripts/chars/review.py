"""Review images: cast_lineup.png (all 7 full body, same light), cast_counter.png (grid of counter views)."""
import sys; sys.path.insert(0, '/home/claude/art/scripts/chars')
from ckit import *
from posed import append_char
import build as Bd
from PIL import Image, ImageDraw
R = C.ROOT + '/review'; os.makedirs(R, exist_ok=True)
NAMES = ['June', 'Ben', 'Maya', 'Ria', 'Cal', 'Sam', 'Dot']

def lineup():
    clear_scene()
    sp = 1.08
    for i, n in enumerate(NAMES):
        arm, objs = append_char(n)
        arm.location = (0, (i - 3) * sp, 0)
    def box(nm, lo, hi, mat):
        bpy.ops.mesh.primitive_cube_add(size=1); o = bpy.context.object; o.name = nm
        o.scale = [(h - l) for l, h in zip(lo, hi)]; o.location = [(h + l) / 2 for l, h in zip(lo, hi)]
        o.data.materials.append(mat)
    box('floor', (-4, -6, -.02), (6, 6, 0), lk_mat('lk_floor', '7A5A44', .7))
    box('wall', (-1.6, -6, 0), (-1.55, 6, 3.2), lk_mat('lk_wall', 'D8A98A', .9))
    cx = 0
    light('key', 'AREA', (2.2, 1.5, 3.3), 900, (1, .82, .64), 4.0, (0, 0, 1.0))
    light('fill', 'AREA', (4.5, -1.5, 1.6), 500, (1, .88, .76), 4.0, (0, 0, 1.0))
    light('rim', 'AREA', (-1.2, -2.0, 2.6), 300, (1, .84, .66), 3.0, (0, 0, 1.2))
    world((1, .84, .7), .35)
    render_setup((1800, 640), 32)
    camera('cam', (11.5, -.25, 1.2), (0, -.25, .92), 50)
    render(f'{R}/cast_lineup.png')
    im = Image.open(f'{R}/cast_lineup.png'); d = ImageDraw.Draw(im)
    im.save(f'{R}/cast_lineup.png')

def counter_grid():
    W, H = 320, 400
    im = Image.new('RGB', (W * 4, H * 2), (40, 36, 34))
    d = ImageDraw.Draw(im)
    for i, n in enumerate(NAMES):
        a = Image.open(f'{C.CH}/{n}/counter.png').resize((W, H), Image.LANCZOS)
        x, y = (i % 4) * W, (i // 4) * H
        im.paste(a, (x, y)); d.text((x + 8, y + 6), n, fill=(30, 20, 20))
    im.save(f'{R}/cast_counter.png')

if __name__ == '__main__':
    what = sys.argv[1:] or ['lineup', 'counter']
    if 'lineup' in what: lineup()
    if 'counter' in what: counter_grid()
