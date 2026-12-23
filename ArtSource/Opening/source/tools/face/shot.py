# shot.py blend res view[,view] pose... ; pose = name:lid=1:yaw=20:pitch=0:jaw=6:brow=1:worry=0
import sys; sys.path.insert(0,'/tmp/face')
import bpy,math,time; from mathutils import Vector
import face
if sys.argv[1]=='build':
    bpy.ops.wm.open_mainfile(filepath='/tmp/face/owner_rig.blend'); face.add_face(bpy.data.objects['Armature']); bpy.ops.wm.save_as_mainfile(filepath='/tmp/face/rig_face.blend')
else: bpy.ops.wm.open_mainfile(filepath=sys.argv[1])
arm=bpy.data.objects['Armature']; sc=bpy.context.scene
for h in('toolbox','hammer','outfit','shoes'): bpy.data.objects['Owner_'+h].hide_render=(h!='outfit')
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; b=w.node_tree.nodes['Background'].inputs; b[0].default_value=(.75,.8,.9,1); b[1].default_value=.8
l=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); l.data.energy=2.2; l.data.angle=.2; l.rotation_euler=(math.radians(68),0,math.radians(65)); sc.collection.objects.link(l)
c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(c); sc.camera=c; c.data.clip_start=.01
r=sc.render; r.engine='CYCLES'; sc.cycles.samples=10; sc.cycles.use_denoising=True; r.threads_mode='FIXED'; r.threads=3
X,Y=map(int,sys.argv[2].split('x')); r.resolution_x=X; r.resolution_y=Y; r.resolution_percentage=100; r.image_settings.file_format='JPEG'; r.use_persistent_data=True
V={'front':((.95,0,1.575),(.1,0,1.572),130),'q':((.62,.56,1.59),(.07,0,1.572),130),'eyes':((.6,.03,1.60),(.12,0,1.60),150),'eyeq':((.45,.36,1.60),(.13,.02,1.60),170),'mouth':((.6,.05,1.53),(.12,0,1.525),150),'mouthq':((.42,.4,1.54),(.12,.01,1.52),150),'side':((.1,.9,1.55),(.09,0,1.55),120),'low':((.7,.3,1.40),(.08,0,1.54),110),'chest':((1.45,.35,1.5),(.05,0,1.45),50)}
def pose(d):
    for n in face.BONES:
        q=face.eye(d.get('yaw',0),d.get('pitch',0)) if n[0]=='e' else face.lid(d.get('lid',0)) if n[0]=='l' else face.jaw(d.get('jaw',0)) if n=='jaw' else face.brow(d.get('brow',0),d.get('worry',0),n[-1])
        pb=arm.pose.bones[n]; pb.rotation_mode='QUATERNION'; pb.rotation_quaternion=face.basis(arm,n,q)
if __name__=='__main__':
    for s in sys.argv[4:]:
        p=s.split(':'); pose({k:float(v) for k,v in (x.split('=') for x in p[1:])})
        for v in sys.argv[3].split(','):
            a,b,f=V[v]; c.location=a; c.rotation_euler=(Vector(b)-Vector(a)).to_track_quat('-Z','Y').to_euler(); c.data.lens=f
            r.filepath=f'/tmp/face/s/{p[0]}_{v}.jpg'; bpy.ops.render.render(write_still=True)
