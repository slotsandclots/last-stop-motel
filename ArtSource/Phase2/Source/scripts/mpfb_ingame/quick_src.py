"""Workbench side-view strip of a raw retargeted clip (debug). args: clip nframes out.png"""
import bpy, sys, math
sys.path.insert(0, '/home/claude/art/scripts/mpfb_ingame')
import rig as RG
from PIL import Image
clip, nf, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
bpy.ops.wm.open_mainfile(filepath='/home/claude/art/mpfb_ingame/work/prep.blend')
arm = bpy.data.objects['Armature']
R = RG.Rig(arm)
src, made = RG.import_ual()
rt = RG.Retarget(R, src)
act = rt.use(clip); L = act.frame_range[1]
frames = [rt.sample(L * i / nf) for i in range(nf)]
out_act = bpy.data.actions.new('dbg')
R.key(out_act, frames)
src.animation_data.action = None
for o in made: o.hide_render = True
sc = bpy.context.scene
sc.render.engine = 'CYCLES'; sc.cycles.samples = 6; sc.cycles.use_denoising = False; sc.render.resolution_x, sc.render.resolution_y = 300, 520
w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[1].default_value = 1.5
cd = bpy.data.cameras.new('c'); cd.lens = 40; cam = bpy.data.objects.new('c', cd); sc.collection.objects.link(cam)
cam.location = (0, -4.5, 1.0); cam.rotation_euler = (math.radians(90), 0, 0); sc.camera = cam
ims = []
for i in range(nf):
    sc.frame_set(i); sc.render.filepath = f'/tmp/_q{i}.png'; bpy.ops.render.render(write_still=True)
    ims.append(Image.open(f'/tmp/_q{i}.png').convert('RGB'))
Wd = Image.new('RGB', (300 * nf, 520)); [Wd.paste(im, (300 * i, 0)) for i, im in enumerate(ims)]; Wd.save(out)
