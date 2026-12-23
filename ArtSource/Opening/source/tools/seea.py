# seea.py blend out.jpg cols WxH side|front|back action:frame ... : follows the body
import sys,bpy,math; from mathutils import Vector
bpy.ops.wm.open_mainfile(filepath=sys.argv[1]); sc=bpy.context.scene; arm=bpy.data.objects['Armature']
for o in list(bpy.data.objects):
    if o.type in('LIGHT','CAMERA'): bpy.data.objects.remove(o)
out,cols,res,ang=sys.argv[2],int(sys.argv[3]),sys.argv[4],float(sys.argv[5]); X,Y=map(int,res.split('x'))
c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(c); sc.camera=c; bpy.ops.mesh.primitive_plane_add(size=60)
sc.render.engine='CYCLES'; sc.cycles.samples=6; sc.cycles.use_denoising=True; sc.cycles.max_bounces=2; sc.render.use_persistent_data=True
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.6,.68,.8,1); w.node_tree.nodes['Background'].inputs[1].default_value=.8
l=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); l.data.energy=3; l.rotation_euler=(math.radians(45),0,math.radians(ang+60)); sc.collection.objects.link(l)
sc.render.resolution_x=X; sc.render.resolution_y=Y; sc.render.resolution_percentage=100; sc.render.image_settings.file_format='JPEG'; fs=[]
for i,a in enumerate(sys.argv[6:]):
    a=a.split(':'); n,f=a[0],a[1]; act=bpy.data.actions[n]; arm.animation_data.action=act; arm.animation_data.action_slot=act.slots[0]; sc.frame_set(int(f)); 
    m=arm.matrix_world@arm.pose.bones['pelvis'].head; h=math.radians(ang); foc=Vector((m.x,m.y,.92)); d=5.2; ln=62
    if len(a)>2: foc=arm.matrix_world@arm.pose.bones[a[2]].head; d=2.2; ln=60
    c.location=foc+Vector((math.cos(h)*d,math.sin(h)*d,.25)); c.rotation_euler=(foc-c.location).to_track_quat('-Z','Y').to_euler(); c.data.lens=ln
    p=out+f'_{i:03d}.jpg'; sc.render.filepath=p; bpy.ops.render.render(write_still=True); fs.append(p)
from subprocess import run
open(out+'.txt','w').write(''.join(f'file {p}\n' for p in fs)); run(f'ffmpeg -v error -y -f concat -safe 0 -i {out}.txt -vf tile={cols}x{-(-len(fs)//cols)} -frames:v 1 {out}',shell=True)
