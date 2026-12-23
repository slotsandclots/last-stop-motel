import sys; sys.path.insert(0,'/tmp/own')
import act as A, bpy, math
from act import *
import types
for o in made:
    try: bpy.data.objects.remove(o)
    except Exception: pass
sc=bpy.context.scene
for o in list(bpy.data.objects):
    if o.type in('LIGHT','CAMERA') or o.name in('Owner_toolbox','Owner_hammer'): bpy.data.objects.remove(o)
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[1].default_value=.7; w.node_tree.nodes['Background'].inputs[0].default_value=(.6,.68,.8,1)
l=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); l.data.energy=3; l.rotation_euler=(.8,0,-1); sc.collection.objects.link(l)
c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(c); sc.camera=c; sc.render.engine='CYCLES'; sc.cycles.samples=10; sc.cycles.use_denoising=True; sc.render.resolution_x=sc.render.resolution_y=360; sc.render.image_settings.file_format='JPEG'
f=cheer(1.45); faces('A_Hammer',[f],0); a=bpy.data.actions.new('x'); R.key(a,[f]); sc.frame_set(0)
W=R.fk(f)
i=0
for s in 'rl':
  p=W[f'middle_01_{s}'].translation
  for e in((-.7,0,.05),(.7,0,.05),(0,-.7*(1 if s=='r' else -1),.05)):
    c.location=p+V(e); c.rotation_euler=(p-c.location).to_track_quat('-Z','Y').to_euler(); c.data.lens=70; sc.render.filepath=f'/tmp/own/tk/f{i:02d}.jpg'; bpy.ops.render.render(write_still=True); i+=1
