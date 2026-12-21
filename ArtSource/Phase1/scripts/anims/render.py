"""Review filmstrips of the baked actions in anims.blend (Cycles CPU, small).
Run: python -I render.py walk|idle|clean|all"""
import sys, os, math
sys.path.insert(0, '/home/claude/art/scripts/anims')
import bpy
from mathutils import Vector, Euler
from PIL import Image, ImageDraw

BLEND = '/home/claude/art/phase1/anims/anims.blend'
REV = '/home/claude/art/phase1/review'; os.makedirs(REV, exist_ok=True)
TMP = '/tmp/at/frames'; os.makedirs(TMP, exist_ok=True)
V = 1.92 / 30


def setup():
    bpy.ops.wm.open_mainfile(filepath=BLEND)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 10
    sc.cycles.use_denoising = True
    try: sc.cycles.denoiser = 'OPENIMAGEDENOISE'
    except Exception: pass
    sc.cycles.max_bounces = 2
    sc.render.film_transparent = False
    sc.view_settings.view_transform = 'Standard'
    w = bpy.data.worlds.new('W'); sc.world = w; w.use_nodes = True
    w.node_tree.nodes['Background'].inputs['Color'].default_value = (.75, .78, .82, 1)
    w.node_tree.nodes['Background'].inputs['Strength'].default_value = .7
    sun = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN')); sc.collection.objects.link(sun)
    sun.data.energy = 3.5; sun.rotation_euler = Euler((math.radians(40), math.radians(15), math.radians(-60)))
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam
    return sc, cam


def set_view(cam, view, ortho=2.1, target=(0, 0, .9)):
    cam.data.type = 'ORTHO'; cam.data.ortho_scale = ortho
    t = Vector(target)
    d = {'side': Vector((0, -1, 0)), 'front': Vector((1, 0, 0)), 'back': Vector((-1, 0, 0)),
         'q34': Vector((1, -1, .35)).normalized(), 'q34b': Vector((-1, -1, .35)).normalized(),
         'q34l': Vector((1, 1, .3)).normalized()}[view]
    cam.location = t + d * 6
    cam.rotation_euler = (t - cam.location).to_track_quat('-Z', 'Y').to_euler()


def render_frames(sc, cam, action, frames, view, res=(220, 380), slide=False, ortho=2.1, target=(0, 0, .9), tag=''):
    arm = bpy.data.objects['Armature']; arm.animation_data.action = action
    grid = bpy.data.objects.get('MQ_grid')
    sc.render.resolution_x, sc.render.resolution_y = res
    set_view(cam, view, ortho, target)
    out = []
    for f in frames:
        sc.frame_set(int(f))
        if grid: grid.location.x = (-V * f) % .2 if slide else 0
        p = f'{TMP}/{action.name}_{view}{tag}_{f:03d}.png'
        sc.render.filepath = p; bpy.ops.render.render(write_still=True); out.append((f, p))
    return out


def strip(rows, path, title):
    ims = [[(f, Image.open(p).convert('RGB')) for f, p in row] for _, row in rows]
    w = max(sum(im.width for _, im in row) for row in ims); h = sum(row[0][1].height for row in ims) + 22
    S = Image.new('RGB', (w, h), (255, 255, 255)); d = ImageDraw.Draw(S); d.text((4, 4), title, fill=(0, 0, 0))
    y = 22
    for (lab, _), row in zip(rows, ims):
        x = 0
        for f, im in row:
            S.paste(im, (x, y)); ImageDraw.Draw(S).text((x + 4, y + 4), f'{lab} f{f}', fill=(0, 0, 0)); x += im.width
        y += row[0][1].height
    S.save(path); print('wrote', path)


def swap_carry(carry):
    """bag (guests) or caddy (Dot) on the mannequin."""
    import mannequin
    arm = bpy.data.objects['Armature']
    for n in ('MQ_bag', 'MQ_handle', 'MQ_caddy', 'MQ_caddy_h', 'MQ_spray'):
        if n in bpy.data.objects: bpy.data.objects.remove(bpy.data.objects[n])
    if carry == 'bag':
        b = mannequin._obj('MQ_bag', mannequin.box(Vector((.02, -.47, .57)), (.40, .14, .46)), 'bag')
        mannequin.parent_to_bone(b, arm, 'prop_r')
    else:
        for nm, bm, m in (('MQ_caddy', mannequin.box(Vector((.02, -.47, .62)), (.34, .22, .16)), 'caddy'),
                          ('MQ_caddy_h', mannequin.box(Vector((.02, -.47, .80)), (.03, .02, .22)), 'caddy'),
                          ('MQ_spray', mannequin.ellipsoid((.10, -.47, .70), (.10, -.47, .86), .03), 'nose')):
            o = mannequin._obj(nm, bm, m); mannequin.parent_to_bone(o, arm, 'prop_r')


if __name__ == '__main__':
    what = sys.argv[-1]
    sc, cam = setup()
    A = bpy.data.actions
    if what in ('walk', 'all'):
        fr = [0, 4, 8, 11, 15, 19, 23, 26]
        rows = [('side', render_frames(sc, cam, A['A_Walk'], fr, 'side', slide=True)),
                ('front', render_frames(sc, cam, A['A_Walk'], fr, 'front', slide=True)),
                ('3/4', render_frames(sc, cam, A['A_Walk'], fr, 'q34', slide=True))]
        strip(rows, f'{REV}/walk_strip.png', 'A_Walk (30 f cycle, in place; floor grid slides 1.92 m/cycle: planted feet should stick to it). L heel strike f0, R heel strike f15')
    if what in ('idle', 'all'):
        fr = list(range(0, 120, 15))
        rows = [('Idle front', render_frames(sc, cam, A['A_Idle'], fr, 'q34l', ortho=2.0)),
                ('Idle side', render_frames(sc, cam, A['A_Idle'], fr, 'side', ortho=2.0))]
        swap_carry('caddy')
        rows += [('IdleStaff 3/4', render_frames(sc, cam, A['A_IdleStaff'], fr, 'q34', ortho=2.0)),
                 ('IdleStaff front', render_frames(sc, cam, A['A_IdleStaff'], fr, 'front', ortho=2.0))]
        strip(rows, f'{REV}/idle_strip.png', 'A_Idle (guest, bag) rows 1-2 and A_IdleStaff (Dot, caddy) rows 3-4; 120 f loops, every 15 f')
    if what in ('clean', 'all'):
        swap_carry('caddy')
        fr = list(range(0, 90, 11))[:8]
        rows = [('3/4', render_frames(sc, cam, A['A_Clean'], fr, 'q34l', ortho=2.0)),
                ('side', render_frames(sc, cam, A['A_Clean'], fr, 'side', ortho=2.0)),
                ('front', render_frames(sc, cam, A['A_Clean'], fr, 'front', ortho=2.0))]
        strip(rows, f'{REV}/clean_strip.png', 'A_Clean (Dot): 90 f loop, left hand wipes at waist height')
