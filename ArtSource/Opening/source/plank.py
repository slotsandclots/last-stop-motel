"""Weathered boards for the doors and windows: python plank.py  -> tk/opening_wood_*.png and SM_PlankA/B.
Each is modelled as a 5 x 230 x 20 cm board and stored in a 100 cm cube, so the game can size it like its plain boxes."""
import sys; sys.path[:0]=['/tmp/own']
import bpy,bmesh,math,numpy as np,os
from PIL import Image,ImageFilter
from mathutils import Vector as V, Matrix
TX='/tmp/own/tk/'; OUT=sys.argv[1]; GLB='/tmp/op/models'
def texture():
    r=np.random.default_rng(3); W,H=1024,256; y,x=np.mgrid[0:H,0:W].astype(float)
    g=lambda sx,sy:(lambda a:(a-a.mean())/a.std())(np.real(np.fft.ifft2(np.fft.fft2(r.normal(size=(H,W)))*np.exp(-2*(np.pi**2)*((np.fft.fftfreq(W)[None]*sx)**2+(np.fft.fftfreq(H)[:,None]*sy)**2)))))
    warp=g(150,14)*5; kn=np.zeros_like(x); dark=np.zeros_like(x)
    for kx,ky,s in((210,90,13),(640,170,10),(900,60,8)):
        d=np.hypot((x-kx)/1.9,y-ky); warp+=np.sign(y-ky)*s*1.3*np.exp(-(d/(s*2.2))**2); dark+=np.exp(-(d/s)**4)*(.75+.25*np.cos(d*1.2))
    v=y+warp; rings=.5+.5*np.sin(v*2*np.pi/19+1.5*np.sin(v*2*np.pi/61)); fib=g(60,.8); fine=g(18,.6)
    crack=np.clip(g(120,1.1)-1.9,0,1.2)
    col=.80+.11*rings**2+.045*fib+.03*fine-.45*dark-.42*crack+.05*g(90,30)
    c=np.stack([col*(1+.02*g(120,40)),col*.985,col*.95],-1); h=.5*rings+.35*fib+.25*fine-2.2*crack-.6*dark
    Image.fromarray(np.uint8(np.clip(c,0,1)*255)).save(TX+'opening_wood_BaseColor.png')
    gx=(np.roll(h,-1,1)-np.roll(h,1,1))*.45; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*.45; N=np.stack([-gx,-gy,np.ones_like(h)],-1); N/=np.linalg.norm(N,axis=-1,keepdims=True); Image.fromarray(np.uint8((N*.5+.5)*255)).save(TX+'opening_wood_Normal_DX.png')
    Image.fromarray(np.uint8(np.clip(np.stack([1-.5*np.clip(crack,0,1),.80+.06*fine*.5,0*h],-1),0,1)*255)).save(TX+'opening_wood_ORM.png')
texture()
bpy.ops.wm.read_factory_settings(use_empty=True)
def lin(h): return [(lambda c:c/12.92 if c<=.04045 else ((c+.055)/1.055)**2.4)(int(h[i:i+2],16)/255) for i in(0,2,4)]+[1]
def mat(name,rough=None):
    base,_,hx=name.partition('__'); m=bpy.data.materials.new(name); m.use_nodes=True; T=m.node_tree; b=T.nodes['Principled BSDF']; mx=T.nodes.new('ShaderNodeMix'); mx.data_type='RGBA'; mx.blend_type='MULTIPLY'; mx.inputs[0].default_value=1
    im=lambda k,cs:(lambda n:(setattr(n,'image',bpy.data.images.load(f'{TX}{base}_{k}.png')),setattr(n.image.colorspace_settings,'name',cs),n)[2])(T.nodes.new('ShaderNodeTexImage'))
    A=[i for i in mx.inputs if i.type=='RGBA']; T.links.new(im('BaseColor','sRGB').outputs[0],A[0]); A[1].default_value=lin(hx); T.links.new([o for o in mx.outputs if o.type=='RGBA'][0],b.inputs['Base Color'])
    nm=T.nodes.new('ShaderNodeNormalMap'); T.links.new(im('Normal_DX','Non-Color').outputs[0],nm.inputs['Color']); T.links.new(nm.outputs[0],b.inputs['Normal']); b.inputs['Roughness'].default_value=.85; return m
