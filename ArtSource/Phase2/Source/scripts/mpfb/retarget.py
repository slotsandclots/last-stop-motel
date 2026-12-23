"""Retarget Quaternius UAL clips onto the MPFB game_engine rig by bone-name mapping and bake keyframes.
Usage: python -I retarget.py <in.blend> <out.blend> Clip=SrcAction [Clip=SrcAction ...]
Method: per bone, world-space rotation transfer with a per-bone swing correction that maps the UAL rest (T-pose)
bone direction onto the MPFB rest (A-pose) bone direction; pelvis translation scaled by leg-length ratio."""
import bpy, sys, json, math
from mathutils import Matrix, Vector, Quaternion

UAL1 = '/home/claude/mpfbx/ual/UniversalAnimationLibrary/Universal Animation Library[Standard]/Unreal-Godot/UAL1_Standard.glb'
UAL2 = '/home/claude/mpfbx/ual/UniversalAnimationLibrary2/Universal Animation Library 2[Standard]/Unreal-Godot/UAL2_Standard.glb'
inp, outp = sys.argv[1], sys.argv[2]
clips = dict(a.split('=') for a in sys.argv[3:])
bpy.ops.wm.open_mainfile(filepath=inp)
tgt = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
before = set(bpy.data.objects)
need2 = any(v not in ('Idle_Loop', 'Walk_Loop', 'Idle_Talking_Loop', 'Walk_Formal_Loop', 'Interact', 'Sitting_Idle_Loop') for v in clips.values())
bpy.ops.import_scene.gltf(filepath=UAL2 if need2 else UAL1)
new = [o for o in bpy.data.objects if o not in before]
src = [o for o in new if o.type == 'ARMATURE'][0]
for o in new:
    if o.type == 'MESH': o.hide_render = True; o.hide_viewport = True

NAME_MAP = {'Root': 'root', 'head': 'Head'}
# MPFB's rest neck already leans forward (anatomical); UAL's T-pose neck is vertical, so its forward-tilt deltas
# double up. Pitch the upper trunk back a little in world space (negative = head top toward the back).
PITCH = {'spine_03': -3.0, 'neck_01': -9.0, 'head': -13.0}
bones = [b for b in tgt.data.bones]          # parents come before children in this list
order = []
def walk(b):
    order.append(b)
    for c in b.children: walk(c)
for b in bones:
    if b.parent is None: walk(b)

pairs = []
for b in order:
    sn = NAME_MAP.get(b.name, b.name)
    if sn in src.data.bones: pairs.append((b.name, sn))
print('mapped', len(pairs), 'of', len(order), 'unmapped:', [b.name for b in order if NAME_MAP.get(b.name, b.name) not in src.data.bones])

Ws, Wt = src.matrix_world, tgt.matrix_world
src_rest = {b.name: Ws @ b.matrix_local for b in src.data.bones}
tgt_rest = {b.name: Wt @ b.matrix_local for b in tgt.data.bones}
# swing: rotation taking the source rest bone direction to the target rest bone direction (world)
swing = {}
for tn, sn in pairs:
    ds = (src_rest[sn].to_3x3() @ Vector((0, 1, 0))).normalized()
    dt = (tgt_rest[tn].to_3x3() @ Vector((0, 1, 0))).normalized()
    swing[tn] = ds.rotation_difference(dt)
    # trunk bones: both rests are upright/neutral, so transfer the raw world delta (no swing); a swing here would
    # tip the head/torso by the difference in how each rig places its spine/head bones inside the body
    if tn in ('Root', 'pelvis', 'spine_01', 'spine_02', 'spine_03', 'neck_01', 'head', 'clavicle_l', 'clavicle_r'):
        swing[tn] = Quaternion()
# root bones / pelvis keep their own rest orientation difference without swing (vertical bones)
src_leg = (src_rest['thigh_l'].translation - src_rest['foot_l'].translation).length + 0.0
tgt_leg = (tgt_rest['thigh_l'].translation - tgt_rest['foot_l'].translation).length
kscale = tgt_leg / src_leg
print('leg ratio', round(kscale, 3))

for pb in tgt.pose.bones: pb.rotation_mode = 'QUATERNION'
tgt.animation_data_create()
sc = bpy.context.scene
report = {}
for clip, sact in clips.items():
    act = bpy.data.actions[sact]
    src.animation_data_create(); src.animation_data.action = act
    try: src.animation_data.action_slot = act.slots[0]
    except Exception: pass
    f0, f1 = int(act.frame_range[0]), int(round(act.frame_range[1]))
    out = bpy.data.actions.new(clip); out.use_fake_user = True
    tgt.animation_data.action = out
    for f in range(f0, f1 + 1):
        sc.frame_set(f)
        sp = {b.name: Ws @ b.matrix for b in src.pose.bones}
        tpose = {}
        for b in order:
            tn = b.name; pb = tgt.pose.bones[tn]
            sn = NAME_MAP.get(tn, tn)
            par = b.parent
            # rest-relative transform of this bone w.r.t. parent
            if par is not None:
                rel = tgt_rest[par.name].inverted() @ tgt_rest[tn]
                base = tpose[par.name] @ rel
            else:
                base = tgt_rest[tn].copy()
            if sn in sp:
                Rs = sp[sn].to_quaternion(); Rs0 = src_rest[sn].to_quaternion()
                Rt = Rs @ Rs0.inverted() @ swing[tn].inverted() @ tgt_rest[tn].to_quaternion()
                if tn in PITCH: Rt = Quaternion((1, 0, 0), math.radians(PITCH[tn])) @ Rt
                loc = base.translation.copy()
                if tn == 'pelvis':
                    d = sp[sn].translation - src_rest[sn].translation
                    loc = tgt_rest[tn].translation + d * kscale
                world = Matrix.Translation(loc) @ Rt.to_matrix().to_4x4()
            else:
                world = base
            tpose[tn] = world
            basis = base.inverted() @ world
            pb.rotation_quaternion = basis.to_quaternion()
            pb.location = basis.translation if tn in ('pelvis',) else Vector((0, 0, 0))
            pb.keyframe_insert('rotation_quaternion', frame=f - f0)
            if tn == 'pelvis': pb.keyframe_insert('location', frame=f - f0)
    report[clip] = dict(source=sact, frames=f1 - f0 + 1, seconds=round((f1 - f0) / sc.render.fps, 3))
    print('baked', clip, report[clip])

# clean up source
src.animation_data.action = None
for o in new: bpy.data.objects.remove(o, do_unlink=True)
for a in list(bpy.data.actions):
    if a.name not in clips: bpy.data.actions.remove(a)
tgt.animation_data.action = None
for pb in tgt.pose.bones:
    pb.rotation_quaternion = (1, 0, 0, 0); pb.location = (0, 0, 0)
json.dump(report, open(outp.replace('.blend', '_anims.json'), 'w'), indent=1)
bpy.ops.wm.save_as_mainfile(filepath=outp)
