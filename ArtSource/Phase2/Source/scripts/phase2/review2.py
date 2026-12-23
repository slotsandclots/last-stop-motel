"""Phase 2 review renders (Cycles CPU, OIDN, small) into /home/claude/art/phase2/review/.
python -I review2.py <mode> [Names...]   modes: counter face lineup hurry dot hand"""
import bpy, sys, os, math
sys.path.insert(0, '/home/claude/art/scripts/mpfb'); sys.path.insert(0, '/home/claude/art/scripts/phase2')
import rkit
from chars2 import ORDER, GUESTS
from PIL import Image, ImageDraw
OUT = '/home/claude/art/phase2/review'; os.makedirs(OUT, exist_ok=True)
args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
mode = args[0]; names = args[1:] or ORDER


def open_char(n):
    import p2ctx
    bpy.ops.wm.open_mainfile(filepath=f'{p2ctx.out_dir(n)}/{n}.blend')
    sc = bpy.context.scene; sc.render.fps = 30
    return bpy.data.objects['Armature']


def use(arm, name):
    act = bpy.data.actions[name]; arm.animation_data_create(); arm.animation_data.action = act
    try: arm.animation_data.action_slot = act.slots[0]
    except Exception: pass
    return act


def idle_name(n): return 'A_IdleStaff' if n == 'Dot' else 'A_Idle'


def label(im, text):
    d = ImageDraw.Draw(im); d.rectangle((0, 0, im.size[0], 16), fill=(255, 255, 255)); d.text((5, 2), text, fill=(0, 0, 0)); return im


def strip(arm, act, frames, cam, tgt, lens, res, samples, title):
    rkit.render_setup(res, samples); rkit.camera('cam_s', cam, tgt, lens); use(arm, act)
    ims = []
    for f in frames:
        bpy.context.scene.frame_set(f); p = f'/tmp/_r2_{f}.png'; rkit.render(p); ims.append(Image.open(p).convert('RGB'))
    W = Image.new('RGB', (res[0] * len(ims), res[1]), 'white')
    for i, im in enumerate(ims): W.paste(im, (res[0] * i, 0))
    return label(W, f'{title} frames {frames}')


if mode == 'counter':
    for n in names:
        if n == 'Dot': continue
        arm = open_char(n); rkit.env_lobby(True); use(arm, 'A_Idle'); bpy.context.scene.frame_set(0)
        rkit.counter_view(f'{OUT}/{n}_counter.png', (560, 700), 40)
        print('wrote', n)
elif mode == 'face':
    for n in names:
        arm = open_char(n); rkit.env_lobby(False); use(arm, idle_name(n)); bpy.context.scene.frame_set(0); bpy.context.view_layer.update()
        h = arm.matrix_world @ arm.pose.bones['head'].head
        rkit.render_setup((400, 400), 40, exposure=-1.0)
        ims = []
        for i, (off, lens) in enumerate((((.75, 0, .08), 85), ((.6, -.42, .1), 85), ((0, -.75, .08), 85))):
            rkit.camera(f'cf{i}', (h.x + off[0], h.y + off[1], h.z + off[2]), (h.x + .03, h.y, h.z + .07), lens)
            p = f'/tmp/_r2f{i}.png'; rkit.render(p); ims.append(Image.open(p).convert('RGB'))
        W = Image.new('RGB', (1200, 400)); [W.paste(im, (400 * i, 0)) for i, im in enumerate(ims)]
        label(W, f'{n}: face front / 3-4 (right side) / profile, {idle_name(n)} frame 0').save(f'{OUT}/{n}_face.png'); print('wrote', n)
