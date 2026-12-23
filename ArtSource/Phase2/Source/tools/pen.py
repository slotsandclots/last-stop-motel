import bpy,sys,numpy as np
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree
F=sys.argv[-1];N=F.split('/')[-3]
bpy.ops.wm.open_mainfile(filepath=F)
a=bpy.data.objects['Armature'];sc=bpy.context.scene;a.animation_data_create()
acts=[x.name for x in bpy.data.actions]
want=[c for c in ('A_Idle','A_Brisk','A_Talk','A_IdleStaff','A_Walk') if c in acts]
if 'A_Brisk' in acts and 'A_Walk' in want: want.remove('A_Walk')
M=[o for o in bpy.data.objects if o.type=='MESH' and len(o.data.vertices)>50]
ARM=('hand','lowerarm','index','middle','ring','pinky','thumb')
info={}
for o in M:
    g={x.index:x.name for x in o.vertex_groups};d=[]
    for v in o.data.vertices:
        w=max(v.groups,key=lambda e:e.weight,default=None);d.append(g[w.group] if w else '')
    info[o.name]=d
print('==',N,{o.name:max(set(info[o.name]),key=info[o.name].count) for o in M if not any(k in o.name for k in('eye','teeth','scalp','hair'))})
isarm=lambda b,s: b.split('_')[0] in ARM and b.endswith('_'+s)
for c in want:
    A=bpy.data.actions[c];a.animation_data.action=A;a.animation_data.action_slot=A.slots[0];n=int(A.frame_range[1]);step=1 if n<60 else 3
    out={}
    for f in range(0,n,step):
        sc.frame_set(f);dg=bpy.context.evaluated_depsgraph_get();E={}
        for o in M:
            e=o.evaluated_get(dg);m=e.to_mesh();E[o.name]=([o.matrix_world@v.co for v in m.vertices],[tuple(p.vertices) for p in m.polygons]) if len(m.vertices)==len(info[o.name]) else None
            e.to_mesh_clear()
        for s in 'lr':
            # target: everything not of this arm/upperarm/clavicle
            vs=[];fs=[]
            for o in M:
                if E[o.name] is None or any(k in o.name for k in('eye','teeth','scalp','Bag','bag')): continue
                d=info[o.name];b=len(vs);vs+=E[o.name][0]
                fs+=[tuple(i+b for i in p) for p in E[o.name][1] if not any(isarm(d[i],s) or d[i] in('upperarm_'+s,'clavicle_'+s) for i in p)]
            t=BVHTree.FromPolygons(vs,fs)
            for o in M:
                if E[o.name] is None: continue
                d=info[o.name];hv=[i for i in range(len(d)) if d[i].split('_')[0] in ARM and d[i].endswith('_'+s)]
                if not hv: continue
                k=0;dep=0
                for i in hv:
                    p=E[o.name][0][i];h=t.find_nearest(p,.08)
                    if h[0] is None: continue
                    q=(p-h[0]).dot(h[1])
                    if q<-.004 and -q>.7*h[3]: k+=1;dep=max(dep,-q)
                if k>3: out.setdefault((o.name,s),[]).append((round(dep*100,1),k,f))
    for k,v in out.items():
        v2=sorted(v,reverse=True);print('  ',c,k,'frames',len(v),'of',len(range(0,n,step)),'worst cm,verts,f',v2[:3])
