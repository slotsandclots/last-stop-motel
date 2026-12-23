import sys; sys.path.insert(0,'/tmp/face'); sys.argv=['x','/tmp/face/rig_face.blend','10x10','front']
import bpy,numpy as np; from mathutils import Vector; from mathutils.bvhtree import BVHTree
import shot,face
arm=shot.arm; D=bpy.data
def ev(n):
    dg=bpy.context.evaluated_depsgraph_get(); o=D.objects[n].evaluated_get(dg); m=o.to_mesh(); r=([v.co.copy() for v in m.vertices],[tuple(p.vertices) for p in m.polygons],[p.normal.copy() for p in m.polygons]); return r
shot.pose({}); bpy.context.view_layer.update(); b0=np.array(ev('Owner_body')[0])
for nm,d in (('neutral',{}),('half',dict(lid=.5)),('shut',dict(lid=1)),('shut yaw25',dict(lid=1,yaw=25)),('shut yaw-25',dict(lid=1,yaw=-25)),('shut down20',dict(lid=1,pitch=20)),('shut up15',dict(lid=1,pitch=-15)),('shut brows up',dict(lid=1,brow=1)),('open yaw25',dict(yaw=25)),('open yaw-25',dict(yaw=-25))):
    shot.pose(d); bpy.context.view_layer.update(); v,f,_=ev('Owner_body'); t=BVHTree.FromPolygons(v,f); e,ef,en=ev('Owner_eyes'); out=[]
    # sample points on eye faces, count those seen from each direction
    P=[]
    for q in ef:
        c=[e[i] for i in q]; m=sum(c,Vector())/len(c); P+= [m]+[(m+x)/2 for x in c]
    for a,h in ((0,0),(45,0),(-45,0),(0,25),(0,-25),(30,-20)):
        a,h=np.radians(a),np.radians(h); u=Vector((np.cos(a)*np.cos(h),np.sin(a)*np.cos(h),np.sin(h)))
        et=BVHTree.FromPolygons(e,ef); s=0
        for p in P:
            if et.ray_cast(p+u*.0002,u,.04)[0] is None and t.ray_cast(p,u,.3)[0] is None: s+=1
        out.append(s)
    print(nm,'visible eye samples of',len(P),out)
# brow hair above skin
for nm,d in (('neutral',{}),('up',dict(brow=1,worry=6)),('frown',dict(brow=-.5,worry=-6)),('shut',dict(lid=1))):
    shot.pose(d); bpy.context.view_layer.update(); v,f,_=ev('Owner_body'); t=BVHTree.FromPolygons(v,f)
    g=[]
    for p in ev('Owner_eyebrows')[0]: q,n,_,_=t.find_nearest(p); g.append((p-q).dot(n)*1000)
    print('brow gap mm',nm,round(min(g),2),round(max(g),2))
# original data unchanged
def dump(o): 
    g={x.index:x.name for x in o.vertex_groups}; return [{g[w.group]:w.weight for w in v.groups} for v in o.data.vertices]
new={o.name:(dump(o),[v.co[:] for v in o.data.vertices]) for o in D.objects if o.type=='MESH' and o.parent==arm}
bn={b.name:(b.parent and b.parent.name,[tuple(r) for r in b.matrix_local],b.length) for b in arm.data.bones}
order=[b.name for b in arm.data.bones]
bpy.ops.wm.open_mainfile(filepath='/tmp/face/owner_rig.blend'); arm=bpy.data.objects['Armature']
bo={b.name:(b.parent and b.parent.name,[tuple(r) for r in b.matrix_local],b.length) for b in arm.data.bones}
print('bones',len(bo),'->',len(bn),'old same',all(bn[k]==bo[k] for k in bo),'max bone diff',max(np.abs(np.array(bn[k][1])-np.array(bo[k][1])).max() for k in bo)); print(order[-9:])
for o in bpy.data.objects:
    if o.type!='MESH' or o.parent!=arm: continue
    a=dump(o); b,co=new[o.name]; ch=0;bad=0;mi=0;err=0;out=0
    for x,y in zip(a,b):
        mi=max(mi,sum(w>0 for w in y.values())); face_=any(k in face.BONES for k in y); ch+=face_; err=max(err,abs(sum(x.values())-sum(y.values())))
        if not face_ and x!=y: bad+=1
        if face_: out=max(out,max([abs(x.get(k,0)-y.get(k,0)) for k in set(x)|set(y) if k!='head' and k not in face.BONES] or [0]))
    print(o.name,'verts with face',ch,'others changed',bad,'max influences',mi,'sum err',round(err,5),'largest change to a non-head old weight',round(out,4),'coords same',co==[v.co[:] for v in o.data.vertices])
