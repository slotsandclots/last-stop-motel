"""Generated guests review renders (Cycles CPU, small) into generated/review/.
python -I genreview.py lineup|counters|mixed|faces [Names...]"""
import bpy, sys, os, math
sys.path.insert(0, '/home/claude/art/scripts/mpfb'); sys.path.insert(0, '/home/claude/art/scripts/phase2')
import rkit, p2ctx as X
from PIL import Image, ImageDraw
OUT = f'{X.GEN}/review'; os.makedirs(OUT, exist_ok=True)
args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
mode = args[0]; names = args[1:] or sorted(n for n in os.listdir(X.GEN) if X.is_gen(n) and n not in X.BRIEF_IDS)


def label(im, text, h=16):
    d = ImageDraw.Draw(im); d.rectangle((0, 0, im.size[0], h), fill=(255, 255, 255)); d.text((4, 2), text, fill=(0, 0, 0)); return im


def load_char(n, loc=(0, 0, 0)):
    with bpy.data.libraries.load(f'{X.out_dir(n)}/{n}.blend', link=False) as (src, dst):
        dst.objects = list(src.objects); dst.actions = [a for a in src.actions if a in ('A_Idle', 'A_IdleStaff')]
    for o in dst.objects:
        if o is not None: bpy.context.scene.collection.objects.link(o)
    arm = [o for o in dst.objects if o and o.type == 'ARMATURE'][0]
    arm.animation_data_create(); arm.animation_data.action = dst.actions[0]
    try: arm.animation_data.action_slot = dst.actions[0].slots[0]
    except Exception: pass
    arm.location = loc
    return arm, dst.objects


def lineup_scene(ns, spacing, path, res, cam, tgt, lens, **kw):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene; sc.render.fps = 30
    for k, n in enumerate(ns): load_char(n, (0, (k - (len(ns) - 1) / 2) * spacing, 0))
    W = len(ns) * spacing / 2 + 3
    rkit.box('floor', (-4, -W, -.02), (6, W, 0), rkit.lk_mat('lk_floor', '7A5A44', .7))
    rkit.box('wall', (-1.6, -W, 0), (-1.55, W, 3.5), rkit.lk_mat('lk_wall', 'D8A98A', .9))
    rkit.light('key', 'AREA', (2.5, 2.5, 3.4), 520, (1, .84, .68), 3.0, (0, 0, 1.2))
    rkit.light('fill', 'AREA', (3.4, -2.5, 1.8), 380, (1, .9, .8), 3.0, (0, 0, 1.2))
    rkit.light('rim', 'AREA', (-1.2, -1.5, 2.6), 200, (1, .86, .7), 2.0, (0, 0, 1.5))
    if len(ns) > 7:
        rkit.light('key2', 'AREA', (2.5, -4.5, 3.4), 520, (1, .84, .68), 3.0, (0, -3, 1.2))
        rkit.light('key3', 'AREA', (2.5, 6.5, 3.4), 400, (1, .84, .68), 3.0, (0, 4, 1.2))
    rkit.world((1, .86, .74), .35)
    sc.frame_set(0)
    rkit.render_setup(res, 40, **kw)
    rkit.camera('cl', cam, tgt, lens)
    rkit.render(path)


if mode == 'lineup':
    lineup_scene(names, .9, f'{OUT}/gen_lineup_front34.png', (2400, 820), (11.2, 3.0, 1.4), (0, -.95, .92), 31)
elif mode == 'mixed':
    hand = ['Ben', 'June', 'Maya', 'Ria', 'Cal', 'Sam']
    ns = [x for pair in zip(hand, names[:6]) for x in pair]
    lineup_scene(ns, .9, f'{OUT}/mixed_lineup_front34.png', (2400, 820), (11.2, 3.0, 1.4), (0, -.95, .92), 31)
