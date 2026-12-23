"""Step 7: re-import the FBX files into empty scenes and compare with Ben.blend: bone names/hierarchy, scale, facing,
frame ranges, and bone world positions per frame. Writes work/verify.json."""
import bpy, json, sys, numpy as np
from mathutils import Vector
NAME = sys.argv[-1]
sys.path.insert(0, '/home/claude/art/scripts/phase2'); import p2ctx as X
OUT = X.out_dir(NAME); W_DIR = X.work_dir(NAME)
CLIPS = tuple(json.load(open(f'{W_DIR}/rig_report.json'))['clips'])

# ---------------------------------------------------------------- reference from Ben.blend
bpy.ops.wm.open_mainfile(filepath=f'{OUT}/{NAME}.blend')
arm = bpy.data.objects['Armature']; sc = bpy.context.scene
ref = {'bones': {b.name: (b.parent.name if b.parent else None) for b in arm.data.bones},
       'rest': {b.name: list(arm.matrix_world @ b.head_local) for b in arm.data.bones},
       'slots': sorted({m.name for o in bpy.data.objects if o.type == 'MESH' for m in o.data.materials}), 'anim': {}}
for c in CLIPS:
    act = bpy.data.actions[c]; arm.animation_data.action = act
    try: arm.animation_data.action_slot = act.slots[0]
    except Exception: pass
    f1 = int(act.frame_range[1]); fr = sorted({0, f1 // 3, f1 // 2, f1})
    ref['anim'][c] = {'range': [int(act.frame_range[0]), f1], 'frames': {}}
    for f in fr:
        sc.frame_set(f)
        ref['anim'][c]['frames'][f] = {pb.name: list(arm.matrix_world @ pb.head) for pb in arm.pose.bones}
arm.animation_data.action = None


def fresh():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.render.fps = 30


res = {}
# ---------------------------------------------------------------- SK_Ben.fbx
fresh()
bpy.ops.import_scene.fbx(filepath=f'{OUT}/SK_{NAME}.fbx')
arms = [o for o in bpy.data.objects if o.type == 'ARMATURE']; A = arms[0]
meshes = [o for o in bpy.data.objects if o.type == 'MESH']
bones = {b.name: (b.parent.name if b.parent else None) for b in A.data.bones}
dg = bpy.context.evaluated_depsgraph_get()
zs = []
for o in meshes:
    e = o.evaluated_get(dg); me = e.to_mesh()
    co = np.array([(e.matrix_world @ v.co)[:] for v in me.vertices]); zs.append(co); e.to_mesh_clear()
allco = np.concatenate(zs)
W = lambda n: A.matrix_world @ A.data.bones[n].head_local
eyes = [o for o in meshes if 'eyes' in o.name.lower()][0]
eye_c = np.mean([(eyes.matrix_world @ v.co)[:] for v in eyes.data.vertices], 0)
head = W('head')
rest_err = max((W(n) - Vector(p)).length for n, p in ref['rest'].items())
slots = sorted({m.name.split('.')[0] for o in meshes for m in o.data.materials})
res['SK'] = dict(
    armature_objects=[o.name for o in arms], armature_scale=[round(x, 4) for x in A.matrix_world.to_scale()],
    bones=len(bones), same_bone_names=set(bones) == set(ref['bones']), same_hierarchy=bones == ref['bones'],
    root=[n for n, p in bones.items() if p is None], rest_bone_pos_max_err_mm=round(rest_err * 1000, 3),
    meshes=sorted(o.name for o in meshes), slots=slots, same_slots=slots == ref['slots'],
    height_m=round(float(allco[:, 2].max()), 4), min_z_m=round(float(allco[:, 2].min()), 4),
    eyes_ahead_of_head_bone_m=round(float(eye_c[0] - head.x), 3),
    hand_r=[round(x, 3) for x in W('hand_r')], hand_l=[round(x, 3) for x in W('hand_l')],
    ball_l=[round(x, 3) for x in W('ball_l')], foot_l=[round(x, 3) for x in W('foot_l')],
    tris=sum(len(o.data.loop_triangles) if (o.data.calc_loop_triangles() or True) else 0 for o in meshes))
r = res['SK']
r['faces_plus_x'] = r['eyes_ahead_of_head_bone_m'] > .05 and r['ball_l'][0] > r['foot_l'][0]
r['right_hand_minus_y'] = r['hand_r'][1] < -.3 and r['hand_l'][1] > .3
print('SK_' + NAME, json.dumps(r))

# ---------------------------------------------------------------- A_*.fbx
for c in CLIPS:
    fresh()
    bpy.ops.import_scene.fbx(filepath=f'{OUT}/anims/{c}.fbx', anim_offset=0.0)   # Blender's importer shifts by +1 frame by default
    A = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
    acts = list(bpy.data.actions)
    act = A.animation_data.action
    fr0, fr1 = act.frame_range
    bones = {b.name: (b.parent.name if b.parent else None) for b in A.data.bones}
    errs = {}
    for f, pos in ref['anim'][c]['frames'].items():
        bpy.context.scene.frame_set(int(f))
        errs[f] = max((A.matrix_world @ A.pose.bones[n].head - Vector(p)).length for n, p in pos.items())
    res[c] = dict(actions=[a.name for a in acts], frame_range=[round(fr0, 3), round(fr1, 3)], ref_range=ref['anim'][c]['range'],
                  bones=len(bones), same_hierarchy=bones == ref['bones'], meshes=len([o for o in bpy.data.objects if o.type == 'MESH']),
                  armature_scale=[round(x, 4) for x in A.matrix_world.to_scale()],
                  bone_pos_max_err_mm={int(k): round(v * 1000, 3) for k, v in errs.items()})
    print(c, json.dumps(res[c]))
json.dump(res, open(f'{W_DIR}/verify.json', 'w'), indent=1)
ok = (res['SK']['same_hierarchy'] and res['SK']['faces_plus_x'] and res['SK']['right_hand_minus_y']
      and res['SK']['rest_bone_pos_max_err_mm'] < 1 and abs(res['SK']['min_z_m']) < .005
      and all(res[c]['same_hierarchy'] and max(res[c]['bone_pos_max_err_mm'].values()) < 1 for c in CLIPS))
print('VERIFY', 'OK' if ok else 'PROBLEMS')
