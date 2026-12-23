import sys; sys.path.insert(0, '/home/claude/art/scripts/fix1')
from rlib import *
from PIL import Image
from collections import Counter
im = Image.open(P1 + '/textures/char_atlas_BaseColor.png').convert('RGB')
reset(); arm, meshes = import_char('Cal')
o = [m for m in meshes if 'Body' in m.name][0]; me = o.data; uv = me.uv_layers.active.data
c = Counter()
for p in me.polygons:
    if not me.materials[p.material_index].name.startswith('char_atlas'): continue
    if p.center.z < 1.80: continue
    u = sum(uv[l].uv.x for l in p.loop_indices) / p.loop_total; v = sum(uv[l].uv.y for l in p.loop_indices) / p.loop_total
    px = im.getpixel((min(1023, int(u * 1024)), min(1023, int((1 - v) * 1024))))
    c['%02X%02X%02X' % px] += 1
print(c.most_common(6))
