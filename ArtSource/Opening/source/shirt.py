# The shirt, made up close: smoother cloth, a placket with buttons, two flap pockets, cuffs and top-stitching. Runs inside groom.py.
O_=K.o('outfit'); mt=O_.data.materials; SH=[m.name for m in mt][0]
bpy.context.view_layer.objects.active=O_; bpy.ops.object.select_all(action='DESELECT'); O_.select_set(True)
md=O_.modifiers.new('sub','SUBSURF'); md.levels=1; md.render_levels=1; md.boundary_smooth='PRESERVE_CORNERS'
while O_.modifiers[0].name!='sub': bpy.ops.object.modifier_move_up(modifier='sub')
bpy.ops.object.modifier_apply(modifier='sub')
def soften(o,iters=14,rad=.17):
    """evens out how the shoulder's cloth is shared between the arm and the chest, so it rounds instead of folding into a corner"""
    me=o.data; n=len(me.vertices); G=[g.name for g in o.vertex_groups]; W=np.zeros((n,len(G)))
    for v in me.vertices:
        for g in v.groups: W[v.index,g.group]=g.weight
    e=np.array([x.vertices[:] for x in me.edges]); c=np.array([v.co[:] for v in me.vertices]); m=np.zeros(n)
    for s in 'lr': d=np.linalg.norm(c-np.array(K.b('upperarm_'+s)[:]),axis=1); m=np.maximum(m,np.clip((rad-d)/(rad*.4),0,1))
    for _ in range(iters):
        A=np.zeros_like(W); k=np.zeros(n); np.add.at(A,e[:,0],W[e[:,1]]); np.add.at(A,e[:,1],W[e[:,0]]); np.add.at(k,e[:,0],1); np.add.at(k,e[:,1],1); W+=(A/np.maximum(k,1)[:,None]-W)*(m*.6)[:,None]
    for i in np.where(m>0)[0]:
        t=np.argsort(-W[i])[:4]; s_=W[i][t].sum()
        for g in me.vertices[i].groups[:]: o.vertex_groups[g.group].remove([int(i)])
        for g in t:
            if W[i][g]>1e-4: o.vertex_groups[int(g)].add([int(i)],float(W[i][g]/s_),'REPLACE')
soften(O_)
cb=K.cloth_bvh('outfit'); CL_=mat('opening_cloth__55799C'); CD=mat('opening_cloth__48698A'); BTN=mat('opening_plain__D9CDB4'); ST=mat('opening_plain__B9A477')
def onc(y,z,off=.0,x0=.6):
    h=cb.ray_cast(V((x0,y,z)),V((-1,0,0))); return (h[0]+h[1]*off,h[1]) if h[0] else None
def patch(outline,off=.0028,lift=None,n=12):
    """a piece of cloth in the (y,z) outline laid on the shirt"""
    ys=[p[0] for p in outline]; zs=[p[1] for p in outline]; bm=bmesh.new(); G={}
    from mathutils.geometry import intersect_point_tri_2d
    y0,y1,z1=min(ys),max(ys),max(zs)
    low=lambda y: np.interp(y,*zip(*sorted(outline[2:]))) # outline = top-left, top-right, then the lower edge
    for i in range(n+1):
        y=y0+(y1-y0)*i/n
        for j in range(n+1):
            z=z1+(low(y)-z1)*j/n; q=onc(y,z); 
            if q is None: return None
            e=min(i,n-i,j,n-j); G[i,j]=bm.verts.new(q[0]+q[1]*(off if e else .0004)+(q[1]*lift(i/n,j/n) if lift else V()))
    for i in range(n):
        for j in range(n): bm.faces.new((G[i,j],G[i,j+1],G[i+1,j+1],G[i+1,j]))
    bm.normal_update()
    if sum(f.normal.x for f in bm.faces)<0: bmesh.ops.reverse_faces(bm,faces=bm.faces[:])
    return bm
def stitch(P,off=.0034,step=.0042,r=.00042):
    out=[]; L=0
    P=[V((0,a[0],a[1])) for a in P]; Q=[]
    for a,b in zip(P,P[1:]):
        k=max(1,int((b-a).length/.0014)); Q+=[a.lerp(b,i/k) for i in range(k)]
    n=max(1,round(step/.0014))
    for i in range(0,len(Q)-n,n+1):
        a,b=onc(Q[i].y,Q[i].z,off),onc(Q[i+n-1].y,Q[i+n-1].z,off)
        if a and b and (a[0]-b[0]).length<step*2: out.append(K.tube([a[0],b[0]],r,3,up=(1,0,0)))
    return out
sp=[]; dk=[]; th=[]; bt=[]
def button(y,z,off=.0035,r=.0052):
    q=onc(y,z,off)
    if not q: return
    M=V((0,0,1)).rotation_difference(q[1]).to_matrix().to_4x4(); M.translation=q[0]; b=K.cyl((0,0,-.0012),(0,0,.0014),r,r*.92,14); rg=K.ring((0,0,.0014),r*.80,.0007,seg=14); 
    for m_ in(b,rg): m_.transform(M); bt.append(m_)
    for a in(-1,1): h=K.cyl((a*.0014,-.0012,.0013),(a*.0014,.0012,.0019),.0005,seg=5); h.transform(M); th.append(h)