elif mode == 'counters':
    tiles = []
    for n in names:
        bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.render.fps = 30
        load_char(n); rkit.env_lobby(True); bpy.context.scene.frame_set(0)
        rkit.render_setup((400, 500), 32)
        rkit.camera('cam_counter', (1.6, 0, 1.65), (0, 0, 1.42), 48)
        p = f'/tmp/_gc_{n}.png'; rkit.render(p); tiles.append(label(Image.open(p).convert('RGB'), n))
    cols = 6; rows = (len(tiles) + cols - 1) // cols
    S = Image.new('RGB', (400 * cols, 500 * rows), 'white')
    for i, t in enumerate(tiles): S.paste(t, ((i % cols) * 400, (i // cols) * 500))
    S.save(f'{OUT}/gen_counter_sheet.png')
elif mode == 'faces':
    tiles = []
    for n in names:
        bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.render.fps = 30
        arm, _ = load_char(n); rkit.env_lobby(False); bpy.context.scene.frame_set(0); bpy.context.view_layer.update()
        h = arm.matrix_world @ arm.pose.bones['head'].head
        rkit.render_setup((300, 300), 24, exposure=-1.0); ims = []
        for i, (off, lens) in enumerate((((.75, 0, .08), 85), ((.6, -.42, .1), 85))):
            rkit.camera(f'cf{i}', (h.x + off[0], h.y + off[1], h.z + off[2]), (h.x + .03, h.y, h.z + .07), lens)
            p = f'/tmp/_gf{i}.png'; rkit.render(p); ims.append(Image.open(p).convert('RGB'))
        rkit.render_setup((220, 600), 16); rkit.camera('cb', (3.4, 1.2, 1.0), (0, 0, .88), 40)
        p = '/tmp/_gfb.png'; rkit.render(p); ims.append(Image.open(p).convert('RGB').resize((110, 300)))
        W = Image.new('RGB', (710, 300), 'white'); W.paste(ims[0], (0, 0)); W.paste(ims[1], (300, 0)); W.paste(ims[2], (600, 0))
        tiles.append(label(W, n))
    S = Image.new('RGB', (710 * 2, 300 * ((len(tiles) + 1) // 2)), 'white')
    for i, t in enumerate(tiles): S.paste(t, ((i % 2) * 710, (i // 2) * 300))
    S.save(f'{OUT}/_faces_{"_".join(names) if len(names) < 4 else "briefs" if names[0] in X.BRIEF_IDS else "all"}.png')
elif mode == 'briefs':
    ns = args[1:] or list(X.BRIEF_IDS)
    lineup_scene(ns, .9, f'{OUT}/briefs_lineup.png', (2100, 1000), (9.0, 2.4, 1.35), (0, -.3, .92), 42, exposure=-.7)
    tiles = []
    for n in ns:
        bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.render.fps = 30
        arm, _ = load_char(n); rkit.env_lobby(True); bpy.context.scene.frame_set(0); bpy.context.view_layer.update()
        h = (arm.matrix_world @ arm.pose.bones['head'].head).z
        rkit.render_setup((520, 650), 40, exposure=-.7)
        rkit.camera('cam_counter', (1.6, 0, 1.65), (0, 0, h - .06), 48)      # eye 1.65 m, 1.6 m away, looking at the face
        p = f'/tmp/_gb_{n}.png'; rkit.render(p); tiles.append(label(Image.open(p).convert('RGB'), n))
    S = Image.new('RGB', (520 * 4, 650 * ((len(tiles) + 3) // 4)), 'white')
    for i, t in enumerate(tiles): S.paste(t, ((i % 4) * 520, (i // 4) * 650))
    S.save(f'{OUT}/briefs_counter.png')
elif mode == 'clerk':
    tiles = []
    for clip, fs in (('A_IdleStaff', (0,)), ('A_Serve', (0, 18, 45)), ('A_Nap', (0, 19))):
        for f in fs:
            for cam, tgt in (((1.75, 1.5, 1.6), (.1, 0, 1.1)), ((.2, 3.0, 1.2), (.1, 0, .95))):
                bpy.ops.wm.read_factory_settings(use_empty=True); bpy.context.scene.render.fps = 30
                load_char('Clerk'); rkit.env_lobby(clip == 'A_Serve')
                for nm in ('counter', 'countertop', 'wall2'): bpy.data.objects[nm].hide_render = nm == 'wall2' or clip != 'A_Serve'
                arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
                with bpy.data.libraries.load(f"{X.out_dir('Clerk')}/Clerk.blend", link=False) as (src, dst): dst.actions = [clip]
                arm.animation_data.action = dst.actions[0]; arm.animation_data.action_slot = dst.actions[0].slots[0]
                bpy.context.scene.frame_set(f); rkit.render_setup((400, 500), 24); rkit.camera('c', cam, tgt, 40)
                rkit.render('/tmp/_ck.png'); tiles.append(label(Image.open('/tmp/_ck.png').convert('RGB'), f'{clip} f{f}'))
    S = Image.new('RGB', (2400, 1000), 'white')
    for i, t in enumerate(tiles): S.paste(t, ((i // 2) * 400, (i % 2) * 500))
    S.save(f'{OUT}/briefs_clerk_clips.png')
print('wrote', mode)
