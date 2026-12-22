"""A working face for the owner: eyes, lids, jaw and brows as bones under `head`.

    import face; face.add_face(arm)          # once, on the rest rig (tk/owner_rig.blend has no face bones)

Bones: eye_l eye_r lid_l lid_r jaw brow_l brow_r. All are children of `head`, all point straight up at rest (tail = head + Z,
roll 0, like `toolbox` and `hammer`), so their rest axes are  x = armature +X (forward), y = +Z (up), z = -Y (his right).
They only ever need rotation keys; the pivots are placed so that a rotation gives the whole motion.

The helpers return ARMATURE-SPACE rotations at rest (metres, faces +X, +Y is his left, +Z up). To pose:
    orientation   Q[bone] = Q[head] @ rq[head].inverted() @ helper(...) @ rq[bone]      (rq = rest orientations, armature space)
    or basis      pose_bone.rotation_quaternion = basis(arm, bone, helper(...))
Signs: yaw + looks to his LEFT, pitch + looks DOWN, close 1 = shut, jaw + opens, raise_ + goes up.
"""
import math
from mathutils import Quaternion, Vector
BONES=('eye_l','eye_r','lid_l','lid_r','jaw','brow_l','brow_r')
EYE=(.1277,.0310,1.6005)      # left eyeball's centre; the right one is mirrored
LID=(.1277,.0310,1.5975)      # a little under the eye's centre, so a closing lid also moves outwards and clears the cornea
JAW=(.045,0,1.578)            # the jaw joint, just in front of the ear canal
BROW=(.045,.034,1.607)        # far behind the brow: turning it slides the brow up the forehead
LID_DEG=30.0                  # lid travel from the open rest pose to shut
BROW_DEG=3.0                  # one unit of brow raise, about 5.5 mm
_X,_Y,_Z=Vector((1,0,0)),Vector((0,1,0)),Vector((0,0,1))
def _r(ax,d): return Quaternion(ax,math.radians(d))
def eye(yaw=0,pitch=0):
    """Degrees. Both eyes take the same rotation. Good within yaw +-25, pitch -15..+20."""
    return _r(_Z,yaw)@_r(_Y,pitch)
def lid(close=0):
    """0 = rest (open), 1 = shut, -0.2 = wide open. Upper lid only; same for both sides."""
    return _r(_Y,LID_DEG*close)
def jaw(deg=0):
    """Degrees the jaw drops: 2..8 talking, 14 a shout. Not below 0 (the lips would cross)."""
    return _r(_Y,deg)
def brow(raise_=0,worry=0,side='l'):
    """raise_: 1 = up about 5 mm, -0.5 = frown. worry: degrees the inner end lifts (-  = angry), +-8; needs the side."""
    return _r(_X,-worry if side=='l' else worry)@_r(_Y,-BROW_DEG*raise_)
def lid_for_pitch(pitch): 
    """How far the lid should follow a look down (+) or up (-); add it to the blink, then clamp to 1."""
    return max(-.2,min(.6,pitch*.022))
SMILE=(.10,.010,1.542)        # above and inside the mouth's corner: turning it slides the corner up and out
def smile(k=0,side='l'):
    """1 = a broad smile, .5 = a small one. The corner of the mouth and the cheek above it."""
    return _r(_X,13*k if side=='l' else -13*k)
def add_smile(arm,corner=(.137,.0265,1.5265)):
    """Two more bones, smile_l and smile_r, on a rig that already has the face. Run once after loading it."""
    import bpy, numpy as np
    if 'smile_l' in arm.data.bones: return
    bpy.ops.object.select_all(action='DESELECT'); bpy.context.view_layer.objects.active=arm; arm.select_set(True); bpy.ops.object.mode_set(mode='EDIT'); eb=arm.data.edit_bones
    for n,g in(('smile_l',1),('smile_r',-1)):
        p=Vector((SMILE[0],SMILE[1]*g*-1,SMILE[2])); b=eb.new(n); b.head=p; b.tail=p+Vector((0,0,.03)); b.roll=0; b.parent=eb['head']; b.use_connect=False; b.use_deform=True
    bpy.ops.object.mode_set(mode='OBJECT')
    for o in bpy.data.objects:
        if o.type!='MESH' or o.parent!=arm or o.name.split('_',1)[-1] not in('body','beard','mustache'): continue
        c=np.array([v.co[:] for v in o.data.vertices]); F={}
        for n,g in(('smile_l',1),('smile_r',-1)):
            y=c[:,1]*g; dy=(y-corner[1])/.019; dz=c[:,2]-corner[2]; dz=np.where(dz>0,dz/.024,dz/.014); F[n]=.92*np.exp(-(dy**2+dz**2))*(c[:,0]>.06)*np.clip((y-.002)/.012,0,1)
        _apply(o,F)
def basis(arm,bone,q):
    """Armature-space helper rotation -> the pose bone's own rotation_quaternion."""
    r=arm.data.bones[bone].matrix_local.to_quaternion(); return r.inverted()@q@r

