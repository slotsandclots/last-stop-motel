import bpy, sys
sys.path.insert(0, '/home/claude/art/scripts/review'); import scene as S
sc, by = S.build(); S.set_state(by, 'clean')
mode = sys.argv[-1]
if mode == 'nosun': bpy.data.objects['LK_Sun'].hide_render = True
sc.cycles.samples = 16
S.render('cam_bed', f'/tmp/diag_bed_{mode}.png', (640, 360), 16)
