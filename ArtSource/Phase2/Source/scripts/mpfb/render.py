"""Render views of a built character. python -I render.py <blend> <outdir> <views comma> [--action Idle --frame 10] [--samples N]"""
import bpy, sys, math, os
sys.path.insert(0, '/home/claude/art/scripts/mpfb')
import rkit
args = sys.argv[1:]
blend, outdir, views = args[0], args[1], args[2].split(',')
def opt(k, d=None):
    return args[args.index(k) + 1] if k in args else d
samples = int(opt('--samples', 48))
bpy.ops.wm.open_mainfile(filepath=blend)
arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
arm.rotation_euler[2] = math.radians(90)
act = opt('--action')
if act:
    arm.animation_data_create(); arm.animation_data.action = bpy.data.actions[act]
    try: arm.animation_data.action_slot = arm.animation_data.action.slots[0]
    except Exception: pass
    bpy.context.scene.frame_set(int(opt('--frame', 0)))
rkit.env_lobby(True)
os.makedirs(outdir, exist_ok=True)
if 'counter' in views: rkit.counter_view(f'{outdir}/counter.png', samples=samples)
if 'full' in views: rkit.full_views(f'{outdir}/full_front34.png', f'{outdir}/full_back.png', samples=samples)
if 'face' in views:
    for n in ('counter', 'countertop'): bpy.data.objects[n].hide_render = True
    rkit.render_setup((640, 640), samples)
    bpy.context.view_layer.update(); head = arm.matrix_world @ arm.pose.bones['head'].head
    rkit.camera('cam_face', (head.x + .9, head.y + .35, head.z + .08), (head.x, head.y, head.z + .07), 85)
    rkit.render(f'{outdir}/face.png')
if 'walk' in views:
    from PIL import Image, ImageDraw
    for n in ('counter', 'countertop'): bpy.data.objects[n].hide_render = True
    bpy.data.objects['wall2'].hide_render = False; bpy.data.objects['wall'].hide_render = True
    arm.animation_data_create(); act = bpy.data.actions['Walk']; arm.animation_data.action = act
    try: arm.animation_data.action_slot = act.slots[0]
    except Exception: pass
    if 'ceiling' not in bpy.data.objects:
        rkit.box('ceiling', (-3, -3, 3.25), (3, 3, 3.3), rkit.lk_mat('lk_ceil', 'E3C2A6', .9))
    bpy.data.objects['ceiling'].hide_render = False
    rkit.render_setup((400, 760), samples)
    rkit.camera('cam_side', (0, -4.2, 1.0), (0, 0, .92), 42)
    n = int(act.frame_range[1]); frames = [round(i * n / 4) for i in range(4)]
    ims = []
    for f in frames:
        bpy.context.scene.frame_set(f); rkit.render(f'/tmp/_walk_{f}.png'); ims.append(Image.open(f'/tmp/_walk_{f}.png').convert('RGB'))
    W = Image.new('RGB', (400 * 4, 760), 'white')
    d = ImageDraw.Draw(W)
    for i, (im, f) in enumerate(zip(ims, frames)):
        W.paste(im, (400 * i, 0)); d.text((400 * i + 8, 8), f'Walk frame {f}/{n} ({f / 24:.2f}s)', fill=(40, 30, 25))
    W.save(f'{outdir}/walk_side_4frames.png')