# ---------------------------------------------------------------- weights
# edge of the eye opening as (|y|, z), from the inner corner to the outer
UP=((.0213,1.5968),(.0219,1.5973),(.0225,1.5985),(.0242,1.5996),(.0278,1.6009),(.0320,1.6016),(.0358,1.6015),(.0396,1.6009),(.0426,1.6000),(.0444,1.5993),(.0452,1.5985),(.0456,1.5975))
LO=((.0213,1.5964),(.0220,1.5956),(.0226,1.5950),(.0249,1.5943),(.0284,1.5938),(.0321,1.5935),(.0364,1.5936),(.0399,1.5940),(.0421,1.5948),(.0441,1.5959),(.0451,1.5965),(.0456,1.5972))
UPX=((.0213,.1419),(.0242,.1435),(.0278,.1441),(.0320,.1444),(.0358,.1435),(.0396,.1423),(.0426,.1399),(.0444,.1378),(.0456,.1359))
def add_face(arm):
    import bpy, numpy as np
    from mathutils.bvhtree import BVHTree
    from mathutils.interpolate import poly_3d_calc
    if 'jaw' in arm.data.bones: raise ValueError('this rig already has a face')
    meshes={o.name.split('_',1)[1]:o for o in bpy.data.objects if o.type=='MESH' and o.parent==arm and o.name.startswith('Owner_')}
    # bones
    bpy.ops.object.select_all(action='DESELECT'); bpy.context.view_layer.objects.active=arm; arm.select_set(True); bpy.ops.object.mode_set(mode='EDIT')
    eb=arm.data.edit_bones
    for n in BONES:
        p=Vector({'e':EYE,'l':LID,'j':JAW,'b':BROW}[n[0]]); p.y*=-1 if n.endswith('_r') else 1
        b=eb.new(n); b.head=p; b.tail=p+Vector((0,0,.03)); b.roll=0; b.parent=eb['head']; b.use_connect=False; b.use_deform=True
    bpy.ops.object.mode_set(mode='OBJECT')
    ss=lambda a,b,t:(lambda x:x*x*(3-2*x))(np.clip((t-a)/(b-a),0,1))
    cv=lambda P,y:np.interp(y,[p[0] for p in P],[p[1] for p in P])
    # how much of the lid's turn each point of the lid's edge needs to land on the lower lid
    ys=np.linspace(.0213,.0456,60); W=[]; th=math.radians(LID_DEG)
    for y in ys:
        dx=cv(UPX,y)-LID[0]; z=cv(UP,y); dz=z-LID[2]; full=(-dx*math.sin(th)+dz*math.cos(th))-dz; W.append((cv(LO,y)-.0006*ss(.0213,.026,y)*ss(.0456,.041,y)-z)/full)
    W=np.array(W); print('lid edge weight, largest',W.max().round(3)); W=np.clip(W,0,1)
    def lidw(c):
        """Lid weight and how much a point belongs to the lid (brows leave those alone)."""
        y=abs(c[:,1]); up=cv(UP,y); lo=cv(LO,y); d=c[:,2]-up; f=np.where(c[:,2]>(up+lo)/2,1-ss(.0006,.0070,d),0)*(c[:,0]>.108)
        w=np.interp(y,ys,W,left=0,right=0)*f; own=f*ss(.016,.021,y)*(1-ss(.046,.052,y)); return w,own
    def browl(c,own):
        """Left brow; the right one is the mirror. The two share the middle."""
        y,z=c[:,1],c[:,2]; return ss(-.014,.014,y)*(1-ss(.058,.078,y))*ss(1.6015-.010*(1-ss(.010,.020,abs(y))),1.6070,z)*(1-ss(1.618,1.655,z))*ss(.075,.10,c[:,0])*(1-own)
    body=meshes['body']; me=body.data; n=len(me.vertices); c=np.array([v.co[:] for v in me.vertices])
    E=np.array([e.vertices[:] for e in me.edges]); J=_jaw(c,E,ss)
    lw,own=lidw(c); m=c*[1,-1,1]
    L=np.where(c[:,1]>0,lw,0); Rr=np.where(c[:,1]<0,lw,0)
    F={'lid_l':L,'lid_r':Rr,'jaw':J,'brow_l':browl(c,own)*(1-lw),'brow_r':browl(m,own)*(1-lw)}
    _apply(body,F)
    # hair cards follow the skin right under them
    bvh=BVHTree.FromPolygons([tuple(x) for x in c],[tuple(p.vertices) for p in me.polygons])
    def under(o,keys):
        out={k:np.zeros(len(o.data.vertices)) for k in keys}
        for v in o.data.vertices:
            p,_,f,_=bvh.find_nearest(v.co); vi=me.polygons[f].vertices; t=poly_3d_calc([me.vertices[i].co for i in vi],p)
            for k in keys: out[k][v.index]=sum(F[k][i]*a for i,a in zip(vi,t))
        return out
    if 'eyes' in meshes:
        o=meshes['eyes']; y=np.array([v.co.y for v in o.data.vertices]); _apply(o,{'eye_l':(y>0)*1.,'eye_r':(y<0)*1.})
    if 'eyelashes' in meshes:   # the root decides for the whole lash
        o=meshes['eyelashes']; q=np.array([v.co[:] for v in o.data.vertices]); y=abs(q[:,1]); up=q[:,2]>(cv(UP,y)+cv(LO,y))/2
        w=np.interp(np.clip(y,.0225,.0445),ys,W)*up; _apply(o,{'lid_l':w*(q[:,1]>0),'lid_r':w*(q[:,1]<0)})
    if 'eyebrows' in meshes:
        o=meshes['eyebrows']; q=np.array([v.co[:] for v in o.data.vertices]); z=np.zeros(len(q)); q[:,2]=1.612; a=browl(q,z); b=browl(q*[1,-1,1],z); _apply(o,{'brow_l':a,'brow_r':b})   # (one height for all: a hair moves whole)
    for k,o in meshes.items():
        if k in('beard','mustache','teeth_lower','tongue'): _apply(o,under(o,['jaw']) if k in('beard','mustache') else {'jaw':np.ones(len(o.data.vertices))})
    return arm
