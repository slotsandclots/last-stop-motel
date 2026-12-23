import sys; sys.path.insert(0, '/home/claude/art/scripts/chars')
from head import *
import json
from PIL import Image
args = json.loads(sys.argv[1]) if len(sys.argv) > 1 else {}
out = sys.argv[2] if len(sys.argv) > 2 else '/tmp/head.png'
clear_scene()
h = dict(HEAD); h.update(args)
parts, f = build_head(h, 'hair__3A2A24')
tot = 0
for p in parts:
    if p.mat == 'skin': p.mat = 'skin__' + h.get('skin', 'C98B62')
    if isinstance(p.mat, list): p.mat = ['skin__' + h.get('skin', 'C98B62') if m == 'skin' else m for m in p.mat]
    to_object(p); tot += p.tris()
print('tris', tot)
render_setup((420, 520), 24)
lobby_lights((0.05, 0, 1.64))
bg = bpy.data.objects.new('bg', bpy.data.meshes.new('bg'))
imgs = []
for i, (loc) in enumerate([(0.6, 0, 1.66), (0.45, 0.4, 1.66), (0.0, 0.62, 1.65)]):
    cam = camera(f'c{i}', loc, (0.03, 0, 1.64), 85)
    render(f'/tmp/_h{i}.png'); imgs.append(Image.open(f'/tmp/_h{i}.png'))
W = sum(i.width for i in imgs); im = Image.new('RGB', (W, imgs[0].height)); x = 0
for i in imgs: im.paste(i, (x, 0)); x += i.width
im.save(out)
