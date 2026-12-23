import bpy,sys,math,subprocess,os
sys.path.insert(0,'/home/claude/art/scripts/phase2')
import p2ctx as X
from mathutils import Vector as V,Quaternion
N=sys.argv[1]; MODE=sys.argv[2]; SEED=int(sys.argv[3]); ONLY=[int(x) for x in sys.argv[4].split(',')] if len(sys.argv)>4 else None
OUT=f'/tmp/clip/{N}_{MODE}'; os.makedirs(OUT,exist_ok=True)
bpy.ops.wm.open_mainfile(filepath=f'{X.out_dir(N)}/{N}.blend');a=bpy.data.objects['Armature'];sc=bpy.context.scene;a.animation_data_create()
for o in list(bpy.data.objects):
    if o.type in('LIGHT','CAMERA'): bpy.data.objects.remove(o)
def mat(n,c,r=.8): m=bpy.data.materials.new(n);m.use_nodes=True;b=m.node_tree.nodes['Principled BSDF'];b.inputs[0].default_value=(*c,1);b.inputs['Roughness'].default_value=r;return m
def box(c,d,m): bpy.ops.mesh.primitive_cube_add(size=1,location=c);o=bpy.context.object;o.scale=d;o.data.materials.append(m);return o
bpy.ops.mesh.primitive_plane_add(size=60);bpy.context.object.data.materials.append(mat('g',(.42,.33,.25)))
if MODE=='talk':
    box((-2.6,0,1.5),(.1,9,3.2),mat('w',(.80,.62,.42)));box((-2.52,0,.5),(.1,9,1.0),mat('w2',(.05,.32,.33)));box((.86,0,.52),(.5,5,1.04),mat('d',(.25,.12,.06),.5));box((.86,0,1.06),(.6,5,.05),mat('t',(.55,.36,.2),.4))
else: box((0,4,1.5),(40,.1,3.2),mat('w',(.80,.62,.42)));box((0,3.92,.5),(40,.1,1.0),mat('w2',(.05,.32,.33)))
L=bpy.data.lights.new('s','SUN');L.energy=2.6;L.angle=.12;L.color=(1,.88,.72);o=bpy.data.objects.new('s',L);o.rotation_euler=(math.radians(48),0,math.radians(50));sc.collection.objects.link(o)
w=sc.world or bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;b=w.node_tree.nodes.get('Background');b.inputs[0].default_value=(.75,.78,.82,1);b.inputs[1].default_value=.75
sc.render.engine='CYCLES';sc.cycles.samples=10;sc.cycles.use_denoising=True;sc.render.use_persistent_data=True;sc.view_settings.view_transform='AgX';sc.view_settings.exposure=.5
sc.render.threads_mode='FIXED';sc.render.threads=1;sc.render.image_settings.file_format='JPEG';sc.render.image_settings.quality=93
c=bpy.data.cameras.new('c');co=bpy.data.objects.new('c',c);sc.collection.objects.link(co);sc.camera=co;sc.render.resolution_x,sc.render.resolution_y=(720,720) if MODE=='talk' else (1280,720)
PB=list(a.pose.bones)
def grab(clip,sec):
    A=bpy.data.actions[clip];a.animation_data.action=A;a.animation_data.action_slot=A.slots[0];f0,f1=A.frame_range;x=f0+(sec*30)%(f1-f0);sc.frame_set(int(x),subframe=x-int(x));return [(p.location.copy(),p.rotation_quaternion.copy()) for p in PB]
def put(P,Q=None,t=0):
    a.animation_data.action=None
    for p,(l,q),(l2,q2) in zip(PB,P,Q or P): p.location=l.lerp(l2,t);p.rotation_quaternion=q.slerp(q2 if q.dot(q2)>=0 else -q2,t)
    bpy.context.view_layer.update()
hr=a.data.bones['head'].matrix_local.to_quaternion()
def look():
    pb=a.pose.bones['head'];q=pb.matrix.to_quaternion()@hr.inverted();e=pb.head+q@V((.09,0,.08));d=q.inverted()@(co.location-e);return math.degrees(math.atan2(d.y,d.x)),math.degrees(math.atan2(d.z,math.hypot(d.x,d.y)))
if MODE=='talk':
    h=a.data.bones['head'].head_local.z; co.location=(2.05,.30,1.62);co.rotation_euler=(V((0,.02,h-.17))-co.location).to_track_quat('-Z','Y').to_euler();c.lens=52
    wav=f'/tmp/vo/{N}.wav';dur=(os.path.getsize(wav)-44)/48000;ST=.9;n=int((ST+dur+.9)*30)
    poses=[];tk=0.;id_=1.5+SEED*.3;mix=0.
    for i in range(n):
        on=ST<=i/30<ST+dur+.35; mix=min(1,mix+1/30/.28) if on else max(0,mix-1/30/.28); tk=tk+1/30 if on or mix>0 else 0; id_+=1/30; s=mix*mix*(3-2*mix); put(grab('A_Idle',id_),grab('A_Talk',tk),s); poses.append([(p.location.copy(),p.rotation_quaternion.copy()) for p in PB]); 
        if i==0: ls=[]
        ls.append(look())
    r=subprocess.run(['/tmp/clip/ft',wav,str(ST),str(SEED),'.5'],input='\n'.join(f'{x} {y}' for x,y in ls),capture_output=True,text=True).stdout.split('\n')
    keys=[o.data.shape_keys.key_blocks for o in bpy.data.objects if o.type=='MESH' and o.data.shape_keys]
    for i in range(n):
        if ONLY and i not in ONLY: continue
        put(poses[i]);_,bl,sm,br,ja,wi,ro,ls_,lu=map(float,r[i].split());W=dict(Blink=bl,Smile=sm,BrowUp=br,Jaw=ja,Wide=wi,Round=ro,LookL=max(0,ls_/14),LookR=max(0,-ls_/14),LookU=max(0,lu/9),LookD=max(0,-lu/11))
        for k in keys:
            for m,v in W.items():
                if m in k: k[m].value=min(1,v)
        sc.render.filepath=f'{OUT}/{i:04d}.jpg';bpy.ops.render.render(write_still=True)
else:
    n=66;c.lens=32;co.location=(.3,-4.4,1.35);co.rotation_euler=(V((0,0,.92))-co.location).to_track_quat('-Z','Y').to_euler();A=bpy.data.actions['A_Brisk'];LEN=(A.frame_range[1]-A.frame_range[0])/30
    for i in range(n):
        if ONLY and i not in ONLY: continue
        x=-1.95+1.75*i/30; put(grab('A_Brisk',(x+5)/2.3)); a.location.x=x; sc.render.filepath=f'{OUT}/{i:04d}.jpg';bpy.ops.render.render(write_still=True)
