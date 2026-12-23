"""Export SK_<Name>_MPFB.fbx (mesh + skeleton) and A_<Name>_<Clip>.fbx, plus a .blend copy and a rig/weights report.
Same FBX settings as the phase-1 pipeline (scripts/charkit.py FBX_COMMON). Untested in Unreal."""
import bpy, sys, json, numpy as np
name = sys.argv[1]
OUT = f'/home/claude/art/mpfb_test/{name}'
bpy.ops.wm.open_mainfile(filepath=f'/home/claude/art/mpfb_test/work/{name}.blend')
FBX_COMMON = dict(apply_scale_options='FBX_SCALE_ALL', axis_forward='-Z', axis_up='Y', add_leaf_bones=False,
                  primary_bone_axis='Y', secondary_bone_axis='X', use_armature_deform_only=True,
                  armature_nodetype='NULL', path_mode='STRIP', use_tspace=True, mesh_smooth_type='FACE')
arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
meshes = [o for o in bpy.data.objects if o.type == 'MESH' and o.parent == arm]
bones = {b.name for b in arm.data.bones}
rep = {}
for o in meshes:
    names = {g.index: g.name for g in o.vertex_groups}
    infl = [sum(1 for g in v.groups if g.weight > 1e-4 and names[g.group] in bones) for v in o.data.vertices]
    unweighted = sum(1 for k in infl if k == 0)
    rep[o.name] = dict(verts=len(o.data.vertices), max_influences=max(infl), over4=sum(1 for k in infl if k > 4), unweighted=unweighted)
print(json.dumps(rep, indent=1))
bpy.ops.object.select_all(action='DESELECT')
for o in meshes + [arm]: o.select_set(True)
bpy.context.view_layer.objects.active = arm
arm.animation_data.action = None if arm.animation_data else None
bpy.ops.export_scene.fbx(filepath=f'{OUT}/SK_{name}_MPFB.fbx', use_selection=True, object_types={'ARMATURE', 'MESH'},
                         use_mesh_modifiers=True, bake_anim=False, **FBX_COMMON)
for act in [a for a in bpy.data.actions]:
    arm.animation_data_create(); arm.animation_data.action = act
    try: arm.animation_data.action_slot = act.slots[0]
    except Exception: pass
    sc = bpy.context.scene; sc.frame_start, sc.frame_end = int(act.frame_range[0]), int(act.frame_range[1])
    bpy.ops.object.select_all(action='DESELECT'); arm.select_set(True); bpy.context.view_layer.objects.active = arm
    bpy.ops.export_scene.fbx(filepath=f'{OUT}/A_{name}_MPFB_{act.name}.fbx', use_selection=True, object_types={'ARMATURE'},
                             bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False,
                             bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True,
                             bake_anim_simplify_factor=0.0, **FBX_COMMON)
arm.animation_data.action = None
json.dump(rep, open(f'{OUT}/rig_report.json', 'w'), indent=1)
bpy.ops.wm.save_as_mainfile(filepath=f'{OUT}/{name}_MPFB.blend')
