import sys, json; sys.path.insert(0, '/home/claude/art/scripts/chars')
from head import *
from body import *
from styles import *
from PIL import Image
style = sys.argv[1] if len(sys.argv) > 1 else 'long'
out = sys.argv[2] if len(sys.argv) > 2 else '/tmp/hair.png'
clear_scene()
h = dict(HEAD); b = dict(BODY)
parts, fh = build_head(h, 'hair__472E2A')
tp, tf = jacket_torso(b); parts.append(tp)
fs = [tf]
for sd in 'lr':
    sp, sf = sleeve(b, sd); parts.append(sp); fs.append(sf)
fbody = lambda P: np.minimum(np.minimum(fs[0](P), fs[1](P)), fs[2](P))
import time; t0 = time.time()
if style == 'long': hp = long_hair(fh, fbody)
print('hair time', time.time() - t0)
parts += hp
M = {'skin': 'skin__CD895F', 'jacket': 'fabric_twill__BA4D32', 'trousers': 'denim__354455', 'hair': 'hair__472E2A'}
tot = 0; ht = 0
for p in parts:
    if isinstance(p.mat, str): p.mat = M.get(p.mat, p.mat)
    else: p.mat = [M.get(m, m) for m in p.mat]
    if p.uv is None or p.mat in ('fabric_twill__BA4D32',): box_uv_world(p)
    to_object(p); tot += p.tris()
    if p.tag == 'hair': ht += p.tris()
print('tris', tot, 'hair', ht)
render_setup((400, 500), 20)
lobby_lights((0.0, 0, 1.5))
imgs = []
for i, loc in enumerate([(1.3, 0, 1.6), (0.9, 0.95, 1.6), (0, 1.3, 1.6), (-1.3, -0.3, 1.6)]):
    camera(f'c{i}', loc, (0, 0, 1.52), 50); render(f'/tmp/_r{i}.png'); imgs.append(Image.open(f'/tmp/_r{i}.png'))
im = Image.new('RGB', (sum(i.width for i in imgs), imgs[0].height)); x = 0
for i in imgs: im.paste(i, (x, 0)); x += i.width
im.save(out)
