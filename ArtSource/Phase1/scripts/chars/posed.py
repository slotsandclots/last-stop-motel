"""Deformation test: append characters from their .blend files, pose them, render.
python -I posed.py out.png Name:pose[:view] ...   pose in {walk, wipe, rest}"""
import sys, math
sys.path.insert(0, '/home/claude/art/scripts/chars')
from ckit import *
from mathutils import Matrix, Quaternion, Euler
from PIL import Image

POSES = {
    'walk': {'thigh_l': ('Y', -30), 'calf_l': ('Y', 35), 'thigh_r': ('Y', 15), 'calf_r': ('Y', 20),
             'upperarm_l': ('Y', 25), 'upperarm_r': ('Y', -25), 'spine_02': ('Z', 8), 'spine_01': ('Z', 4)},
    'wipe': {'upperarm_l': ('Y', -40), 'upperarm_r': ('Y', -40), 'lowerarm_l': ('Y', -25), 'lowerarm_r': ('Y', -25),
             'spine_02': ('Z', -8), 'thigh_l': ('Y', -10), 'calf_l': ('Y', 15)},
    'rest': {},
}


def append_char(name):
    path = f'{C.CH}/{name}/{name}.blend'
    with bpy.data.libraries.load(path) as (src, dst):
        dst.objects = [n for n in src.objects]
    objs = []
    for o in dst.objects:
        if o is None: continue
        bpy.context.scene.collection.objects.link(o); objs.append(o)
    arm = [o for o in objs if o.type == 'ARMATURE'][0]
    return arm, objs


def pose_world(arm, spec):
    """Rotate bones about WORLD axes (applied parent-first, so axes are in the posed parent frame)."""
    order = [b.name for b in arm.data.bones]
    for bn in order:
        if bn not in spec: continue
        ax, deg = spec[bn]
        pb = arm.pose.bones[bn]; pb.rotation_mode = 'QUATERNION'
        bpy.context.view_layer.update()
        Mw = (arm.matrix_world @ pb.matrix).to_3x3().normalized()
        axis = {'X': Vector((1, 0, 0)), 'Y': Vector((0, 1, 0)), 'Z': Vector((0, 0, 1))}[ax]
        local_axis = Mw.inverted() @ axis
        pb.rotation_quaternion = Quaternion(local_axis, math.radians(deg)) @ pb.rotation_quaternion
    bpy.context.view_layer.update()


if __name__ == '__main__':
    out = sys.argv[1]; specs = sys.argv[2:]
    clear_scene()
    xs = np.linspace(0, -1.3 * (len(specs) - 1), len(specs))
    import build as Bd
    imgs = []
    for i, sp in enumerate(specs):
        clear_scene()
        name, pose = sp.split(':')[:2]; view = sp.split(':')[2] if sp.count(':') > 1 else 'q'
        arm, objs = append_char(name)
        pose_world(arm, POSES[pose])
        Bd.env_lobby(False)
        render_setup((440, 640), 28)
        locs = {'q': (2.4, 1.5, 1.1), 's': (0.1, 2.9, 1.05), 'f': (2.9, -.3, 1.1), 'b': (-1.5, -.6, 1.1)}
        bpy.data.objects['wall_back'].hide_render = view != 'b'
        bpy.data.objects['wall'].hide_render = view == 'b'
        bpy.data.objects['wall2'].hide_render = view == 's'
        camera('c', locs[view], (0, 0, .95), {'q': 42, 's': 45, 'f': 45, 'b': 24}[view])
        render(f'/tmp/_p{i}.png'); imgs.append(Image.open(f'/tmp/_p{i}.png'))
    im = Image.new('RGB', (sum(i.width for i in imgs), imgs[0].height)); x = 0
    for i in imgs: im.paste(i, (x, 0)); x += i.width
    im.save(out)
