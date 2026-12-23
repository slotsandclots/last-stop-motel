# see.py blend outprefix res views... ; view = ex,ey,ez,tx,ty,tz,lens[,frame]
import sys,bpy; from mathutils import Vector
import math
bpy.ops.wm.open_mainfile(filepath=sys.argv[1]); sc=bpy.context.scene
for o in list(bpy.data.objects):
    if o.type in('LIGHT','CAMERA'): bpy.data.objects.remove(o)
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.6,.68,.8,1); w.node_tree.nodes['Background'].inputs[1].default_value=.7
l=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); l.data.energy=3.5; l.data.angle=.05; l.rotation_euler=(math.radians(50),0,math.radians(120)); sc.collection.objects.link(l)
bpy.ops.mesh.primitive_plane_add(size=60); c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); sc.collection.objects.link(c); sc.camera=c
sc.render.engine='CYCLES'; sc.cycles.samples=12; sc.cycles.use_denoising=True; X,Y=map(int,sys.argv[3].split('x')); sc.render.resolution_x=X; sc.render.resolution_y=Y; sc.render.resolution_percentage=100; sc.render.image_settings.file_format='JPEG'; sc.render.use_persistent_data=True
for h in ('toolbox','hammer'):
    if 'hide' in sys.argv and bpy.data.objects.get('Owner_'+h): bpy.data.objects['Owner_'+h].hide_render=True
import math
from mathutils import Matrix
if 'truck' in sys.argv:
    for f,ns in(('opening_truck',['P_body','P_door']),('opening_props',['P_wheel','P_cargo','P_cactus'])):
        with bpy.data.libraries.load(f'/tmp/own/tk/{f}.blend') as (s,d): d.objects=ns
        for o in d.objects:
            sc.collection.objects.link(o); o.data.transform(Matrix.Scale(.01,4)); o.location=(-10,-.9,0)
            if o.name=='P_door': door=o; o.data.transform(Matrix.Translation((-.86,-.9,0))); o.location=(-10+.86,0,0)
            if o.name=='P_wheel':
                for x,s in((1.66,1),(1.66,-1),(-1.52,1),(-1.52,-1)):
                    c2=o.copy(); sc.collection.objects.link(c2); c2.location=(-10+x,-.9+.76*s,.37); c2.rotation_euler=(0,0,math.pi if s>0 else 0)
                o.hide_render=True
            if o.name=='P_cactus': o.location=(-11.96,-.5,.68)
def lin(a,b,t): return min(1,max(0,(t-a)/(b-a)))
def dr(t):
    x=lin(10.9,11.6,t); return 58*x*x*(3-2*x)*(1-lin(13.5,13.86,t)**1.8)
i=0
for v in sys.argv[4:]:
    if v in('hide','truck'): continue
    v=[float(x) for x in v.split(',')]; c.location=v[:3]; c.rotation_euler=(Vector(v[3:6])-Vector(v[:3])).to_track_quat('-Z','Y').to_euler(); c.data.lens=v[6]
    if len(v)>7:
        sc.frame_set(round((v[7]-10.4)*30))
        if 'truck' in sys.argv: door.rotation_euler=(0,0,-math.radians(dr(v[7])))
    sc.render.filepath=f'/tmp/face/{sys.argv[2]}{i:02d}.jpg'; bpy.ops.render.render(write_still=True); i+=1
