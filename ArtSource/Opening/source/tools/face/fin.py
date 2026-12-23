import sys; sys.path[:0]=['/tmp/face','/home/claude/art/scripts/phase2']; sys.dont_write_bytecode=True
import bpy,face,rig as RG
from mathutils import Quaternion
def W(o): g={x.index:x.name for x in o.vertex_groups}; return [{g[w.group]:w.weight for w in v.groups} for v in o.data.vertices]
bpy.ops.wm.open_mainfile(filepath='/tmp/own/tk/owner_rig.blend'); arm=bpy.data.objects['Armature']; b=bpy.data.objects['Owner_body']; a=W(b)
face.add_face(arm); n=W(b)
for i,(x,y) in enumerate(zip(a,n)):
    if x!=y and not any(k in face.BONES for k in y): print(i,x,y)
print('5+ capped', sum(any(k in y and abs(x[k]-y.get(k,0))>1e-4 for k in x if k!='head') or any(k not in y and w>0 for k,w in x.items() if k!='head') for x,y in zip(a,n)))
R=RG.Rig(arm); fr=R.rest_frame(); Q=fr['Q']; H=Quaternion((0,0,1),.6)@Quaternion((0,1,0),.3); Q['head']=H@R.restq['head']
for k,h in dict(eye_l=face.eye(20,10),lid_r=face.lid(1),jaw=face.jaw(10),brow_l=face.brow(1,5,'l')).items():
    q=Q['head']@R.restq['head'].inverted()@h@R.restq[k]; Q[k]=q
    p='head'; base=q0=(Q[p]@R.restq[p].inverted()@R.restq[k]); print(k,'formula vs basis, rad',round((base.inverted()@q).rotation_difference(face.basis(arm,k,h)).angle,6))
if 'save' in sys.argv: bpy.ops.wm.save_as_mainfile(filepath='/tmp/own/tk/owner_rig_face.blend')
