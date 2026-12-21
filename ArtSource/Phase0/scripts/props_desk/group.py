"""Group / check renders. usage: python -I group.py <name> <out.png> <resx> <resy> <samples> <slots,comma> <cam x,y,z> <target x,y,z> [lens]
Positions in UE cm (pivots placed at K.ue_to_bl(pivot)); cam/target in Blender metres world."""
import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, math
from mathutils import Vector
a = sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:]
name, out, rx, ry, spp, slots, cam, tgt = a[:8]
lens = float(a[8]) if len(a) > 8 else 35
sc = bpy.context.scene
for s in slots.split(','):
    ov = None
    if '@' in s:
        s, ov = s.split('@'); ov = [float(v) for v in ov.split(':')]
    path = f'{K.ROOT}/props/{s}/{s}.blend'
    with bpy.data.libraries.load(path) as (src, dst):
        dst.objects = [n for n in src.objects if n == 'SM_' + s]
    for o in dst.objects:
        sc.collection.objects.link(o); o.location = K.ue_to_bl(K.SPEC[s]['pivot'])
        if ov:   # display-only override for carried props (x:y:z[:rx:ry:rz deg]) - Blender world
            o.location = ov[:3]
            if len(ov) > 3: o.rotation_euler = [math.radians(v) for v in ov[3:6]]
# simple floor + back walls for context
import bmesh
def plane(nm, co, sz, rot, mat):
    me = bpy.data.meshes.new(nm); bm = bmesh.new(); bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=sz/2); bm.to_mesh(me)
    o = bpy.data.objects.new(nm, me); sc.collection.objects.link(o); o.location = co; o.rotation_euler = rot
    me.materials.append(K.mat(mat))
    me.uv_layers.new(); 
    for l in me.loops: me.uv_layers[0].data[l.index].uv = (me.vertices[l.vertex_index].co.x, me.vertices[l.vertex_index].co.y)
    return o
t = Vector([float(v) for v in tgt.split(',')]); c = Vector([float(v) for v in cam.split(',')])
if name == 'vanity':
    plane('floor', (4.4, -.68, 0), 4, (0, 0, 0), 'carpet_motel')
    plane('wall', (4.95, -.68, 1.3), 4, (0, math.radians(90), 0), 'stucco_terracotta')
    plane('side', (3.6, -.065, 1.3), 4, (math.radians(90), 0, 0), 'laminate_cream')
elif name == 'desk':
    plane('floor', (2.6, 3.0, 0), 6, (0, 0, 0), 'carpet_motel')
cm = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cm); cm.data.lens = lens
cm.location = c; cm.rotation_euler = (t - c).to_track_quat('-Z', 'Y').to_euler(); sc.camera = cm
k = bpy.data.objects.new('key', bpy.data.lights.new('key', 'SUN')); k.data.energy = 3.2; k.data.angle = math.radians(8)
k.rotation_euler = (math.radians(50), 0, math.radians(-120)); sc.collection.objects.link(k)
f = bpy.data.objects.new('fill', bpy.data.lights.new('fill', 'AREA')); f.data.energy = 250; f.data.size = 3
f.location = c + Vector((0, 0, 1.0)); f.rotation_euler = (t - f.location).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(f)
w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True
w.node_tree.nodes['Background'].inputs[0].default_value = (.55, .5, .45, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .7
sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = int(spp); sc.cycles.use_denoising = True
sc.render.resolution_x, sc.render.resolution_y = int(rx), int(ry); sc.view_settings.view_transform = 'AgX'
sc.render.filepath = out; bpy.ops.render.render(write_still=True)
print('rendered', out)
