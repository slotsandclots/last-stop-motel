"""The owner's head and shirt, up close: python groom.py  (tk/owner_rig_face.blend -> tk/owner_rig2.blend; act.py starts from the result).
Hair, beard and brows as real strands, a cap built round his own head, lashes, teeth, and a shirt with pockets, buttons and stitching.
The strand tools are vipkit.py's, from the VIP guests."""
import sys; sys.path[:0]=['/tmp/own','/tmp/vip/phase2']
import bpy,bmesh,math,numpy as np
from mathutils import Vector as V, Matrix
from mathutils.bvhtree import BVHTree
import vipkit
bpy.ops.wm.open_mainfile(filepath='/tmp/own/tk/owner_rig_face.blend')
D=bpy.data; arm=D.objects['Armature']; TX='/tmp/own/tk/'
import face; face.add_smile(arm)
# ---------------------------------------------------------------- materials: three small neutral sheets, tinted by slot name
def lin(h): return [(lambda c:c/12.92 if c<=.04045 else ((c+.055)/1.055)**2.4)(int(h[i:i+2],16)/255) for i in(0,2,4)]+[1]
def sheets():
    from PIL import Image,ImageFilter
    r=np.random.default_rng(7); n=512
    def save(b,col,h,rough,k=2.0):
        Image.fromarray(np.uint8(np.clip(np.repeat(col[...,None],3,2),0,1)*255)).save(f'{TX}{b}_BaseColor.png')
        gx=(np.roll(h,-1,1)-np.roll(h,1,1))*k; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*k; N=np.stack([-gx,-gy,np.ones_like(h)],-1); N/=np.linalg.norm(N,axis=-1,keepdims=True); Image.fromarray(np.uint8((N*.5+.5)*255)).save(f'{TX}{b}_Normal_DX.png')
        Image.fromarray(np.uint8(np.stack([np.ones_like(h),np.clip(rough,0,1),np.zeros_like(h)],-1)*255)).save(f'{TX}{b}_ORM.png')
    y,x=np.mgrid[0:n,0:n]; g=lambda s:np.asarray(Image.fromarray(np.uint8(r.random((n,n))*255)).filter(ImageFilter.GaussianBlur(s)),float)/255-.5
    m=g(14); m/=m.std(); f=g(1); f/=f.std()
    save('opening_strand',.90+.03*m+.04*f,f*0,.62+.04*m)
    w=np.sin((x+y)*2*np.pi/8)*.5+.35*np.sin((x-y)*2*np.pi/4); save('opening_cloth',.90+.035*w+.008*m+.025*f,w,.86+.02*m,.22)
    save('opening_plain',.93+.02*m,f*0,.45+.03*m)
sheets()
SRC=next(m for m in D.materials if m.name.startswith('gen_hat_trucker_cap__'))
def mat(name):
    if name in D.materials: return name
    base,_,hx=name.partition('__'); m=SRC.copy(); m.name=name
    for nd in m.node_tree.nodes:
        if nd.type=='TEX_IMAGE' and nd.image:
            k=next(k for k in('BaseColor','ORM','Normal_DX') if k in nd.image.name); im=D.images.load(f'{TX}{base}_{k}.png',check_existing=True); im.colorspace_settings.name='sRGB' if k=='BaseColor' else 'Non-Color'; nd.image=im
        for s in nd.inputs:
            if s.type=='RGBA' and not s.is_linked and nd.type in('MIX','MIX_RGB'): s.default_value=lin(hx)
    return name
