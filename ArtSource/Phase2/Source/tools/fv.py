import bpy,sys,math
sys.path.insert(0,'/home/claude/art/scripts/phase2')
from PIL import Image,ImageDraw
from mathutils import Vector as V
F,OUT=sys.argv[1:3]; SHOTS=eval(sys.argv[3])
bpy.ops.wm.open_mainfile(filepath=F);a=bpy.data.objects['Armature'];sc=bpy.context.scene
if a.animation_data: a.animation_data.action=None
for o in list(bpy.data.objects):
    if o.type in('LIGHT','CAMERA'): bpy.data.objects.remove(o)
L=bpy.data.lights.new('s','SUN');L.energy=3;L.angle=.1;o=bpy.data.objects.new('s',L);o.rotation_euler=(math.radians(50),0,math.radians(65));sc.collection.objects.link(o)
w=sc.world or bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;b=w.node_tree.nodes.get('Background');b.inputs[0].default_value=(.7,.74,.8,1);b.inputs[1].default_value=.9
sc.render.engine='CYCLES';sc.cycles.samples=12;sc.cycles.use_denoising=True;sc.render.resolution_x=sc.render.resolution_y=420;sc.view_settings.view_transform='AgX'
c=bpy.data.cameras.new('c');co=bpy.data.objects.new('c',c);sc.collection.objects.link(co);sc.camera=co;c.lens=85
e=[o for o in bpy.data.objects if o.name.endswith('_eyes')][0];z=sum(v.co.z for v in e.data.vertices)/len(e.data.vertices);t=V((.08,0,z-.03));I=[]
for name,ks,ang in SHOTS:
    for o in bpy.data.objects:
        if o.type=='MESH' and o.data.shape_keys:
            for k in o.data.shape_keys.key_blocks: k.value=ks.get(k.name,0)
    r=math.radians(ang);co.location=t+V((math.cos(r),math.sin(r),.05))*.75;co.rotation_euler=(t-co.location).to_track_quat('-Z','Y').to_euler();sc.render.filepath=OUT+'_t.png';bpy.ops.render.render(write_still=True);m=Image.open(sc.render.filepath).convert('RGB');ImageDraw.Draw(m).text((8,8),name,fill=(255,0,0));I.append(m)
n=5;q=Image.new('RGB',(420*n,420*((len(I)+n-1)//n)));[q.paste(m,(420*(i%n),420*(i//n))) for i,m in enumerate(I)];q.save(OUT,quality=90)
