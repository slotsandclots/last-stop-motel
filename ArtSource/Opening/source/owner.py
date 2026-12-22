"""The new owner: generated guest G01 without the glasses, Dale's trucker cap in red, denim shirt, dark jeans, a backpack,
and bones for a toolbox and a hammer in the right hand. Metres, facing +X."""
import sys; sys.path.insert(0,'/tmp/own')
import bpy, math, numpy as np
from mathutils import Vector, Matrix
from mathutils.kdtree import KDTree
from mathutils.bvhtree import BVHTree
import kit; from kit import tube, select, MATS
bpy.ops.wm.open_mainfile(filepath='/tmp/p2/phase2/generated/G01/G01.blend')
D=bpy.data; arm=D.objects['Armature']; arm.animation_data_clear()
for a in list(D.actions): D.actions.remove(a)
for pb in arm.pose.bones: pb.matrix_basis=Matrix()
for n in ('G01_Bag','G01_glasses','G01_hair','G01_scalp'): D.objects.remove(D.objects[n])
for o in list(D.objects):
    if o.type!='ARMATURE' and o.parent!=arm: D.objects.remove(o)
with D.libraries.load('/tmp/p2/phase2/generated/Dale/Dale.blend') as (s,d): d.objects=['Dale_hat','Dale_hair','Dale_body','Dale_scalp']
dale={o.name:o for o in d.objects}
def heads(o,zh):
    c=np.array([v.co[:] for v in o.data.vertices]); c=c[c[:,2]>zh+.075]; return c.min(0),c.max(0)
g=D.objects['G01_body']; a0,a1=heads(dale['Dale_body'],1.700); b0,b1=heads(g,1.558)
print('dale head',a0,a1,'owner head',b0,b1)
sc=(b1-b0)/(a1-a0); sc[:2]=np.maximum(sc[:2],sc[:2].mean()*.99)*1.015
ca=np.array([(a0[0]+a1[0])/2,(a0[1]+a1[1])/2,a1[2]]); cb=np.array([(b0[0]+b1[0])/2,(b0[1]+b1[1])/2,b1[2]])
print('scale',sc)
def lin(h): return [((int(h[i:i+2],16)/255+.055)/1.055)**2.4 for i in (0,2,4)]+[1]
for n,new in (('Dale_hat','Owner_hat'),('Dale_hair','Owner_hair'),('Dale_scalp','Owner_scalp')):
    o=dale[n]; bpy.context.scene.collection.objects.link(o)
    for v in o.data.vertices: v.co=Vector((np.array(v.co)-ca)*sc+cb+np.array([0,0,.004 if n=='Dale_hat' else 0]))
    o.name=new; o.parent=arm; o.matrix_parent_inverse=Matrix()
    for m in o.modifiers:
        if m.type=='ARMATURE': m.object=arm
D.objects.remove(dale['Dale_body'])
def shade(old,new):
    m=D.materials[old]; base=old.split('__')[0]; m=m.copy() if False else m; m.name=f'{base}__{new}'
    hit=0
    for n in m.node_tree.nodes:
        for s in n.inputs:
            if s.type=='RGBA' and not s.is_linked and n.type in('MIX','MIX_RGB'): s.default_value=lin(new); hit+=1
    print(m.name,'tint inputs',hit,[ (n.type) for n in m.node_tree.nodes])
print([m.name for m in D.materials])
shade('gen_outfit_male_casualsuit01__8C4134','55799C'); shade('gen_outfit_male_casualsuit01__313A53','39424F')
shade('gen_hat_trucker_cap__346697','C23A26')
for o in D.objects:
    if o.name.startswith('G01'): o.name=o.name.replace('G01','Owner')
# hair the same colour as the beard
print([ (o.name,[m.name for m in o.data.materials]) for o in D.objects if o.type=='MESH'])
# ---- props sheet
with D.libraries.load('/tmp/own/tk/opening_props.blend') as (s,d): d.objects=['P_toolbox','P_hammer','P_pack']
bone=arm.data.bones
for o in d.objects:
    bpy.context.scene.collection.objects.link(o); o.data.transform(Matrix.Scale(.01,4)); o.parent=arm
    o.modifiers.new('Armature','ARMATURE').object=arm
props=d.objects[0].data.materials[0]
def group(o,b): return o.vertex_groups.get(b) or o.vertex_groups.new(name=b)
D.objects.remove(D.objects['P_pack'])
# ---- prop bones in the right fist
bpy.context.view_layer.objects.active=arm; arm.select_set(True)
R=bone; hr=R['hand_r'].head_local; mid=R['middle_01_r'].head_local; d0=(mid-hr).normalized()
k0=(R['pinky_01_r'].head_local-R['index_01_r'].head_local).normalized(); palm=d0.cross(k0).normalized()
# which side is the palm? the fingers curl towards it: rest thumb sits on that side
if (R['thumb_02_r'].head_local-hr).dot(palm)<0: palm=-palm
grip=hr+d0*.078+palm*.030; print('grip',grip,'palm',palm,'dir',d0)
bpy.ops.object.mode_set(mode='EDIT')
for n in ('toolbox','hammer'):
    e=arm.data.edit_bones.new(n); e.head=grip; e.tail=grip+Vector((0,.0,.1)); e.roll=0; e.parent=arm.data.edit_bones['hand_r']; e.use_deform=True
bpy.ops.object.mode_set(mode='OBJECT')
for n in ('toolbox','hammer'):
    o=D.objects['P_'+n]; o.data.transform(Matrix.Translation(grip)); group(o,n).add(list(range(len(o.data.vertices))),1,'REPLACE')
for n,o in (('Owner_toolbox',D.objects['P_toolbox']),('Owner_hammer',D.objects['P_hammer'])): o.name=n
arm['grip']=list(grip); arm['palm']=list(palm)
bpy.ops.file.make_paths_absolute()
bpy.ops.wm.save_as_mainfile(filepath='/tmp/own/tk/owner_rig.blend')