HAIR,HAIR2,BROW=mat('opening_strand__6A4A34'),mat('opening_strand__84603F'),mat('opening_strand__4E3526')
RED,DARKRED,THREAD=mat('opening_cloth__C23A26'),mat('opening_cloth__8E2A1D'),mat('opening_plain__E9D9BE')
K=vipkit.Kit(dict(NAME='Owner',arm=arm,PAL=None,atlas=None)); _f=K.face; _F=_f(); _F['hx']=.048; K.face=lambda:_F; F=_F; ear,ez,bv=F['ear'],F['L'].z,F['bv']
print('face',{k:(v[:] if isinstance(v,V) else v) for k,v in F.items() if k!='bv'})
for n in('hat','scalp','hair'): K.drop(n)
# ---------------------------------------------------------------- where the cap sits: a tilted ring, low on the brow and over the ears
FX=F['tip'].x-.022
def rim(p):   # height of the cap's edge above/below the point's place on the head (+ = under the cap)
    u=(p.x-(ear.x-.075))/(FX-(ear.x-.075)); return p.z-((ear.z+.026)*(1-u)+(ez+.050)*u)
# ---------------------------------------------------------------- hair
line=K.hairline(front=.062,temple=.040,burn=-.026,over=.034,nape=-.040)
flow,dense=K.natural(lambda p:(-.55,.25*(1 if p.y>0 else -1)*min(1,abs(p.y)/.05),-.95))
K.mane(HAIR,line,lambda p:.0085 if rim(p)<0 else .0085*max(.12,1-rim(p)/.012),flow,n=900,length=.026,w=.0021,t=.0014,lift=.0024,grey=(HAIR2,lambda p:.30),keep=lambda p:rim(p)<.008,dense=dense,m=6)
# ---------------------------------------------------------------- beard: longest on the chin, shorter and thinner to its edges, up into the sideburns
def beard(n=4600,seed=5):
    R=np.random.default_rng(seed); me=K.o('body').data; me.calc_loop_triangles(); m=F['mouth']; chin=min(v.co.z for v in me.vertices if v.co.x>F['tip'].x-.035 and v.co.z>m.z-.075)
    def depth(c):    # metres inside the edge; negative = bare skin
        ax=abs(c.y); top=np.interp(ax,[0,.012,.028,.045,.058,.068,.09],[m.z+.0165,m.z+.0165,m.z+.013,m.z+.020,m.z+.040,ez+.004,ez+.012]); back=ear.x+.013+max(0,m.z-.004-c.z)*.95+(.010 if c.z<ear.z-.004 else 0)
        lip=1.
        if c.z<m.z+.0075 and c.z>m.z-.0120: lip=ax-.0275-max(0,.004-abs(c.z-m.z+.002))
        elif ax<.0275: lip=max(c.z-(m.z+.0075),(m.z-.0120)-c.z)
        if c.z>m.z+.040: top=min(top,c.z+max(-.02,min(.02,ear.x+np.interp(c.z,[m.z+.040,ez-.030,ez-.012,ez+.012],[.075,.044,.031,.028])-c.x)))
        return min(top-c.z,(c.x-back)*.9,lip*1.6,c.z-chin-.002+.012)
    T=[]
    for t in me.loop_triangles:
        P=[me.vertices[i].co.copy() for i in t.vertices]; c=sum(P,V())/3; d=max(depth(p) for p in P)
        if d>0 and t.normal.z>-.80 and c.x>ear.x: T.append((P,t.normal.copy(),t.area))
    A=np.array([a for *_,a in T]); A/=A.sum(); st=[[],[]]; made_=0
    while made_<n:
        (a,b,c),nn,_=T[R.choice(len(T),p=A)]; u,w=R.random(2); u,w=(1-u,1-w) if u+w>1 else(u,w); p=a+(b-a)*u+(c-a)*w; d=depth(p)
        if d<0 or R.random()>.18+.82*min(1,d/.012): continue
        made_+=1; low=max(0,min(1,(m.z+.010-p.z)/.05))*max(0,1-abs(p.y)/.055); L=(.0045+.0055*min(1,d/.014)+.010*low)*R.uniform(.7,1.3); s=1 if p.y>0 else -1
        g=V((-.12+.25*low,.30*s*min(1,abs(p.y)/.03)*(1-low)-.25*s*low*min(1,abs(p.y)/.02)+R.normal(0,.20),-1)); 
        if p.z>m.z+.002 and abs(p.y)<.030: g=V((.05,1.05*s+R.normal(0,.2),-.62))
        g=(g-nn*g.dot(nn)).normalized(); r=.00060*R.uniform(.8,1.25); up=.0016+.0022*R.random()+.0025*low
        st[R.random()<.30].append(K.tube([p-nn*.0005,p+g*L*.5+nn*up,p+g*L+nn*up*.9],[r,r*.85,r*.15],3,caps=False,up=nn))
    K.add('beard',st[0],HAIR,like='body'); K.add('beard2',st[1],HAIR2,like='body')
