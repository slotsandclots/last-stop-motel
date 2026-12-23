import sys; sys.path.insert(0,'/tmp/own')
from kit import *
import bpy
bpy.ops.wm.open_mainfile(filepath='/tmp/own/tk/truck_raw.blend')
H=dict(teal='3E8E8C',cream='EFE3C6',primer='8D8A84',chrome='C9D1CF',rubber='1E1F22',steel='8D9092',rust='8E4B32',wood='8A5634',seat='7A4632',dash='23262B',lens='FFF2C4',red='B3261E',grille='15171A',plate='F7C064',board='8A5634',mattress='D9CDB4',ladder='E0A040',can='BFC4C4',lidt='1D8283',lido='CD7342',rug='B93F29',rugend='A98046',terra='B5603C',cactus='5E8C5A',soil='3A2A20',bed='555555')
def lin(h): return [((int(h[i:i+2],16)/255+.055)/1.055)**2.4 for i in (0,2,4)]+[1]
for m in bpy.data.materials:
    if m.name in H:
        m.use_nodes=True; b=m.node_tree.nodes.get('Principled BSDF'); b.inputs['Base Color'].default_value=lin(H[m.name]); b.inputs['Metallic'].default_value=1 if m.name=='chrome' else 0; b.inputs['Roughness'].default_value=.25 if m.name=='chrome' else .5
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
V={'front':((520,430,190),(0,0,85),50),'rear':((-560,470,230),(-20,0,85),50),'side':((0,760,110),(0,0,95),45),'cab':((150,260,170),(10,10,110),50),'pillar':((230,330,150),(40,60,110),50),'face':((560,-120,120),(150,0,85),45)}
for n in sys.argv[3].split(','):
    e,t,f=V[n]; c.location=e; c.rotation_euler=(Vector(t)-Vector(e)).to_track_quat('-Z','Y').to_euler(); c.data.lens=f
    sc.render.filepath=f'/tmp/own/tk/{n}.jpg'; sc.render.image_settings.file_format='JPEG'; bpy.ops.render.render(write_still=True)
