import sys, json; sys.path.insert(0, '/home/claude/art/scripts/chars')
from head import *
from body import *
from PIL import Image
out = sys.argv[1] if len(sys.argv) > 1 else '/tmp/body.png'
clear_scene()
h = dict(HEAD); b = dict(BODY)
parts, f = build_head(h, 'hair__3A2A24')
tp, tf = jacket_torso(b); parts.append(tp)
for sd in 'lr':
    sp, sf = sleeve(b, sd); parts.append(sp)
    parts += hand(sd, grip=(sd == 'r'))
    parts.append(shoe(b, sd))
pp, legs, _ = trousers(b); parts += [pp] + legs
M = {'skin': 'skin__C98B62', 'jacket': 'fabric_twill__BA4D32', 'trousers': 'denim__354455'}
tot = 0
for p in parts:
    if isinstance(p.mat, str): p.mat = M.get(p.mat, p.mat)
    else: p.mat = [M.get(m, m) for m in p.mat]
    if p.uv is None or p.mat in ('fabric_twill__BA4D32', 'denim__354455'): box_uv_world(p)
    to_object(p); tot += p.tris()
    print(p.name, p.tris())
print('tris', tot)
render_setup((360, 720), 20)
lobby_lights((0.0, 0, 1.0))
fl = bpy.data.objects.new('floor', bpy.data.meshes.new('floor'))
bpy.ops.mesh.primitive_plane_add(size=6); bpy.context.object.data.materials.append(lk_mat('fl', '6B4130'))
imgs = []
for i, loc in enumerate([(3.2, 0, 1.0), (2.3, 2.1, 1.0), (-3.0, -0.8, 1.0)]):
    camera(f'c{i}', loc, (0, 0, 0.92), 50); render(f'/tmp/_b{i}.png'); imgs.append(Image.open(f'/tmp/_b{i}.png'))
im = Image.new('RGB', (sum(i.width for i in imgs), imgs[0].height)); x = 0
for i in imgs: im.paste(i, (x, 0)); x += i.width
im.save(out)
