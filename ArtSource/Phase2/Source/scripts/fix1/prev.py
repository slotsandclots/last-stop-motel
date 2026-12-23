"""Quick preview of a (re)built character: python -I prev.py Name view[,view] [anim:frame]
views: face (close head front + 3/4), counter (player view), back (walk frame from behind), side, full"""
import sys; sys.path.insert(0, '/home/claude/art/scripts/fix1'); sys.path.insert(0, '/home/claude/art/scripts/chars')
from flib import *
import build as Bd
from PIL import Image
name = sys.argv[1]; views = sys.argv[2].split(','); pose = sys.argv[3] if len(sys.argv) > 3 else 'A_Idle:0'
tag = sys.argv[4] if len(sys.argv) > 4 else ''
arm, meshes, info = Bd.build(name)
print('TRIS', info['tris'], info['check_rig'])
an, fr = pose.split(':')
if an != 'rest':
    acts = actions(); set_action(arm, acts[an]); bpy.context.scene.frame_set(int(fr))
out = []
for v in views:
    for o in list(bpy.data.objects):
        if o.type in ('LIGHT', 'CAMERA') or o.name.startswith(('floor', 'wall', 'ceil', 'counter', 'sidewall')):
            bpy.data.objects.remove(o, do_unlink=True)
    if v == 'face':
        counter_room(); bpy.data.objects['counter'].hide_render = True
        render_setup((420, 480), 24); ims = []
        for i, loc in enumerate([(.9, 0, 1.66), (.62, .62, 1.66)]):
            camera(loc, (0, 0, 1.63), 85); p = f'/tmp/prev/_{name}_{i}.png'; render(p); ims.append(Image.open(p))
        im = Image.new('RGB', (840, 480)); im.paste(ims[0], (0, 0)); im.paste(ims[1], (420, 0))
    elif v in ('neckb', 'chest', 'neckf'):
        counter_room(); bpy.data.objects['counter'].hide_render = True
        render_setup((480, 420), 24)
        if v == 'neckb': camera((-.75, -.35, 1.62), (0, 0, 1.47), 60)
        elif v == 'neckf': camera((.6, -.15, 1.58), (0, 0, 1.49), 60)
        else: camera((.9, 0, 1.4), (0, 0, 1.3), 50)
        p = f'/tmp/prev/_{name}_{v}.png'; render(p); im = Image.open(p)
    elif v == 'counter':
        counter_room(); render_setup((560, 600), 32); camera((1.5, 0, 1.65), (0, 0, 1.52), 50)
        p = f'/tmp/prev/_{name}_c.png'; render(p); im = Image.open(p)
    elif v in ('back', 'side', 'full'):
        interior(wall_x=-2.5 if v != 'back' else 4, wall_y=2.5 if v == 'side' else None)
        light('key', 'AREA', (2, 1.8, 3.2), 700, (1, .84, .68), 2.5, (0, 0, 1))
        light('fill', 'AREA', (-2.5 if v == 'back' else 2.5, -2.2, 1.6), 400, (1, .9, .8), 2.5, (0, 0, 1))
        render_setup((420, 640), 24)
        loc = {'back': (-3.2, -.4, 1.1), 'side': (0, -3.4, 1.0), 'full': (3.0, 1.2, 1.1)}[v]
        camera(loc, (0, 0, .92), 40); p = f'/tmp/prev/_{name}_{v}.png'; render(p); im = Image.open(p)
    out.append(im)
W = sum(i.width for i in out); H = max(i.height for i in out)
im = Image.new('RGB', (W, H)); x = 0
for i in out: im.paste(i, (x, 0)); x += i.width
im.save(f'/tmp/prev/{name}{tag}.png'); print('saved', f'/tmp/prev/{name}{tag}.png')
