"""Step 5 (Phase 2, any character; from scripts/mpfb_ingame/export.py): SK_<Name>.fbx + <Name>.blend + anims/A_*.fbx into
/home/claude/art/phase2/<Name> (charkit FBX settings). Also writes work/rig_report.json (influences, unweighted verts,
tris, slots, height)."""
import bpy, sys, os, json, numpy as np
NAME = sys.argv[-1]
sys.path.insert(0, '/home/claude/art/scripts')
import charkit as C            # FBX_COMMON only (importing charkit creates phase1 dirs if missing; they exist)
sys.path.insert(0, '/home/claude/art/scripts/phase2'); import p2ctx as X
OUT = X.out_dir(NAME); W_DIR = X.work_dir(NAME)
os.makedirs(f'{OUT}/anims', exist_ok=True)
bpy.ops.wm.open_mainfile(filepath=f'{W_DIR}/char.blend')
sc = bpy.context.scene; sc.render.fps = 30
arm = bpy.data.objects['Armature']
assert arm.matrix_world == arm.matrix_world.Identity(4)
meshes = [o for o in bpy.data.objects if o.type == 'MESH' and o.parent == arm]
bones = {b.name for b in arm.data.bones}
rep = {'meshes': {}}
dg = bpy.context.evaluated_depsgraph_get()
tris = 0
for o in meshes:
    assert any(m.type == 'ARMATURE' and m.object == arm for m in o.modifiers), o.name
    names = {g.index: g.name for g in o.vertex_groups}
    bad = [n for n in names.values() if n not in bones]
    infl = [sum(1 for g in v.groups if g.weight > 1e-4 and names[g.group] in bones) for v in o.data.vertices]
    sums = [sum(g.weight for g in v.groups if names[g.group] in bones) for v in o.data.vertices]
    me = o.data; me.calc_loop_triangles(); t = len(me.loop_triangles); tris += t
    rep['meshes'][o.name] = dict(verts=len(me.vertices), tris=t, max_influences=max(infl), unweighted=sum(1 for k in infl if k == 0),
                                 non_bone_groups=bad, weight_sum_min=round(min(sums), 4), weight_sum_max=round(max(sums), 4),
                                 slots=[m.name for m in me.materials])
rep['tris_total'] = tris
rep['slots'] = sorted({m.name for o in meshes for m in o.data.materials})
zs = np.concatenate([np.array([(o.matrix_world @ v.co).z for v in o.data.vertices]) for o in meshes])
rep['rest_height_m'] = round(float(zs.max()), 4); rep['rest_min_z'] = round(float(zs.min()), 4)
rep['bones'] = len(bones)
print(json.dumps(rep, indent=1))
arm.animation_data_create(); arm.animation_data.action = None
for pb in arm.pose.bones: pb.rotation_quaternion = (1, 0, 0, 0); pb.location = (0, 0, 0)
bpy.ops.object.select_all(action='DESELECT')
for o in meshes + [arm]: o.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.export_scene.fbx(filepath=f'{OUT}/SK_{NAME}.fbx', use_selection=True, object_types={'ARMATURE', 'MESH'},
                         use_mesh_modifiers=True, bake_anim=False, **C.FBX_COMMON)
CLIPS = sorted(a.name for a in bpy.data.actions if a.name.startswith('A_'))
rep['clips'] = CLIPS
for name in CLIPS:
    act = bpy.data.actions[name]
    arm.animation_data.action = act
    try: arm.animation_data.action_slot = act.slots[0]
    except Exception: pass
    sc.frame_start, sc.frame_end = int(act.frame_range[0]), int(act.frame_range[1])
    bpy.ops.object.select_all(action='DESELECT'); arm.select_set(True); bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(filepath=f'{OUT}/anims/{name}.fbx', use_selection=True, object_types={'ARMATURE'},
                             bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False,
                             bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True,
                             bake_anim_simplify_factor=0.0, **C.FBX_COMMON)
    rep[name] = dict(frames=[int(act.frame_range[0]), int(act.frame_range[1])], fps=30,
                     length_s=round((act.frame_range[1] - act.frame_range[0]) / 30, 4))
arm.animation_data.action = None
sc.frame_start, sc.frame_end = 0, 75
json.dump(rep, open(f'{W_DIR}/rig_report.json', 'w'), indent=1)
bpy.ops.wm.save_as_mainfile(filepath=f'{OUT}/{NAME}.blend')
