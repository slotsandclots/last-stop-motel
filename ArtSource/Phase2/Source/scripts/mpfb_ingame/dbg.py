"""Debug strip renders. python -I dbg.py <blend> <action> <frames,comma> <out.png> [side|front|hand|back] [res]"""
import bpy, sys, math
from PIL import Image
from mathutils import Vector
blend, actn, frames, out = sys.argv[1], sys.argv[2], [int(x) for x in sys.argv[3].split(',')], sys.argv[4]
view = sys.argv[5] if len(sys.argv) > 5 else 'side'
res = int(sys.argv[6]) if len(sys.argv) > 6 else 300
bpy.ops.wm.open_mainfile(filepath=blend)
arm = bpy.data.objects['Armature']; act = bpy.data.actions[actn]
arm.animation_data_create(); arm.animation_data.action = act
try: arm.animation_data.action_slot = act.slots[0]
except Exception: pass
sc = bpy.context.scene
sc.render.engine = 'CYCLES'; sc.cycles.samples = 8; sc.cycles.use_denoising = False
w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[1].default_value = 1.6
H = int(res * 1.7) if view != 'hand' else res
sc.render.resolution_x, sc.render.resolution_y = res, H
# floor grid for foot contact
bpy.ops.mesh.primitive_plane_add(size=6); fl = bpy.context.active_object
m = bpy.data.materials.new('fl'); m.use_nodes = True; nt = m.node_tree
ck = nt.nodes.new('ShaderNodeTexChecker'); ck.inputs['Scale'].default_value = 30
nt.links.new(ck.outputs['Color'], nt.nodes['Principled BSDF'].inputs['Base Color']); fl.data.materials.append(m)
cd = bpy.data.cameras.new('c'); cam = bpy.data.objects.new('c', cd); sc.collection.objects.link(cam); sc.camera = cam
def look(loc, tgt, lens):
    cam.location = loc; cd.lens = lens
    cam.rotation_euler = (Vector(tgt) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
import os
for n in os.environ.get('HIDE', '').split(','):
    if n in bpy.data.objects: bpy.data.objects[n].hide_render = True
ims = []
for f in frames:
    sc.frame_set(f)
    if view == 'side': look((0, -4.2, .95), (0, 0, .9), 40)
    elif view == 'back': look((-0.3, -4.2, .95), (0, 0, .9), 40) ;
    elif view == 'front': look((4.2, -.6, .95), (0, -.05, .9), 40)
    elif view == 'rside': look((.4, -1.6, .75), (.02, -.33, .62), 40)
    elif view == 'hand':
        g = arm.matrix_world @ arm.pose.bones['middle_01_r'].head
        look((g.x + .05, g.y - .45, g.z + .1), g, 50)
    elif view == 'handf':
        g = arm.matrix_world @ arm.pose.bones['middle_01_r'].head
        look((g.x + .45, g.y - .1, g.z + .05), g, 50)
    elif view == 'handb':
        g = arm.matrix_world @ arm.pose.bones['middle_01_r'].head
        look((g.x + .05, g.y + .35, g.z - .05), g, 50)
    elif view == 'top':
        look((0.01, -0.0, 3.5), (0, 0, 0), 30)
    sc.render.filepath = f'/tmp/_d{f}.png'; bpy.ops.render.render(write_still=True)
    ims.append(Image.open(f'/tmp/_d{f}.png').convert('RGB'))
Wd = Image.new('RGB', (res * len(ims), H)); [Wd.paste(im, (res * i, 0)) for i, im in enumerate(ims)]; Wd.save(out)
