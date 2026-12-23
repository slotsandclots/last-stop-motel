"""Render face close-ups of hair (and beard) candidates on a character. python -I hairtest.py Name out.png hair1,hair2 [beard1,beard2]"""
import bpy, sys, os, math, addon_utils
import numpy as np
sys.path.insert(0, '/home/claude/art/scripts/mpfb')
addon_utils.enable('bl_ext.user_default.mpfb', default_set=True)
from bl_ext.user_default.mpfb.services import HumanService
import texkit as T, rkit
from chars import CHARS
from PIL import Image
DATA = '/root/.config/blender/5.3/extensions/.user/user_default/mpfb/data'
NAME, out, hairs = sys.argv[1], sys.argv[2], sys.argv[3].split(',')
beards = sys.argv[4].split(',') if len(sys.argv) > 4 else []
C = CHARS[NAME]
for o in list(bpy.data.objects): bpy.data.objects.remove(o)
hi = HumanService._create_default_human_info_dict(); hi['name'] = NAME
hi['phenotype'].update(C['phenotype']); hi['targets'] = [dict(target=k, value=v) for k, v in C['targets'].items()]
hi['eyes'] = 'high-poly/high-poly.mhclo'; hi['eyebrows'] = C['eyebrows']; hi['eyelashes'] = C['eyelashes']
hi['skin_mhmat'] = C['skin']; hi['skin_material_type'] = 'MAKESKIN'
st = HumanService.get_default_deserialization_settings(); st['subdiv_levels'] = 0
body = HumanService.deserialize_from_dict(hi, st)
def texmat(path, hexc, nm):
    mh = None
    for line in open(path):
        if line.startswith('material '): mh = os.path.join(os.path.dirname(path), line.split(' ', 1)[1].strip())
    d = {}
    for line in open(mh, errors='ignore'):
        k, _, v = line.strip().partition(' ')
        d[k] = v.strip()
    tex = os.path.join(os.path.dirname(mh), d['diffuseTexture'])
    a = T.load(tex, 1024); a = T.recolor(a, (a[..., 3] > .02).astype(np.float32), hexc, detail=.85)
    p = f'/tmp/ht_{nm}.png'; T.save(a, p)
    m = bpy.data.materials.new(nm); m.use_nodes = True; nt = m.node_tree; pr = nt.nodes['Principled BSDF']
    tx = nt.nodes.new('ShaderNodeTexImage'); tx.image = bpy.data.images.load(p)
    nt.links.new(tx.outputs['Color'], pr.inputs['Base Color']); nt.links.new(tx.outputs['Alpha'], pr.inputs['Alpha'])
    pr.inputs['Roughness'].default_value = .45
    return m
items = []
for h in hairs:
    p = os.path.join(DATA, 'hair', h, h + '.mhclo') if '/' not in h else os.path.join(DATA, 'hair', h)
    o = HumanService.add_mhclo_asset(p, body, asset_type='hair', subdiv_levels=0)
    o.data.materials.clear(); o.data.materials.append(texmat(p, C['hair_hex'], h)); items.append((h, o))
for b in beards:
    p = os.path.join(DATA, 'clothes', b, b + '.mhclo')
    o = HumanService.add_mhclo_asset(p, body, asset_type='clothes', subdiv_levels=0)
    o.data.materials.clear(); o.data.materials.append(texmat(p, '2A2624', b)); items.append((b, o))
for m in body.modifiers:
    if m.name.startswith('Delete'): m.show_render = False
body.rotation_euler[2] = math.radians(90)
for _, o in items: o.parent = body; o.matrix_parent_inverse = body.matrix_world.inverted() if False else o.matrix_parent_inverse
bpy.context.view_layer.update()
rkit.env_lobby(False); rkit.render_setup((360, 400), 16)
zs = [v.co.z for v in body.data.vertices]; top = max(zs)
rkit.camera('c', (1.0, .45, top - .1), (0, 0, top - .14), 70)
ims = []
for h, o in items:
    for _, o2 in items: o2.hide_render = o2 is not o
    rkit.render(f'/tmp/ht_{h}.png'); ims.append(Image.open(f'/tmp/ht_{h}.png').convert('RGB'))
from PIL import ImageDraw
W = Image.new('RGB', (360 * min(4, len(ims)), 420 * ((len(ims) + 3) // 4)), 'white'); d = ImageDraw.Draw(W)
for i, (im, (h, _)) in enumerate(zip(ims, items)):
    x, y = (i % 4) * 360, (i // 4) * 420; W.paste(im, (x, y)); d.text((x + 4, y + 402), h, fill='black')
W.save(out)