elif mode == 'lineup':
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene; sc.render.fps = 30
    for k, n in enumerate(names):
        with bpy.data.libraries.load(f'/home/claude/art/phase2/{n}/{n}.blend', link=False) as (src, dst):
            dst.objects = list(src.objects); dst.actions = [a for a in src.actions if a == idle_name(n)]
        for o in dst.objects:
            if o is not None: sc.collection.objects.link(o)
        arm = [o for o in dst.objects if o and o.type == 'ARMATURE'][0]
        arm.animation_data_create(); arm.animation_data.action = dst.actions[0]
        try: arm.animation_data.action_slot = dst.actions[0].slots[0]
        except Exception: pass
        arm.location = (0, (k - (len(names) - 1) / 2) * .95, 0)
    rkit.box('floor', (-4, -5, -.02), (4, 5, 0), rkit.lk_mat('lk_floor', '7A5A44', .7))
    rkit.box('wall', (-1.6, -5, 0), (-1.55, 5, 3.5), rkit.lk_mat('lk_wall', 'D8A98A', .9))
    rkit.light('key', 'AREA', (2.5, 2.5, 3.4), 520, (1, .84, .68), 3.0, (0, 0, 1.2))
    rkit.light('fill', 'AREA', (3.4, -2.5, 1.8), 380, (1, .9, .8), 3.0, (0, 0, 1.2))
    rkit.light('rim', 'AREA', (-1.2, -1.5, 2.6), 200, (1, .86, .7), 2.0, (0, 0, 1.5))
    rkit.world((1, .86, .74), .35)
    sc.frame_set(0)
    rkit.render_setup((1600, 760), 40)
    rkit.camera('cl', (7.4, 2.4, 1.35), (0, -.25, .92), 33)
    rkit.render(f'{OUT}/cast_lineup_front34.png')
    rkit.camera('cl2', (6.5, 0, 1.2), (0, 0, .92), 36)
    rkit.render(f'{OUT}/cast_lineup_front.png'); print('wrote lineup')
elif mode == 'hurry':
    for n in names:
        arm = open_char(n); rkit.env_lobby(False); bpy.data.objects['wall'].hide_render = True
        if n == 'Dot':
            a = strip(arm, 'A_Walk', [0, 3, 5, 8, 10, 13], (0, -4.3, 1.0), (0, 0, .85), 42, (240, 440), 16, f'{n} A_Walk side')
            b = strip(arm, 'A_Walk', [0, 3, 5, 8, 10, 13], (4.3, -.35, 1.0), (0, -.1, .85), 42, (240, 440), 16, f'{n} A_Walk front')
        else:
            a = strip(arm, 'A_Hurry', [0, 4, 7, 11, 15, 18], (0, -4.3, 1.0), (0, 0, .85), 42, (240, 440), 16, f'{n} A_Hurry side')
            b = strip(arm, 'A_Hurry', [0, 4, 7, 11, 15, 18], (4.3, -.35, 1.0), (0, -.1, .85), 42, (240, 440), 16, f'{n} A_Hurry front')
        W = Image.new('RGB', (a.size[0], a.size[1] * 2)); W.paste(a, (0, 0)); W.paste(b, (0, a.size[1]))
        W.save(f'{OUT}/{n}_gait_strip.png'); print('wrote', n)
elif mode == 'brisk':
    for n in names:
        arm = open_char(n); rkit.env_lobby(False); bpy.data.objects['wall'].hide_render = True
        act = bpy.data.actions['A_Brisk']; L = act.frame_range[1]; fr = [round(L * k / 6) for k in range(6)]
        a = strip(arm, 'A_Brisk', fr, (0, -4.3, 1.0), (0, 0, .85), 42, (200, 380), 8, f'{n} A_Brisk side')
        b = strip(arm, 'A_Brisk', fr, (4.3, -.35, 1.0), (0, -.1, .85), 42, (200, 380), 8, f'{n} A_Brisk front')
        W = Image.new('RGB', (a.size[0] * 2, a.size[1])); W.paste(a, (0, 0)); W.paste(b, (a.size[0], 0))
        W.save(f'{OUT}/{n}_brisk_strip.png'); print('wrote', n)
elif mode == 'dot':
    arm = open_char('Dot'); rkit.env_lobby(False)
    a = strip(arm, 'A_IdleStaff', [0, 30, 50, 80], (3.2, -2.2, 1.1), (0, 0, .9), 40, (300, 460), 20, 'Dot A_IdleStaff')
    b = strip(arm, 'A_Clean', [0, 8, 23, 45], (2.6, -2.6, 1.3), (.3, .1, .8), 40, (300, 460), 20, 'Dot A_Clean')
    W = Image.new('RGB', (a.size[0], a.size[1] * 2)); W.paste(a, (0, 0)); W.paste(b, (0, a.size[1]))
    W.save(f'{OUT}/Dot_staff_clean_strip.png'); print('wrote dot')