beard()
def burns():
    """Fine short hair from the beard up into the sideburns, over a thin layer of its own colour."""
    R=np.random.default_rng(9); m=F['mouth']; me=K.o('body').data; me.calc_loop_triangles(); lo=m.z+.030; hi=ez+.040
    front=lambda z: ear.x+np.interp(z,[lo,ez-.016,ez+.004,hi],[.050,.034,.031,.030])
    ins=lambda p: min(front(p.z)-p.x,p.x-(ear.x+.017),p.z-lo+.004,hi-p.z) if abs(p.y)>.05 else -1
    K.shell('burn',BROW,lambda c,n:ins(c)>.0010 and abs(n.y)>.3,off=.0007)
    T=[]; st=[]
    for t in me.loop_triangles:
        P=[me.vertices[i].co.copy() for i in t.vertices]
        if max(ins(p) for p in P)>-.004 and abs(t.normal.y)>.3: T.append((P,t.normal.copy(),t.area))
    A=np.array([a for *_,a in T]); A/=A.sum(); n=0
    while n<2100:
        (a,b,c),nn,_=T[R.choice(len(T),p=A)]; u,w=R.random(2); u,w=(1-u,1-w) if u+w>1 else(u,w); p=a+(b-a)*u+(c-a)*w; d=ins(p)
        if d<-.001 or R.random()>.35+.65*min(1,max(0,d)/.004): continue
        n+=1; g=V((.10+R.normal(0,.16),0,-1)); g=(g-nn*g.dot(nn)).normalized(); L=.0065*R.uniform(.7,1.3); r=.00048*R.uniform(.8,1.2); st.append(K.tube([p-nn*.0003,p+g*L*.5+nn*.0016,p+g*L+nn*.0014],[r,r*.85,r*.15],3,caps=False,up=nn))
    K.add('burnHair',st,HAIR,'head')
burns()
mo=K.tufts([(.0012,.0150),(.010,.0140),(.019,.0105),(.0275,.0035),(.032,-.0060)],[.0030,.0042,.0042,.0034,.0018],HAIR,role='moustache',n=150,r=.00062,thick=.0034,run=.36,seed=4)
K.drop('eyebrows'); b=K.tufts([(.0140,.0165),(.024,.0188),(.037,.0205),(.0515,.0160)],[.0013,.0036,.0030,.0008],BROW,role='brows',n=130,r=.00055,thick=.0016,run=.30,seed=11,z0=ez)
def reweight(o,like='body'):
    """what a rigid piece on the face needs to move with the brows, lids and jaw"""
    from mathutils.kdtree import KDTree
    s=K.o(like); kd=KDTree(len(s.data.vertices)); [kd.insert(v.co,v.index) for v in s.data.vertices]; kd.balance(); gn={g.index:g.name for g in s.vertex_groups}; o.vertex_groups.clear()
    for v in o.data.vertices:
        w={}
        for _,i,d in kd.find_n(v.co,4):
            for g in s.data.vertices[i].groups: w[gn[g.group]]=w.get(gn[g.group],0)+g.weight/(d+.002)
        t=sum(w.values())
        for k,x in w.items(): (o.vertex_groups.get(k) or o.vertex_groups.new(name=k)).add([v.index],x/t,'REPLACE')
