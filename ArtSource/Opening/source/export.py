"""Writes the finished models: ArtSource/Opening for Unreal, and .glb copies for the cloud preview."""
import sys; sys.path.insert(0,'/tmp/own')
import bpy,os,shutil,json,math
from mathutils import Matrix
OUT=sys.argv[1]; GLB='/tmp/op/models'; os.makedirs(GLB,exist_ok=True); os.makedirs(OUT+'/textures',exist_ok=True); os.makedirs(OUT+'/anims',exist_ok=True)
FBX=dict(apply_scale_options='FBX_SCALE_ALL',axis_forward='-Z',axis_up='Y',add_leaf_bones=False,path_mode='STRIP',use_tspace=True,mesh_smooth_type='FACE')
SK=dict(primary_bone_axis='Y',secondary_bone_axis='X',use_armature_deform_only=True,armature_nodetype='NULL')
def sel(os_):
    bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in os_]; bpy.context.view_layer.objects.active=os_[0]
def cut(o,k):
    if k<1:
        m=o.modifiers.new('d','DECIMATE'); m.ratio=k; sel([o]); bpy.ops.object.modifier_apply(modifier='d')
tri=lambda o:(o.data.calc_loop_triangles(),len(o.data.loop_triangles))[1]
for f,parts in (('opening_truck',{'P_body':('PickupBody',(0,0,0)),'P_door':('PickupDoor',(.86,.90,0))}),('opening_props',{'P_wheel':('PickupWheel',(0,0,0)),'P_cargo':('PickupCargo',(0,0,0)),'P_cactus':('Cactus',(0,0,0))})):
    bpy.ops.wm.open_mainfile(filepath=f'/tmp/own/tk/{f}.blend')
    for n,(name,piv) in parts.items():
        o=bpy.data.objects[n]; o.data.transform(Matrix.Translation([-x for x in piv])@Matrix.Scale(.01,4)); o.name=o.data.name='SM_'+name; sel([o])
        bpy.ops.export_scene.fbx(filepath=f'{OUT}/SM_{name}.fbx',use_selection=True,object_types={'MESH'},use_mesh_modifiers=True,**FBX)
        bpy.ops.export_scene.gltf(filepath=f'{GLB}/SM_{name}.glb',use_selection=True,export_format='GLB',export_image_format='JPEG'); print(name,tri(o),[round(x*100) for x in o.dimensions])
    for k in ('BaseColor','ORM','Normal_DX'): shutil.copy(f'/tmp/own/tk/{f}_{k}.png',f'{OUT}/textures/')
bpy.ops.wm.open_mainfile(filepath='/tmp/own/tk/owner.blend'); arm=bpy.data.objects['Armature']; sc=bpy.context.scene; sc.render.fps=30
ms=[o for o in bpy.data.objects if o.type=='MESH' and o.parent==arm]; acts=list(bpy.data.actions)
used=sorted({m.name for o in ms for m in o.data.materials}); print(used)
SH='/tmp/p2/phase2/generated/_Shared/textures/'
for m in used:
    b=m.split('__')[0]
    if b=='opening_props': continue
    if b.startswith('opening_'):
        for k in ('BaseColor','ORM','Normal_DX'): shutil.copy(f'/tmp/own/tk/{b}_{k}.png',f'{OUT}/textures/')
        continue
    for k in ('BaseColor','ORM','Normal_DX'): shutil.copy(f'{SH}{b}_{k}.png',f'{OUT}/textures/')
print('owner tris',sum(tri(o) for o in ms))
arm.animation_data.action=None
for pb in arm.pose.bones: pb.matrix_basis=Matrix()
sel(ms+[arm]); bpy.context.view_layer.objects.active=arm
bpy.ops.export_scene.fbx(filepath=f'{OUT}/SK_Owner.fbx',use_selection=True,object_types={'ARMATURE','MESH'},use_mesh_modifiers=True,bake_anim=False,**FBX,**SK)
for a in acts:
    arm.animation_data.action=a; arm.animation_data.action_slot=a.slots[0]; sc.frame_start,sc.frame_end=0,int(a.frame_range[1]); sel([arm])
    bpy.ops.export_scene.fbx(filepath=f'{OUT}/anims/{a.name}.fbx',use_selection=True,object_types={'ARMATURE'},bake_anim=True,bake_anim_use_all_bones=True,bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_force_startend_keying=True,bake_anim_simplify_factor=0,**FBX,**SK)
    print(a.name,sc.frame_end)
sel(ms+[arm]); bpy.ops.export_scene.gltf(filepath=f'{GLB}/SK_Owner.glb',use_selection=True,export_format='GLB',export_image_format='JPEG',export_animation_mode='ACTIONS',export_force_sampling=True,export_optimize_animation_size=False)