def _apply(o,F):
    """Hands part of each vertex's `head` weight to the face bones: normalised, at most four influences."""
    g={x.index:x.name for x in o.vertex_groups}; F={k:v for k,v in F.items() if v.max()>1e-3}
    for k in F: o.vertex_groups.new(name=k)
    for v in o.data.vertices:
        f={k:float(F[k][v.index]) for k in F if F[k][v.index]>.004}
        if not f: continue
        old={g[x.group]:x.weight for x in v.groups if x.weight>0}; h=old.get('head',0)
        if h<=0: continue
        s=max(1,sum(f.values())); f={k:x/s*h for k,x in f.items()}; new=dict(old); new['head']=h-sum(f.values()); new.update(f)
        top=sorted(((x,k) for k,x in new.items() if x>1e-4),reverse=True); tot=sum(old.values())
        if len(top)>4 and (sum(f.values())<.05 or not any(k in f for _,k in top[:4])): continue      # base of the neck: already four bones, and the jaw hardly reaches it
        top=top[:4]; t=sum(x for x,_ in top)
        for k in old: o.vertex_groups[k].remove([v.index])
        for x,k in top: o.vertex_groups[k].add([v.index],x/t*tot,'REPLACE')
def _jaw(c,E,ss):
    """Jaw weight solved over the skin itself: 1 on chin and lower lip, 0 on the upper lip, cheekbones, ears and throat, and
    a smooth (harmonic) blend between. Because it runs along the surface, the lips part while the mouth corners stay whole."""
    import numpy as np, heapq
    I=np.where((c[:,2]>1.40)&(c[:,2]<1.62)&(abs(c[:,1])<.12))[0]; at=-np.ones(len(c),int); at[I]=range(len(I)); p=c[I]
    e=at[E]; e=e[(e>=0).all(1)]; nb=[[] for _ in I]
    for a,b in e:
        d=float(np.linalg.norm(p[a]-p[b])); nb[a].append((b,d)); nb[b].append((a,d))
    def far(seed):
        D=np.full(len(p),9.); D[seed]=0; H=[(0,seed)]
        while H:
            d,i=heapq.heappop(H)
            if d>D[i]: continue
            for j,l in nb[i]:
                if d+l<D[j]: D[j]=d+l; heapq.heappush(H,(d+l,j))
        return D
    near=lambda q:int(np.argmin(((p-q)**2).sum(1)))
    low=far(near((.1548,0,1.5184)))<far(near((.1598,0,1.5325)))
    x,y,z=p[:,0],abs(p[:,1]),p[:,2]; one=np.zeros(len(p),bool); zero=one.copy()
    lips=(x>.128)&(z>1.505)&(z<1.545)
    one|=lips&low&(y<.014); one|=low&(x>.105)&(z<1.512)&(z>1.478)&(y<.045)
    zero|=lips&~low&(y<.014); zero|=~low&(x>.14)&(z>1.537); zero|=(z>1.574); zero|=(x<.035)&(z>1.53); zero|=(x<.0); zero|=(z<1.462); zero|=(y>.0785)
    zero&=~one; free=~(one|zero); fi=np.where(free)[0]; k=-np.ones(len(p),int); k[fi]=range(len(fi))
    A=np.zeros((len(fi),len(fi))); B=np.zeros(len(fi))
    for i in fi:
        for j,l in nb[i]:
            w=1/max(l,3e-4); A[k[i],k[i]]+=w
            if free[j]: A[k[i],k[j]]-=w
            else: B[k[i]]+=w*one[j]
        if not nb[i]: A[k[i],k[i]]=1
    w=one.astype(float); w[fi]=np.linalg.solve(A,B); pin=lips&(y<.012)
    for _ in range(12):
        s=np.array([sum(w[j] for j,_ in q)/len(q) if q else w[i] for i,q in enumerate(nb)]); w=np.where(pin|(z>1.60),w,.4*w+.6*s)
    out=np.zeros(len(c)); out[I]=np.clip(w,0,1); return out
