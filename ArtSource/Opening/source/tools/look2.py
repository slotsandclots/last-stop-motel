import sys; sys.path.insert(0,'/tmp/own')
from kit import *
import bpy
bpy.ops.wm.open_mainfile(filepath='/tmp/own/tk/opening_truck.blend')
with bpy.data.libraries.load('/tmp/own/tk/opening_props.blend') as (s,d): d.objects=list(s.objects)
for q in d.objects: bpy.context.scene.collection.objects.link(q)
bpy.data.objects['P_toolbox'].data.transform(Matrix.Translation((60,230,40))); bpy.data.objects['P_hammer'].data.transform(Matrix.Translation((95,250,15))); bpy.data.objects['P_pack'].data.transform(Matrix.Translation((90,190,-92)))
o=bpy.data.objects
o['P_door'].data.transform(Matrix.Translation((86,90,0))@Matrix.Rotation(math.radians(-float(sys.argv[1])),4,'Z')@Matrix.Translation((-86,-90,0)))
for x,s in ((166,1),(166,-1),(-152,1),(-152,-1)):
    w=dup(o['P_wheel']); w.data.transform(Matrix.Rotation(math.pi if s>0 else 0,4,'Z')); w.data.transform(Matrix.Translation((x,76*s,37)))
o['P_wheel'].hide_render=True; o['P_cactus'].data.transform(Matrix.Translation((-196,40,68)))
sc=bpy.context.scene
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.55,.65,.8,1); w.node_tree.nodes['Background'].inputs[1].default_value=.7
g=box('ground',(0,0,-1),(4000,4000,2),'x' if 0 else None,0)if 0 else None
MATS['g']=bpy.data.materials.new('g'); box('ground',(0,0,-1),(6000,6000,2),'g',0)
l=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); l.data.energy=4; l.data.angle=.03; l.rotation_euler=(math.radians(50),0,math.radians(float(sys.argv[2]))); sc.collection.objects.link(l)
c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(c); sc.camera=c; c.data.clip_end=1e5
sc.render.engine='CYCLES'; sc.cycles.samples=20; sc.cycles.use_denoising=True; sc.render.resolution_x=960; sc.render.resolution_y=600; sc.view_settings.view_transform='AgX'
V={'front':((520,430,190),(0,0,85),50),'rear':((-560,470,230),(-20,0,85),50),'props':((-60,360,90),(60,215,25),60),'side':((0,760,110),(0,0,95),45),'cab':((150,260,170),(10,10,110),50),'pillar':((230,330,150),(40,60,110),50),'face':((560,-120,120),(150,0,85),45)}
for n in sys.argv[3].split(','):
    e,t,f=V[n]; c.location=e; c.rotation_euler=(Vector(t)-Vector(e)).to_track_quat('-Z','Y').to_euler(); c.data.lens=f
    sc.render.filepath=f'/tmp/own/tk/{n}.jpg'; sc.render.image_settings.file_format='JPEG'; bpy.ops.render.render(write_still=True)
