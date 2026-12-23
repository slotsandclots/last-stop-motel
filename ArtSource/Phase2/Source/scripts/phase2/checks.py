"""Extra QA (bag verts within 14 cm of the right wrist = handle in the fist are skipped) per character (Phase 2): Unreal-space facing numbers (left toe, right hand in cm, Unreal Y = -Blender y),
bag/caddy penetration into the body/clothes (signed distance to the evaluated meshes, every 2nd frame of every clip).
python -I checks.py <Name>  -> build/<Name>/work/checks.json"""
import bpy, sys, json, numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
NAME = sys.argv[-1]
sys.path.insert(0, '/home/claude/art/scripts/phase2'); import p2ctx as X
bpy.ops.wm.open_mainfile(filepath=f'{X.out_dir(NAME)}/{NAME}.blend')
arm = bpy.data.objects['Armature']; sc = bpy.context.scene
b = arm.data.bones
ue = lambda v: [round(v.x * 100, 1), round(-v.y * 100, 1), round(v.z * 100, 1)]
res = dict(left_toe_ue_cm=ue(b['ball_l'].tail_local), right_hand_ue_cm=ue(b['hand_r'].head_local),
           facing_ok=b['ball_l'].tail_local.x > .1 and b['hand_r'].head_local.y < -.25)
bag = bpy.data.objects.get(f'{NAME}_Bag')
others = [o for o in bpy.data.objects if o.type == 'MESH' and o.name.split('_')[-1] in ('body', 'outfit', 'jacket', 'shoes')]
clips = {}
for act in [a for a in bpy.data.actions if a.name.startswith('A_') and bag]:
    arm.animation_data.action = act
    try: arm.animation_data.action_slot = act.slots[0]
    except Exception: pass
    worst, nin, wf = 0.0, 0, None
    for f in range(0, int(act.frame_range[1]) + 1, 2):
        sc.frame_set(f); dg = bpy.context.evaluated_depsgraph_get()
        V, F = [], []
        for o in others:
            e = o.evaluated_get(dg); me = e.to_mesh(); off = len(V)
            V += [(e.matrix_world @ v.co) for v in me.vertices]; F += [[i + off for i in p.vertices] for p in me.polygons]
            e.to_mesh_clear()
        bvh = BVHTree.FromPolygons(V, F)
        e = bag.evaluated_get(dg); me = e.to_mesh()
        cnt = 0
        hr = arm.matrix_world @ arm.pose.bones['hand_r'].head
        for v in me.vertices:
            p = e.matrix_world @ v.co
            if (p - hr).length < .14: continue          # handle inside the fist: expected
            loc, n, i, d = bvh.find_nearest(p, .05)
            if loc is not None and (p - loc).dot(n) < -.002:
                cnt += 1
                if d > worst: worst, wf = d, f
        e.to_mesh_clear(); nin = max(nin, cnt)
    clips[act.name] = dict(max_bag_verts_inside=nin, max_depth_mm=round(worst * 1000, 1), worst_frame=wf, bag_verts=len(bag.data.vertices))
res['bag_penetration'] = clips
json.dump(res, open(f'{X.work_dir(NAME)}/checks.json', 'w'), indent=1)
print('CHECKS', NAME, json.dumps(res))