reweight(b); reweight(mo)
# ---------------------------------------------------------------- lashes: one dark tapering strip along each upper lid, in place of the see-through cards
def lashes():
    o=K.o('eyelashes'); c=np.array([v.co[:] for v in o.data.vertices]); st=[]; INK=mat('opening_plain__2A1C16')
    for s in(1,-1):
        P=[]; ce=F['L'].y*s
        for y in np.linspace(ce-.0135,ce+.0150,15):      # the lid's edge: the last skin above the eyeball
            last=None
            for z in np.arange(ez+.0125,ez-.006,-.0003):
                h=bv.ray_cast(V((1,y,z)),V((-1,0,0)))[0]
                if h is None or last is not None and last.x-h.x>.0012: break
                last=h
            if last is not None and last.z<ez+.0118 and last.z>ez-.0050: P.append(last+V((.0004,0,.0001)))
        print('lid points',len(P))
        for _ in range(2): P=P[:1]+[(a+b_*2+d)/4 for a,b_,d in zip(P,P[1:],P[2:])]+P[-1:]
        P=K.spline(P,2); n=len(P)-1; st.append(K.tube(P,[.0009*(.35+.65*math.sin(math.pi*i/n)) for i in range(n+1)],5,up=(1,0,0)))
        for i in range(1,n): 
            p=P[i]; u=i/n*2-1; o_=V((.0040,u*.0022,.0022)); st.append(K.tube([p,p+o_*.6+V((0,0,-.0003)),p+o_],[.00042,.0003,.00006],3,caps=False,up=(0,0,1)))
    K.drop('eyelashes'); a=K.add('lashes',st,INK,like='body'); a.vertex_groups.clear()
    for s,k in((1,'lid_l'),(-1,'lid_r')): a.vertex_groups.new(name=k).add([v.index for v in a.data.vertices if v.co.y*s>0],1,'REPLACE')
lashes()
# ---------------------------------------------------------------- teeth
def teeth():
    """One curved strip above and one below, with shallow lines between the teeth, well behind the lips; the inside of the mouth is dark."""
    IV=mat('opening_plain__BDB09A'); GUM=mat('opening_plain__5A2420'); m=F['mouth']; fx=F['lip'].x-.0150; R_=.0172
    def strip(z0,z1,k):
        n=49; bm=bmesh.new(); rows=[]
        for i in range(n):
            a=(i/(n-1)*2-1)*.98; g=.00035*(abs(math.sin((a*R_*k/.0066)*math.pi+math.pi/2*0))<.22); r=R_*k-g; P=V((fx-R_+r*math.cos(a),r*math.sin(a)*.98,0)); d=V((math.cos(a),math.sin(a),0)); rows.append([bm.verts.new(P+V((0,0,z))+d*o) for z,o in((z0,-.0012),(z0+(z1-z0)*.25,0),(z1,0),(z1,-.003))])
        for x,y in zip(rows,rows[1:]):
            for i in range(3): bm.faces.new((x[i],y[i],y[i+1],x[i+1]))
        bm.normal_update()
        if sum(f.normal.dot(V((1,0,0))) for f in bm.faces)<0: bmesh.ops.reverse_faces(bm,faces=bm.faces[:])
        return [bm]
    K.add('teethU',strip(m.z-.0022,m.z+.0085,1.),IV,'head'); K.add('teethL',strip(m.z-.0048,m.z-.0120,.90),IV,'jaw')
    K.add('tongue',[K.ell((fx-.020,0,m.z-.0065),(.015,.011,.0032))],GUM,'jaw')
    bag=K.ell((fx-.020,0,m.z-.001),(.019,.0235,.0155),seg=24); bmesh.ops.reverse_faces(bag,faces=bag.faces[:]); bmesh.ops.delete(bag,geom=[v for v in bag.verts if v.co.x>fx-.010],context='VERTS')
    K.add('mouthIn',[bag],mat('opening_plain__2B0F0D'),weights=lambda c:{'head':max(.001,min(1,(c.z-m.z+.008)/.012)),'jaw':max(.001,1-min(1,(c.z-m.z+.008)/.012))})
    b=K.o('body'); b.data.materials.append(D.materials[mat('opening_plain__2B0F0D')]); k=len(b.data.materials)-1; c=0
    for p in b.data.polygons:
        q=p.center
        if abs(q.y)<.032 and .03<q.x<F['lip'].x-.004 and abs(q.z-m.z)<.035:
            h=bv.ray_cast(q+p.normal*.0008,V((1,0,0)),.2); inside=h[0] is not None or p.normal.x<-.2
            if inside and q.x>-.0: p.material_index=k; c+=1
    print('mouth faces',c)
