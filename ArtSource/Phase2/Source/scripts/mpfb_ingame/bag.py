"""Step 3: puts the tool case in Ben's right fist (as posed on A_Idle frame 0) and skins it 100% to hand_r.
Usage: python -I bag.py   (work/anim.blend -> work/ben.blend)"""
import bpy, json, numpy as np
from mathutils import Vector, Matrix
W_DIR = '/home/claude/art/mpfb_ingame/work'
bpy.ops.wm.open_mainfile(filepath=f'{W_DIR}/anim.blend')
info = json.load(open(f'{W_DIR}/anim_info.json'))
arm = bpy.data.objects['Armature']; bag = bpy.data.objects['Ben_Bag']
GRIP = Vector(info['grip_local'])
# handle bar centre in the case's own (phase-1) coordinates: the top part of the handle arch
co = np.array([v.co[:] for v in bag.data.vertices])
hand_part = (co[:, 2] > .797) & (co[:, 0] > -.07) & (co[:, 0] < .11) & (co[:, 1] > -.495) & (co[:, 1] < -.46)
top = co[hand_part & (co[:, 2] > co[hand_part, 2].max() - .03)]
h0 = Vector(((co[hand_part, 0].min() + co[hand_part, 0].max()) / 2, top[:, 1].mean(), top[:, 2].mean()))
print('handle bar centre', h0, 'bag bottom', co[:, 2].min())
act = bpy.data.actions['A_Idle']
arm.animation_data.action = act
try: arm.animation_data.action_slot = act.slots[0]
except Exception: pass
bpy.context.scene.frame_set(0); bpy.context.view_layer.update()
Mi = arm.pose.bones['hand_r'].matrix.copy()
G = Mi @ GRIP
OFFSET = Vector((0, 0, float(info.get('bag_drop', 0.0))))
place = Matrix.Translation(G - h0 + OFFSET)
Mr = arm.data.bones['hand_r'].matrix_local
bag.data.transform(Mr @ Mi.inverted() @ place)
bag.data.update()
bag.parent = arm; bag.matrix_parent_inverse = Matrix.Identity(4); bag.matrix_world = Matrix.Identity(4)
vg = bag.vertex_groups.new(name='hand_r'); vg.add(list(range(len(bag.data.vertices))), 1.0, 'REPLACE')
mod = bag.modifiers.new('Armature', 'ARMATURE'); mod.object = arm
bpy.context.view_layer.update()
dg = bpy.context.evaluated_depsgraph_get(); e = bag.evaluated_get(dg); me = e.to_mesh()
z = np.array([v.co.z for v in me.vertices]); e.to_mesh_clear()
print('idle frame 0: grip', tuple(round(c, 3) for c in G), 'bag bottom z %.3f top z %.3f' % (z.min(), z.max()))
arm.animation_data.action = None
for pb in arm.pose.bones: pb.rotation_quaternion = (1, 0, 0, 0); pb.location = (0, 0, 0)
bpy.ops.wm.save_as_mainfile(filepath=f'{W_DIR}/ben.blend')