zt=None
for z in np.arange(1.46,1.0,-.004):
    q=onc(0,z)
    if q and bv.ray_cast(V((.6,0,z)),V((-1,0,0)))[0] is not None and q[0].x>bv.ray_cast(V((.6,0,z)),V((-1,0,0)))[0].x+.001: zt=z; break
zb=None
for z in np.arange(zt,.7,-.01):
    q=onc(0,z); 
    if q is None: break
    fc=cb.ray_cast(V((.6,0,z)),V((-1,0,0)))[2]; 
    if O_.data.materials[O_.data.polygons[fc].material_index].name!=SH: break
    zb=z
print('shirt front from',zt,'to',zb)
top=zt-.006; bot=zb+.012; W2=.0165
pl=[]; m_=40
bm=bmesh.new(); G=[]
for j in range(m_+1):
    z=top+(bot-top)*j/m_; row=[]
    for i,(y,o) in enumerate(((-W2,.0003),(-W2+.0012,.0026),(-W2*.4,.0030),(W2*.4,.0030),(W2-.0012,.0026),(W2,.0003))): q=onc(y,z,o); row.append(bm.verts.new(q[0]))
    G.append(row)
for a,b in zip(G,G[1:]):
    for i in range(5): bm.faces.new((a[i],b[i],b[i+1],a[i+1]))
bm.normal_update()
if sum(f.normal.x for f in bm.faces)<0: bmesh.ops.reverse_faces(bm,faces=bm.faces[:])
sp.append(bm)
for s in(-1,1): th+=stitch([(s*(W2-.0045),top),(s*(W2-.0045),bot)],.0034)
for k in range(6): button(0,top-.018-(top-.018-bot-.01)*k/5.2)
nz=K.b('spine_03').z
for s in(-1,1):
    yc=s*.092; zc=zt-.068; w=.054; h=.118; w2=w
    lo=[(yc-w,zc-h+.016),(yc-w*.55,zc-h+.004),(yc,zc-h),(yc+w*.55,zc-h+.004),(yc+w,zc-h+.016)]
    p=patch([(yc-w,zc),(yc+w,zc)]+lo,.0032,lambda u,v:.0035*math.sin(math.pi*u)*math.sin(math.pi*min(1,v*1.0))); 
    if p: sp.append(p); i_=.0045; th+=stitch([(yc-w+i_,zc-.03),(yc-w+i_,zc-h+.018),(yc-w*.55,zc-h+.0085),(yc,zc-h+.0045),(yc+w*.55,zc-h+.0085),(yc+w-i_,zc-h+.018),(yc+w-i_,zc-.03)],.0062)
    f=.036; e=.002; fl=[(yc-w-e,zc-f*.62),(yc-w*.5,zc-f*.86),(yc,zc-f*1.12),(yc+w*.5,zc-f*.86),(yc+w+e,zc-f*.62)]
    p=patch([(yc-w-e,zc+.008),(yc+w+e,zc+.008)]+fl,.0074,lambda u,v:.0015*v)
    if p: sp.append(p); th+=stitch([(yc-w,zc+.0035),(yc+w,zc+.0035)],.0084); th+=stitch([(yc-w+.003,zc-f*.62+.004),(yc,zc-f*1.12+.0045),(yc+w-.003,zc-f*.62+.004)],.0090)
    button(yc,zc-f*.72,.0088,.0048)
K.add('shirtParts',sp,CL_,like='outfit'); K.add('shirtThread',th,ST,like='outfit'); K.add('shirtButtons',bt,BTN,like='outfit')
# cuffs: a band round each sleeve's end
import collections
for s in 'lr':
    a,b=K.b('lowerarm_'+s),K.b('hand_'+s); ax=(b-a).normalized(); c0=b-ax*.012; u=ax.orthogonal().normalized(); w=ax.cross(u); rows=[]; bm=bmesh.new()
    for q,o in((-.052,.0004),(-.050,.0030),(-.030,.0034),(-.010,.0034),(.002,.0030)):
        c=c0+ax*q; row=[]
        for i in range(28):
            d=u*math.cos(i/28*2*math.pi)+w*math.sin(i/28*2*math.pi); h=cb.ray_cast(c+d*.12,-d,.12); row.append((h[0]-c).length+o if h[0] else None)
        g=[x for x in row if x]; md_=np.median(g) if g else .035; row=[x if x and x<md_*1.5 else md_ for x in row]
        for _ in range(2): row=[(row[i-1]+2*row[i]+row[(i+1)%28])/4 for i in range(28)]
        rows.append([bm.verts.new(c+(u*math.cos(i/28*2*math.pi)+w*math.sin(i/28*2*math.pi))*r_) for i,r_ in enumerate(row)])
    for x,y in zip(rows,rows[1:]):
        for i in range(28): bm.faces.new((x[i],x[(i+1)%28],y[(i+1)%28],y[i]))
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces); f=bm.faces[0:1] if False else next(iter(bm.faces)); 
    if (f.calc_center_median()-c0).dot(f.normal)<0: bmesh.ops.reverse_faces(bm,faces=bm.faces[:])
    K.add('cuff_'+s,[bm],CL_,'lowerarm_'+s)