def plank(name,hexc,seed,v0):
    r=np.random.default_rng(seed); X,Y,Z=5.,230.,20.; n=30; bm=bmesh.new(); uv=bm.loops.layers.uv.new('UVMap'); rows=[]; bev=.7
    prof=[(-X/2,-Z/2+bev),(-X/2,Z/2-bev),(-X/2+bev,Z/2),(X/2-bev,Z/2),(X/2,Z/2-bev),(X/2,-Z/2+bev),(X/2-bev,-Z/2),(-X/2+bev,-Z/2)]
    fr=np.linspace(-.5,.5,4)              # the face in strips across, so the ends can splinter
    sec=[(-X/2,-Z/2+bev+(Z-2*bev)*i/6) for i in range(7)]+[(-X/2+bev,Z/2),(X/2-bev,Z/2)]+[(X/2,Z/2-bev-(Z-2*bev)*i/6) for i in range(7)]+[(X/2-bev,-Z/2),(-X/2+bev,-Z/2)]
    m=len(sec); jag=[r.uniform(0,6.5) for _ in range(9)],[r.uniform(0,6.5) for _ in range(9)]; edge=[r.normal(0,.28,n+1),r.normal(0,.28,n+1)]; bow_=r.uniform(-.5,.5)
    for a in range(n+1):
        t=a/n; row=[]
        for k,(x,z) in enumerate(sec):
            u=(z+Z/2)/Z*8; i=min(7,int(u)); y=-Y/2+Y*t
            for side,j in((0,jag[0]),(1,jag[1])):
                d=(j[i]*(1-u+i)+j[i+1]*(u-i)); w=max(0,1-(t if side==0 else 1-t)*n/3); y+=(d*w if side==0 else -d*w)
            zz=z+(edge[1][a] if z>Z/2-1 else edge[0][a] if z<-Z/2+1 else 0); row.append(bm.verts.new((x+bow_*math.sin(math.pi*t),y,zz)))
        rows.append(row)
    L=[0]
    for k in range(m): p,q=sec[k],sec[(k+1)%m]; L.append(L[-1]+math.dist(p,q))
    for a in range(n):
        for k in range(m):
            q=(k+1)%m; f=bm.faces.new((rows[a][k],rows[a+1][k],rows[a+1][q],rows[a][q]))
            for l,(aa,kk) in zip(f.loops,((a,k),(a+1,k),(a+1,k+1),(a,k+1))): l[uv].uv=(aa/n*1.0+v0,L[kk]/52+v0*.7)
    for row in(rows[0],rows[-1]):
        c=bm.verts.new(sum((v.co for v in row),V())/m+V((0,0,0)))
        for k in range(m):
            f=bm.faces.new((row[k],row[(k+1)%m],c))
            for l in f.loops: l[uv].uv=(l.vert.co.x/30+.3,l.vert.co.z/52+.2)
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    nails=[]
    for sy in(-1,1):
        for sz in(-1,1):
            c=V((-X/2-.12,sy*(Y/2-14)+r.uniform(-3,3),sz*4.6+r.uniform(-1,1))); g=bmesh.ops.create_cone(bm,cap_ends=True,segments=10,radius1=.95,radius2=.75,depth=.5,matrix=Matrix.Translation(c)@Matrix.Rotation(-math.pi/2,4,'Y')); 
            for v in g['verts']:
                for f in v.link_faces: f.material_index=1
    bmesh.ops.triangulate(bm,faces=[f for f in bm.faces if len(f.verts)>4]); me=bpy.data.meshes.new(name); bm.to_mesh(me); o=bpy.data.objects.new(name,me); bpy.context.scene.collection.objects.link(o); me.materials.append(mat('opening_wood__'+hexc)); me.materials.append(mat('opening_plain__5A4A40'))
    for p in me.polygons: p.use_smooth=True
    me.set_sharp_from_angle(angle=math.radians(38)); me.transform(Matrix.Diagonal((1/X,1/Y,1/Z,1)))      # one metre each way
    me.update(); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    src=open('/tmp/own/export.py').read(); ns={}; i=src.index('FBX='); exec(src[i:src.index('\n',i)],globals(),ns)
    bpy.ops.export_scene.fbx(filepath=f'{OUT}/{name}.fbx',use_selection=True,object_types={'MESH'},use_mesh_modifiers=True,**ns['FBX']); bpy.ops.export_scene.gltf(filepath=f'{GLB}/{name}.glb',use_selection=True,export_format='GLB',export_image_format='JPEG'); print(name,len(me.polygons),o.dimensions[:])
plank('SM_PlankA','8F8068',1,.0); plank('SM_PlankB','9A6B48',2,.37)
for k in('BaseColor','ORM','Normal_DX'): __import__('shutil').copy(f'{TX}opening_wood_{k}.png',f'{OUT}/textures/')
