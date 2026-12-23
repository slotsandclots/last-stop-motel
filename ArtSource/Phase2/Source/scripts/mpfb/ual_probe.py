import bpy, sys
for o in list(bpy.data.objects): bpy.data.objects.remove(o)
p = '/home/claude/mpfbx/ual/UniversalAnimationLibrary/Universal Animation Library[Standard]/Unreal-Godot/UAL1_Standard.glb'
bpy.ops.import_scene.gltf(filepath=p)
for o in bpy.data.objects:
    print(o.name, o.type, o.parent.name if o.parent else None, tuple(round(x,3) for x in o.rotation_euler), tuple(round(x,3) for x in o.scale), o.dimensions[:])
arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
print(len(arm.data.bones))
for b in arm.data.bones:
    print(b.name, b.parent.name if b.parent else None, tuple(round(x, 3) for x in (arm.matrix_world @ b.head_local)), tuple(round(x, 3) for x in (arm.matrix_world @ b.tail_local)))
print("ACTIONS", [(a.name, tuple(a.frame_range)) for a in bpy.data.actions])
print("FPS", bpy.context.scene.render.fps); arm=[o for o in bpy.data.objects if o.type=="ARMATURE"][0]; print(arm.animation_data.action, [t.name for t in arm.animation_data.nla_tracks][:5] if arm.animation_data else None)
