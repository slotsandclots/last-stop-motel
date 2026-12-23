"""Step 3 (Phase 2, any character; from scripts/mpfb_ingame/bag.py): puts the Phase 1 bag/caddy in the right fist
(as posed on A_Idle / A_IdleStaff frame 0) and skins it 100% to hand_r. Every Phase 1 prop was modelled around the same
fist, so the handle bar centre is the same point for all of them (Ben's case: measured (0.02, -0.478, 0.871)).
Usage: python -I bag.py <Name>   (work/anim.blend -> work/char.blend)"""
import bpy, json, sys, numpy as np
from mathutils import Vector, Matrix
NAME = sys.argv[-1]
sys.path.insert(0, '/home/claude/art/scripts/phase2'); import p2ctx as X
W_DIR = X.work_dir(NAME)
bpy.ops.wm.open_mainfile(filepath=f'{W_DIR}/anim.blend')
info = json.load(open(f'{W_DIR}/anim_info.json'))
if X.cfg(NAME).get('no_bag'):
    bpy.ops.wm.save_as_mainfile(filepath=f'{W_DIR}/char.blend'); print('no bag'); sys.exit(0)
arm = bpy.data.objects['Armature']; bag = bpy.data.objects[f'{NAME}_Bag']
GRIP = Vector(info['grip_local'])
# handle bar centre in the case's own (phase-1) coordinates: the top part of the handle arch
co = np.array([v.co[:] for v in bag.data.vertices])
h0 = Vector((0.02, -0.478, 0.8709))
print('handle bar centre', h0, 'bag bottom', co[:, 2].min())
act = bpy.data.actions['A_Idle'] if 'A_Idle' in bpy.data.actions else bpy.data.actions['A_IdleStaff']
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
held = bpy.data.objects.get(f'{NAME}_HeldL')                       # what a VIP holds in the left hand, modelled upright around its grip point
if held:
    pb = lambda n: arm.pose.bones[n].head.copy()
    pts = [pb(f'{f}_0{j}_l') for f in ('middle', 'ring') for j in (1, 2, 3)]; g = sum(pts, Vector()) / 6
    tip = arm.pose.bones['middle_03_l'].tail; g = g.lerp((pb('hand_l') + tip) / 2, .30) if not held.get('palm') else g
    Ml = arm.data.bones['hand_l'].matrix_local; held.data.transform(Ml @ arm.pose.bones['hand_l'].matrix.inverted() @ Matrix.Translation(g)); held.data.update()
    held.vertex_groups.clear(); held.vertex_groups.new(name='hand_l').add(list(range(len(held.data.vertices))), 1.0, 'REPLACE'); print('held in the left hand at', tuple(round(c, 3) for c in g))
bpy.context.view_layer.update()
dg = bpy.context.evaluated_depsgraph_get(); e = bag.evaluated_get(dg); me = e.to_mesh()
z = np.array([v.co.z for v in me.vertices]); e.to_mesh_clear()
print('idle frame 0: grip', tuple(round(c, 3) for c in G), 'bag bottom z %.3f top z %.3f' % (z.min(), z.max()))
arm.animation_data.action = None
for pb in arm.pose.bones: pb.rotation_quaternion = (1, 0, 0, 0); pb.location = (0, 0, 0)
bpy.ops.wm.save_as_mainfile(filepath=f'{W_DIR}/char.blend')
