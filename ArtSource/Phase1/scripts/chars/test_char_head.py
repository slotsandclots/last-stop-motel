"""Quick look: build a character (no export/rig) and render head+shoulders from 4 sides."""
import sys; sys.path.insert(0, '/home/claude/art/scripts/chars')
import build as Bd
from build import *
name = sys.argv[1]; out = sys.argv[2] if len(sys.argv) > 2 else f'/tmp/{name}_head.png'
import rig
rig.skin = lambda arm, objs, f: []
arm, meshes, info = Bd.build(name)
env_lobby(False)
render_setup((360, 440), 20)
imgs = []
for i, loc in enumerate([(1.2, 0, 1.62), (.85, .85, 1.62), (0, -1.2, 1.62), (-1.2, .35, 1.62)]):
    bpy.data.objects['wall_back'].hide_render = loc[0] > 0
    bpy.data.objects['wall'].hide_render = loc[0] < 0
    camera(f'c{i}', loc, (0, 0, 1.52), 50); render(f'/tmp/_q{i}.png'); imgs.append(Image.open(f'/tmp/_q{i}.png'))
im = Image.new('RGB', (sum(i.width for i in imgs), imgs[0].height)); x = 0
for i in imgs: im.paste(i, (x, 0)); x += i.width
im.save(out)
