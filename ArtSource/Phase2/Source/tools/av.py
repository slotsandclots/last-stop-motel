# av.py FILE OUT CLIP COUNT VIEW(front|side|counter)... : strips of a clip
import bpy,sys,math
from PIL import Image
from mathutils import Vector as V
F,OUT=sys.argv[1:3]; JOBS=eval(sys.argv[3])
bpy.ops.wm.open_mainfile(filepath=F);a=bpy.data.objects['Armature'];sc=bpy.context.scene;a.animation_data_create()
for o in list(bpy.data.objects):
    if o.type in('LIGHT','CAMERA'): bpy.data.objects.remove(o)
bpy.ops.mesh.primitive_plane_add(size=40);g=bpy.data.materials.new('g');g.use_nodes=True;g.node_tree.nodes['Principled BSDF'].inputs[0].default_value=(.34,.3,.26,1);bpy.context.object.data.materials.append(g)
L=bpy.data.lights.new('s','SUN');L.energy=3.2;L.angle=.05;o=bpy.data.objects.new('s',L);o.rotation_euler=(math.radians(50),0,math.radians(65));sc.collection.objects.link(o)
w=sc.world or bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;b=w.node_tree.nodes.get('Background');b.inputs[0].default_value=(.7,.74,.8,1);b.inputs[1].default_value=.8
sc.render.engine='CYCLES';sc.cycles.samples=6;sc.cycles.use_denoising=True;sc.render.use_persistent_data=True;sc.view_settings.view_transform='AgX'
c=bpy.data.cameras.new('c');co=bpy.data.objects.new('c',c);sc.collection.objects.link(co);sc.camera=co
VW={'front':((4,0,1.2),(0,0,.9),62,250,430),'side':((0,4.2,1.1),(0,0,.9),62,300,430),'back':((-4,0,1.2),(0,0,.9),62,250,430),'counter':((1.75,.25,1.62),(0,0,1.33),40,330,330),'q':((3,2.4,1.4),(0,0,.9),62,250,430)}
rows=[]
for clip,n,v in JOBS:
    A=bpy.data.actions[clip];a.animation_data.action=A;a.animation_data.action_slot=A.slots[0];f0,f1=A.frame_range;p,t,l,W,H=VW[v];sc.render.resolution_x=W;sc.render.resolution_y=H;c.lens=l;co.location=V(p);co.rotation_euler=(V(t)-V(p)).to_track_quat('-Z','Y').to_euler();r=Image.new('RGB',(W*n,H))
    for i in range(n): sc.frame_set(int(round(f0+(f1-f0)*i/n)));sc.render.filepath=OUT+'_t.png';bpy.ops.render.render(write_still=True);r.paste(Image.open(sc.render.filepath).convert('RGB'),(W*i,0))
    rows.append(r)
q=Image.new('RGB',(max(r.width for r in rows),sum(r.height for r in rows)));y=0
for r in rows: q.paste(r,(0,y));y+=r.height
q.save(OUT,quality=88)
