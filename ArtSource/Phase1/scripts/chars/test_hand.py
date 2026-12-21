import sys; sys.path.insert(0, '/home/claude/art/scripts/chars')
from body import *
from PIL import Image
clear_scene()
parts = []
for sd in 'lr': parts += hand(sd, grip=(sd == 'r'))
# handle bar for reference
hb = loft('handle', A([(-0.05, -0.478, 0.872), (0.09, -0.478, 0.872)]), A([ring(8, .011, .011)] * 2), n0=(0, 0, 1), mat='leather__5A3A2C')
parts.append(hb)
for p in parts:
    if p.mat == 'skin': p.mat = 'skin__C98B62'
    to_object(p)
render_setup((400, 400), 16); lobby_lights((0, 0, 0.9))
imgs = []
for i, (loc, tg) in enumerate([((0.45, 0.6, 0.92), (0.02, 0.47, 0.9)), ((0.4, 0.47, 0.9), (0.02, 0.47, 0.9)),
                               ((0.45, -0.6, 0.92), (0.02, -0.47, 0.9)), ((0.02, -0.9, 0.95), (0.02, -0.47, 0.9))]):
    camera(f'c{i}', loc, tg, 50); render(f'/tmp/_k{i}.png'); imgs.append(Image.open(f'/tmp/_k{i}.png'))
im = Image.new('RGB', (sum(i.width for i in imgs), imgs[0].height)); x = 0
for i in imgs: im.paste(i, (x, 0)); x += i.width
im.save('/tmp/hands.png')