teeth()
# ---------------------------------------------------------------- the cap
def cap():
    N=72; O=V((F['hx']+.002,0,0)); ring=[]
    for a in np.linspace(0,2*math.pi,N+1)[:-1]:
        d=V((math.cos(a),math.sin(a),0)); z=ez+.03
        for _ in range(6):
            h=bv.ray_cast(V((O.x,0,z))+d*.3,-d,.28); q=h[0] if h[0] else V((O.x,0,z))+d*.085; z=q.z-rim(q)
        hz=K.cloth_bvh('body','hair').ray_cast(V((O.x,0,z))+d*.3,-d,.28); r=max((q-V((O.x,0,z))).length,min((hz[0]-V((O.x,0,z))).length,(q-V((O.x,0,z))).length+.006) if hz[0] else 0); ring.append([a,r,z])
    r=np.array([x[1] for x in ring]); 
    ears=np.abs(np.sin([x[0] for x in ring]))>.8; r=np.minimum(r,np.where(ears,np.percentile(r,60)*.95,9))
    for _ in range(5): r=(np.roll(r,1)+2*r+np.roll(r,-1))/4
    r+=.0045; top=F['top']+.016; z0=np.array([x[2] for x in ring]); A=[x[0] for x in ring]; M=16
    full=lambda j,a: 1.0
    def pt(i,u,off=0):   # u 0 at the edge, 1 at the button
        i%=N; a=A[i]; front=max(0,math.cos(a))**1.5; h=top-z0[i]; e=2.5+1.1*front; s=math.sin(u*math.pi/2); c=math.cos(u*math.pi/2); rr=r[i]*max(0,c)**(2/e)*(1+.020*math.sin(math.pi*min(1,u*1.6))); zz=z0[i]+h*s**(2/e*1.15); p=V((O.x+rr*math.cos(a)-.004*s,rr*math.sin(a),zz)); n=V((math.cos(a)*c,math.sin(a)*c,s+.02)).normalized(); return p+n*off
    U=[0,.03,.07,.12,.18,.25,.33,.42,.51,.60,.69,.77,.84,.90,.95]; bm=bmesh.new(); vs=[[bm.verts.new(pt(i,u)) for i in range(N)] for u in U]; tp=bm.verts.new(V((O.x-.004,0,top)))
    for a,b in zip(vs,vs[1:]):
        for i in range(N): bm.faces.new((a[i],a[(i+1)%N],b[(i+1)%N],b[i]))
    for i in range(N): bm.faces.new((vs[-1][i],vs[-1][(i+1)%N],tp))
    inn=[bm.verts.new(pt(i,.10,-.0035)) for i in range(N)]; low=[bm.verts.new(pt(i,0,-.0030)) for i in range(N)]
    for i in range(N): j=(i+1)%N; bm.faces.new((vs[0][j],vs[0][i],low[i],low[j])); bm.faces.new((low[j],low[i],inn[i],inn[j]))
    seams=[]; st=[]
    for k in range(6):
        i=round((30+60*k)/360*N)%N; seams.append(K.tube([pt(i,u,.0002) for u in np.linspace(.01,.985,22)],.0011,5,up=(0,1,0)))
        for s in(-1,1):
            for j in range(20):
                u=.03+j*.045
                if u<.93: f=lambda uu:pt(i,uu,.0006).lerp(pt(i+s,uu,.0006),min(1,.45/(max(.12,math.cos(uu*math.pi/2))))); st.append(K.tube([f(u),f(u+.024)],.00042,3,up=(0,0,1)))
    for zz in(.055,):
        for i in range(N): st.append(K.tube([pt(i,zz,.0006),pt(i,zz,.0006).lerp(pt(i+1,zz,.0006),.6)],.00042,3,up=(0,0,1)))
    # eyelets
    for k in range(6):
        i=round((60*k)/360*N)%N; p=pt(i,.60,.0004); n=(pt(i,.60,.01)-pt(i,.60)).normalized(); seams.append(K.ring(p,.0030,.0009,axis=n,seg=12))
    but=K.ell((O.x-.004,0,top+.0005),(.0065,.0065,.0032)); band=K.tube([pt(i,0,-.0006)+V((0,0,.0045)) for i in range(N)],1,8,closed=True,flat=(.0016,.0050),up=(0,0,1))
    # the brim: a curved, slightly drooping board from the front third of the edge
    W=math.radians(56); nb,nr=30,12; up_=[];dn=[]; E=[]
    def edge(a):
        x=(a%(2*math.pi))/(2*math.pi)*N; i=int(x); return pt(i,0).lerp(pt(i+1,0),x-i)
    for j in range(nr+1):
        q=j/nr; row=[]
        for i in range(nb+1):
            s=i/nb*2-1; a=s*W; p=edge(a); L=.074*(1-abs(s)**2.6)**.62; y=p.y*(1+.10*q*(1-abs(s)**3)); x=p.x+L*q; row.append(V((x,y,p.z+.004-.024*(y/.075)**2*q*min(1,L/.035)-.20*L*q-.05*L*q*q)))
        up_.append(row)
    bb=bmesh.new(); T_=.0016; a_=[[bb.verts.new(p+V((0,0,T_))) for p in row] for row in up_]; b_=[[bb.verts.new(p-V((0,0,T_))) for p in row] for row in up_]
    for j in range(nr):
        for i in range(nb): bb.faces.new((a_[j][i],a_[j+1][i],a_[j+1][i+1],a_[j][i+1])); bb.faces.new((b_[j][i],b_[j][i+1],b_[j+1][i+1],b_[j+1][i]))
    for i in range(nb): bb.faces.new((a_[nr][i],b_[nr][i],b_[nr][i+1],a_[nr][i+1]))
    bmesh.ops.remove_doubles(bb,verts=bb.verts,dist=.0004); bmesh.ops.recalc_face_normals(bb,faces=bb.faces)
    seams.append(K.tube([p for p in up_[nr]],.0021,6,up=(0,0,1)))
    for q in(3,5,7,9,11):
        row=[up_[q][i]+V((0,0,T_+.0003)) for i in range(2,nb-1)]
        for a,b in zip(row,row[1:]): st.append(K.tube([a,a.lerp(b,.62)],.00040,3,up=(0,0,1)))
    K.add('hat',[bm,bb,but],RED,'head'); K.add('hatSeam',seams,RED,'head'); K.add('hatBand',[band],DARKRED,'head'); K.add('hatThread',st,DARKRED,'head')
cap()
exec(open('/tmp/own/shirt.py').read()) if __import__('os').path.exists('/tmp/own/shirt.py') else None
for o in D.objects:
    if o.type=='MESH' and o.parent==arm: o.data.calc_loop_triangles(); print(o.name,len(o.data.loop_triangles))
bpy.ops.wm.save_as_mainfile(filepath='/tmp/own/tk/owner_rig2.blend')
