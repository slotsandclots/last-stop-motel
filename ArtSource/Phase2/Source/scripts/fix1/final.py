"""Combined test on the exported FBXs with the real animations (anims.blend actions on the imported armature).
python -I final.py counter|walkback|chest|bib|hurry"""
import sys; sys.path.insert(0, '/home/claude/art/scripts/fix1')
from rlib import *
from PIL import Image, ImageDraw
what = sys.argv[1]

def counter_room():
    box('floor', (-4, -4, -.05), (4, 4, 0), mat('rv_floor', '7A5A44', .75))
    box('wall', (-1.3, -4, 0), (-1.25, 4, 3), mat('rv_wall', 'D9AE90', .9))
    box('ceil', (-4, -4, 2.9), (4, 4, 3.0), mat('rv_ceil', 'E8D6C4', .9))
    box('counter', (.45, -1.5, .0), (1.05, 1.5, 1.075), mat('rv_counter', '2E8F7C', .45))
    box('sidewall', (-4, 2.2, 0), (4, 2.25, 3), mat('rv_wall2', 'C99A78', .9))
    light('ceil1', 'AREA', (.6, .2, 2.85), 260, (1, .80, .60), 1.2, (.6, .2, 0))
    light('ceil2', 'AREA', (-.6, -.6, 2.85), 120, (1, .80, .60), 1.0, (-.6, -.6, 0))
    light('fill', 'AREA', (2.6, .8, 1.9), 120, (1, .88, .74), 2.0, (0, 0, 1.5))
    world((1, .84, .70), .25)

def strip(tiles, W, H, out, labels):
    im = Image.new('RGB', (W * len(tiles), H)); d = ImageDraw.Draw(im)
    for i, (p, lb) in enumerate(zip(tiles, labels)):
        im.paste(Image.open(p).convert('RGB').resize((W, H)), (i * W, 0)); d.text((i * W + 6, 6), lb, fill=(20, 20, 20))
    im.save(out)

if what == 'counter':
    tiles = []; labels = []
    names = sys.argv[2].split(',') if len(sys.argv) > 2 else NAMES
    for n in names:
        reset(); acts = actions(); arm, meshes = import_char(n)
        an = 'A_IdleStaff' if n == 'Dot' else 'A_Idle'; set_action(arm, acts[an])
        counter_room(); camera((1.5, 0, 1.65), (0, 0, 1.52), 50); render_setup((560, 600), 40)
        bpy.context.scene.frame_set(0)
        p = f'/tmp/fin_c_{n}.png'; render(p); tiles.append(p); labels.append(f'{n} ({an} f0)')
    W, H = 400, 430
    im = Image.new('RGB', (W * 4, H * 2), (40, 36, 34)); d = ImageDraw.Draw(im)
    for i, (p, lb) in enumerate(zip(tiles, labels)):
        x, y = (i % 4) * W, (i // 4) * H
        im.paste(Image.open(p).convert('RGB').resize((W, H)), (x, y)); d.text((x + 6, y + 6), lb, fill=(20, 20, 20))
    im.save(f'{OUT}/counter_cast.png')
elif what == 'walkback':
    for n in sys.argv[2].split(',') if len(sys.argv) > 2 else ['Ria', 'Sam', 'Dot']:
        reset(); acts = actions(); arm, meshes = import_char(n); set_action(arm, acts['A_Walk'])
        box('floor', (-12, -12, -.05), (12, 12, 0), mat('rv_floor', '8A6A52', .75))
        box('wallx', (5.95, -12, 0), (6, 12, 4), mat('rv_wall', 'D9AE90', .9))
        light('key', 'AREA', (-4, -1.5, 4), 900, (1, .85, .7), 4, (0, 0, 1))
        light('fill', 'AREA', (-4, 3, 1.5), 400, (1, .9, .8), 4, (0, 0, 1))
        world((1, .85, .72), .45)
        camera((-4.2, -.5, 1.3), (0, 0, .9), 45); render_setup((420, 640), 32)
        tiles = []
        for f in (0, 7, 15, 22):
            bpy.context.scene.frame_set(f); p = f'/tmp/fin_w_{n}_{f}.png'; render(p); tiles.append(p)
        strip(tiles, 420, 640, f'{OUT}/walk_back_{n}.png', [f'{n} A_Walk f{f}' for f in (0, 7, 15, 22)])
elif what == 'walkside':
    for n in sys.argv[2].split(','):
        reset(); acts = actions(); arm, meshes = import_char(n); set_action(arm, acts[sys.argv[3] if len(sys.argv) > 3 else 'A_Walk'])
        box('floor', (-12, -12, -.05), (12, 12, 0), mat('rv_floor', '8A6A52', .75))
        box('wally', (-12, 3.0, 0), (12, 3.05, 4), mat('rv_wall', 'D9AE90', .9))
        light('key', 'AREA', (1.5, -4, 4), 900, (1, .85, .7), 4, (0, 0, 1))
        light('fill', 'AREA', (-3, -5, 1.5), 400, (1, .9, .8), 4, (0, 0, 1))
        world((1, .85, .72), .45)
        camera((0.3, -3.2, 1.0), (0, 0, .85), 40); render_setup((420, 640), 28)
        tiles = []
        for f in (0, 7, 15, 22):
            bpy.context.scene.frame_set(f); p = f'/tmp/fin_s_{n}_{f}.png'; render(p); tiles.append(p)
        strip(tiles, 420, 640, f'{OUT}/walk_side_{n}.png', [f'{n} A_Walk f{f}' for f in (0, 7, 15, 22)])
elif what in ('chest', 'bib'):
    n = 'Sam' if what == 'chest' else 'Dot'
    seq = [('A_Idle', 0), ('A_Idle', 40), ('A_Idle', 104)] if n == 'Sam' else [('A_IdleStaff', 0), ('A_IdleStaff', 40), ('A_Clean', 0), ('A_Clean', 30), ('A_Clean', 60)]
    tiles = []; labels = []
    for an, f in seq:
        reset(); acts = actions(); arm, meshes = import_char(n)
        if an not in acts: continue
        set_action(arm, acts[an])
        counter_room(); bpy.data.objects['counter'].hide_render = True
        if what == 'chest': camera((.95, 0, 1.38), (0, 0, 1.3), 50)
        else: camera((1.05, -.15, 1.25), (0, 0, 1.12), 50)
        render_setup((400, 400), 32); bpy.context.scene.frame_set(f)
        p = f'/tmp/fin_{what}_{an}_{f}.png'; render(p); tiles.append(p); labels.append(f'{n} {an} f{f}')
    strip(tiles, 400, 400, f'{OUT}/{what}_{n}.png', labels)
