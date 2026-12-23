"""Ben's hair before (mpfb_ingame/Ben.blend, flat ORM 1/0.6/0, flat normal) vs after (phase2/Ben/Ben.blend) under an
outdoor-like light (bright sky dome + warm sun from above), the setup where the grey crown sheen showed in Unreal."""
import bpy, sys
sys.path.insert(0, '/home/claude/art/scripts/mpfb')
import rkit
from PIL import Image, ImageDraw
ims = []
for label, path in (('BEFORE (ORM 1/0.60/0, flat normal)', '/home/claude/art/mpfb_ingame/Ben.blend'),
                    ('AFTER (strand AO, rough .83-.95, strand normal, dark scalp)', '/home/claude/art/phase2/Ben/Ben.blend')):
    bpy.ops.wm.open_mainfile(filepath=path)
    arm = bpy.data.objects['Armature']; arm.animation_data_create()
    act = bpy.data.actions['A_Idle']; arm.animation_data.action = act
    try: arm.animation_data.action_slot = act.slots[0]
    except Exception: pass
    bpy.context.scene.frame_set(0); bpy.context.view_layer.update()
    h = arm.matrix_world @ arm.pose.bones['head'].head
    rkit.world((.75, .85, 1.0), 1.6)
    rkit.light('sun', 'SUN', (3, 2, 6), 3.5, (1, .9, .75), .02, (0, 0, 0))
    rkit.render_setup((420, 420), 40, exposure=-.2)
    row = []
    for i, (off, tz) in enumerate((((.55, -.42, .18), .1), ((.45, .5, .35), .11), ((-.1, -.6, .45), .12))):
        rkit.camera(f'c{i}', (h.x + off[0], h.y + off[1], h.z + off[2]), (h.x + .02, h.y, h.z + tz), 70)
        p = f'/tmp/_hab_{len(ims)}_{i}.png'; rkit.render(p); row.append(Image.open(p).convert('RGB'))
    ims.append((label, row))
W = Image.new('RGB', (420 * 3, 840), 'white'); d = ImageDraw.Draw(W)
for r, (label, row) in enumerate(ims):
    for i, im in enumerate(row): W.paste(im, (420 * i, 420 * r))
    d.rectangle((0, 420 * r, 420 * 3, 420 * r + 16), fill=(255, 255, 255)); d.text((6, 420 * r + 3), label, fill=(0, 0, 0))
W.save('/home/claude/art/phase2/review/Ben_hair_before_after.png')
