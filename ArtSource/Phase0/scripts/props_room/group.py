import sys; sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk; rk.reset()
import bpy, math
from mathutils import Vector
K = rk.K
SLOTS = ['Room_Bed_Frame', 'Room_Bed_Headboard', 'Room_Bed_CleanCovers', 'Room_Bed_Laundry', 'Room_Nightstand', 'Room_Lamp_Base',
         'Room_Lamp_Shade', 'Room_TV', 'Room_WallPrint', 'Room_Clipboard', 'Room_TrashBin', 'Room_TrashLiner', 'Room_SodaCan', 'Room_TakeoutCarton']
LAUNDRY_OFF = Vector((0, -2.6, 0))
for s in SLOTS:
    path = f'{K.ROOT}/props/{s}/{s}.blend'
    with bpy.data.libraries.load(path, link=False) as (src, dst):
        dst.objects = [n for n in src.objects if n == f'SM_{s}']
    o = dst.objects[0]; rk.link(o)
    o.location = Vector(K.ue_to_bl(K.SPEC[s]['pivot']))
    o.rotation_euler = (0, 0, 0)
    if s == 'Room_Bed_Laundry': o.location += LAUNDRY_OFF
    if s == 'Room_Bed_Frame':
        d = o.copy(); rk.link(d); d.location = o.location + LAUNDRY_OFF
# context: floor + back wall + front wall stub
fl = rk.box('floor', (6.0, 9.0, 0.02), (2.5, -3.5, -0.01), 'carpet_motel', bevel=0); rk.uv_box(fl)
bw = rk.box('backwall', (0.04, 9.0, 3.0), (5.0, -3.5, 1.5), 'laminate_cream', bevel=0); rk.uv_box(bw)
fw = rk.box('frontwall', (0.04, 9.0, 3.0), (0.12, -3.5, 1.5), 'laminate_cream', bevel=0); rk.uv_box(fw)
fw.visible_camera = False
sc = bpy.context.scene
cam = rk.link(bpy.data.objects.new('cam', bpy.data.cameras.new('cam'))); cam.data.lens = 20
cam.location = (-0.35, -0.6, 2.45)
tgt = Vector((3.1, -3.6, 0.55))
cam.rotation_euler = (tgt - cam.location).to_track_quat('-Z', 'Y').to_euler(); sc.camera = cam
sun = rk.link(bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN'))); sun.data.energy = 3.0; sun.rotation_euler = (math.radians(50), 0, math.radians(-120)); sun.data.angle = math.radians(8)
area = rk.link(bpy.data.objects.new('fill', bpy.data.lights.new('fill', 'AREA'))); area.data.energy = 400; area.data.size = 3
area.location = (1.5, -2.5, 2.9)
w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True
w.node_tree.nodes['Background'].inputs[0].default_value = (.6, .55, .5, 1); w.node_tree.nodes['Background'].inputs[1].default_value = 0.6
sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 32; sc.cycles.use_denoising = True
sc.render.resolution_x, sc.render.resolution_y = 1280, 720; sc.view_settings.view_transform = 'AgX'
sc.render.filepath = f'{K.ROOT}/renders/room_props_group.png'
bpy.ops.wm.save_as_mainfile(filepath='/home/claude/art/scripts/props_room/group_scene.blend')
bpy.ops.render.render(write_still=True)
