"""Step 8: review renders (Cycles CPU, small) of the exported Ben.blend in the phase-1 lobby set.
python -I review.py [which ...]  which in: hurry idle counter front hand opaque  (default: all)"""
import bpy, sys, os, math
sys.path.insert(0, '/home/claude/art/scripts/mpfb')
import rkit
from PIL import Image, ImageDraw
OUT = '/home/claude/art/mpfb_ingame/review'; os.makedirs(OUT, exist_ok=True)
which = sys.argv[1:] or ['hurry', 'idle', 'idlefront', 'counter', 'front', 'hand', 'head', 'opaque']
bpy.ops.wm.open_mainfile(filepath='/home/claude/art/mpfb_ingame/Ben.blend')
sc = bpy.context.scene; sc.render.fps = 30
arm = bpy.data.objects['Armature']
rkit.env_lobby(True)
rkit.box('ceiling', (-3, -3, 3.25), (3, 3, 3.3), rkit.lk_mat('lk_ceil', 'E3C2A6', .9))


def use(name):
    act = bpy.data.actions[name]; arm.animation_data_create(); arm.animation_data.action = act
    try: arm.animation_data.action_slot = act.slots[0]
    except Exception: pass
    return act


def show(counter=False, wall=True, back=False):
    for n in ('counter', 'countertop'): bpy.data.objects[n].hide_render = not counter
    bpy.data.objects['wall'].hide_render = not wall; bpy.data.objects['wall_back'].hide_render = not back
    bpy.data.objects['wall2'].hide_render = False


def strip(name, frames, cam, tgt, lens, res, label, fname, samples=20):
    act = use(name); rkit.render_setup(res, samples)
    rkit.camera('cam_' + fname, cam, tgt, lens)
    ims = []
    for f in frames:
        sc.frame_set(f); p = f'/tmp/_rv_{fname}_{f}.png'; rkit.render(p); ims.append(Image.open(p).convert('RGB'))
    W = Image.new('RGB', (res[0] * len(ims), res[1]), 'white'); d = ImageDraw.Draw(W)
    n = int(act.frame_range[1])
    for i, (im, f) in enumerate(zip(ims, frames)):
        W.paste(im, (res[0] * i, 0)); d.text((res[0] * i + 6, 6), f'{label} {f}/{n} ({f / 30:.2f}s)', fill=(30, 25, 20))
    W.save(f'{OUT}/{fname}.png'); print('wrote', f'{OUT}/{fname}.png')


if 'hurry' in which:      # right side (bag side), 6 frames over the 22-frame loop
    show(counter=False, wall=False)
    strip('A_Hurry', [0, 4, 7, 11, 15, 18], (0, -4.3, 1.0), (0, 0, .9), 42, (300, 560), 'A_Hurry', 'hurry_side_6frames')
if 'idle' in which:
    show(counter=False, wall=False)
    strip('A_Idle', [0, 19, 38, 56], (0, -4.3, 1.0), (0, 0, .9), 42, (300, 560), 'A_Idle', 'idle_side_4frames')
if 'front' in which:      # bag vs leg clearance, seen from the front (player side)
    show(counter=False, wall=True)
    strip('A_Hurry', [0, 4, 7, 11, 15, 18], (4.3, -.35, 1.0), (0, -.1, .85), 42, (300, 560), 'A_Hurry', 'hurry_front_6frames')
if 'idlefront' in which:  # bag vs leg clearance in the idle, from the front
    show(counter=False, wall=True)
    strip('A_Idle', [0, 19, 38, 56], (4.3, -.35, 1.0), (0, -.1, .85), 42, (300, 560), 'A_Idle', 'idle_front_4frames')
if 'counter' in which:    # player eye 1.65 m, 1.5 m in front, counter top 1.075 m
    show(counter=True, wall=True)
    use('A_Idle'); sc.frame_set(0)
    rkit.render_setup((640, 800), 48)
    rkit.camera('cam_counter', (1.5, 0, 1.65), (0, 0, 1.42), 48)
    rkit.render(f'{OUT}/counter_idle.png'); print('wrote counter')
if 'hand' in which:       # close-up of the fist on the case handle (idle frame 0), from the outside and the front
    show(counter=False, wall=False)
    use('A_Idle'); sc.frame_set(0); bpy.context.view_layer.update()
    g = arm.matrix_world @ arm.pose.bones['middle_01_r'].head
    rkit.render_setup((420, 420), 32)
    ims = []
    for i, (cam, lens) in enumerate((((g.x + .1, g.y - .75, g.z + .15), 50), ((g.x + .7, g.y - .25, g.z + .12), 50), ((g.x - .5, g.y - .6, g.z - .05), 50))):
        rkit.camera(f'cam_hand{i}', cam, (g.x, g.y, g.z - .03), lens); p = f'/tmp/_rv_hand{i}.png'; rkit.render(p); ims.append(Image.open(p).convert('RGB'))
    W = Image.new('RGB', (420 * len(ims), 420)); [W.paste(im, (420 * i, 0)) for i, im in enumerate(ims)]
    W.save(f'{OUT}/hand_grip_idle.png'); print('wrote hand')
if 'opaque' in which:     # what the hair/brows/lashes look like with alpha ignored (opaque master material as-is)
    for m in ('ben_hair', 'ben_browlash'):
        nt = bpy.data.materials[m].node_tree; p = [n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'][0]
        for l in list(p.inputs['Alpha'].links): nt.links.remove(l)
        p.inputs['Alpha'].default_value = 1
    show(counter=True, wall=True)
    use('A_Idle'); sc.frame_set(0)
    rkit.render_setup((640, 800), 40)
    rkit.camera('cam_counter2', (1.5, 0, 1.65), (0, 0, 1.42), 48)
    rkit.render(f'{OUT}/counter_idle_OPAQUE_hair_test.png'); print('wrote opaque')
if 'head' in which:       # hair close-ups (3/4 front, side, back), masked (as Unreal Masked) and opaque (alpha ignored)
    show(counter=False, wall=True, back=False)
    use('A_Idle'); sc.frame_set(0); bpy.context.view_layer.update()
    h = arm.matrix_world @ arm.pose.bones['head'].head
    tgt = (h.x + .03, h.y, h.z + .1)
    rkit.render_setup((300, 300), 24)
    rows = []
    for mode in ('masked', 'opaque'):
        if mode == 'opaque':
            for m in ('ben_hair', 'ben_browlash'):
                nt = bpy.data.materials[m].node_tree; p = [n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'][0]
                for l in list(p.inputs['Alpha'].links): nt.links.remove(l)
                p.inputs['Alpha'].default_value = 1
        ims = []
        for i, off in enumerate(((.55, .35, .05), (0, -.65, .05), (-.6, -.15, .08))):
            bpy.data.objects['wall'].hide_render = off[0] < 0
            rkit.camera(f'cam_head{mode}{i}', (h.x + off[0], h.y + off[1], h.z + .1 + off[2]), tgt, 85)
            p = f'/tmp/_rv_head_{mode}{i}.png'; rkit.render(p); ims.append(Image.open(p).convert('RGB'))
        rows.append(ims)
    W = Image.new('RGB', (900, 600)); d = ImageDraw.Draw(W)
    for r, ims in enumerate(rows):
        for i, im in enumerate(ims): W.paste(im, (300 * i, 300 * r))
        d.text((6, 300 * r + 6), ('MASKED (alpha clip 0.33)', 'OPAQUE (alpha ignored)')[r], fill=(20, 20, 20))
    W.save(f'{OUT}/hair_masked_vs_opaque.png'); print('wrote head')
