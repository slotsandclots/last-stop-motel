"""Material sheet render: one swatch per library material, built with artkit.mat().
Run: /home/claude/bvenv/bin/python -I material_sheet.py  -> phase0/renders/material_sheet.png
Tiling materials: rounded 45 cm cubes with world-scale box UVs (1 UV = 1 m). Mirror/glass/screen: spheres.
Unique textures: cards/cylinder with 0-1 UVs at the real aspect they were authored for."""
import sys, math
sys.path.insert(0, '/home/claude/art/scripts')
import bpy, bmesh
import artkit as K

TILING = ['wood_walnut', 'wood_oak', 'laminate_cream', 'laminate_teal', 'fabric_bedspread', 'linen_white', 'linen_used',
          'towel_white', 'towel_teal', 'carpet_motel', 'plastic_beige',
          'plastic_black', 'plastic_teal', 'plastic_red', 'plastic_gold', 'ceramic_white', 'paint_door_teal',
          'stucco_terracotta', 'paper_white', 'cardboard', 'lampshade_fabric', 'rubber_dark', 'vinyl_red']
SPHERES = ['metal_chrome', 'metal_brass', 'metal_black', 'mirror', 'glass', 'screen_dark', 'bulb_frosted']
UNIQUE = ['print_desert', 'clipboard_sheet', 'ledger_page', 'keytag_101', 'soda_label', 'takeout_print', 'plaque_front_desk', 'screen_tv']
ORDER = TILING + SPHERES + UNIQUE
COLS, SP = 10, .72
TILT = math.radians(18)

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene


def link(o):
    sc.collection.objects.link(o); return o


def mesh_obj(name, verts, faces, uvs=None, mat=None):
    me = bpy.data.meshes.new(name); me.from_pydata(verts, [], faces); me.update()
    if uvs is not None:
        uvl = me.uv_layers.new(name='UVMap')
        for poly in me.polygons:
            for li, vi in zip(poly.loop_indices, poly.vertices):
                uvl.data[li].uv = uvs[poly.index][list(poly.vertices).index(vi)]
    o = link(bpy.data.objects.new(name, me))
    if mat: me.materials.append(mat)
    for p in me.polygons: p.use_smooth = True
    return o


def rounded_cube(name, loc, s, mat):
    h = s / 2
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=s)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    uvl = me.uv_layers.new(name='UVMap')
    for p in me.polygons:  # world-scale box projection: 1 UV unit = 1 m
        n = p.normal; ax = max(range(3), key=lambda i: abs(n[i]))
        a, b = [(1, 2), (0, 2), (0, 1)][ax]
        for li in p.loop_indices:
            co = me.vertices[me.loops[li].vertex_index].co
            uvl.data[li].uv = (co[a] + h + .2, co[b] + h + .2)
    o = link(bpy.data.objects.new(name, me)); me.materials.append(mat)
    o.location = loc; o.rotation_euler = (0, 0, math.radians(-35))
    bv = o.modifiers.new('bevel', 'BEVEL'); bv.width = .035; bv.segments = 4; bv.harden_normals = False
    for p in me.polygons: p.use_smooth = True
    return o


def card(name, loc, w, h, mat, quad=None):
    """Vertical card facing the camera (-Y), tilted back. quad: optional 4 (x, z, u, v) points."""
    pts = quad or [(-w / 2, -h / 2, 0, 0), (w / 2, -h / 2, 1, 0), (w / 2, h / 2, 1, 1), (-w / 2, h / 2, 0, 1)]
    o = mesh_obj(name, [(x, 0, z) for x, z, _, _ in pts], [(0, 1, 2, 3)], [[(uu, vv) for _, _, uu, vv in pts]], mat)
    o.location = loc; o.rotation_euler = (-TILT, 0, 0)
    sol = o.modifiers.new('thick', 'SOLIDIFY'); sol.thickness = .008; sol.offset = 1
    return o


def can(name, loc, r, h, mat, seg=64):
    verts, faces, uvs = [], [], []
    for i in range(seg + 1):
        a = 2 * math.pi * i / seg - math.pi  # u=0.25 faces the camera (-Y)
        verts += [(r * math.cos(a), r * math.sin(a), 0), (r * math.cos(a), r * math.sin(a), h)]
    for i in range(seg):
        faces.append((2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1))
        u0, u1 = i / seg, (i + 1) / seg
        uvs.append([(u0, 0), (u1, 0), (u1, 1), (u0, 1)])
    o = mesh_obj(name, verts, faces, uvs, mat)
    top = mesh_obj(name + '_top', [(r * math.cos(2 * math.pi * i / seg), r * math.sin(2 * math.pi * i / seg), h) for i in range(seg)],
                   [tuple(range(seg))], None, K.mat('metal_chrome'))
    top.parent = o
    o.location = loc; o.rotation_euler = (-TILT * .5, 0, 0)
    return o


def label(text, loc):
    cu = bpy.data.curves.new('lbl', 'FONT'); cu.body = text; cu.size = .055; cu.align_x = 'CENTER'
    o = link(bpy.data.objects.new('lbl_' + text, cu)); o.location = loc; o.rotation_euler = (math.radians(90) - TILT, 0, 0)
    m = bpy.data.materials.get('lbl') or bpy.data.materials.new('lbl'); m.use_nodes = True
    nt = m.node_tree; nt.nodes.clear(); e = nt.nodes.new('ShaderNodeEmission'); e.inputs[0].default_value = (.9, .9, .88, 1)
    out = nt.nodes.new('ShaderNodeOutputMaterial'); nt.links.new(e.outputs[0], out.inputs[0]); cu.materials.append(m)


rows = (len(ORDER) + COLS - 1) // COLS
for i, n in enumerate(ORDER):
    c, r = i % COLS, i // COLS
    x = (c - (COLS - 1) / 2) * SP; z = ((rows - 1) / 2 - r) * SP * 1.22 + .06
    m = K.mat(n)
    if n in TILING:
        rounded_cube(n, (x, 0, z), .42, m)
    elif n in SPHERES:
        bpy.ops.mesh.primitive_uv_sphere_add(radius=.24, location=(x, 0, z), segments=48, ring_count=24)
        o = bpy.context.active_object; o.data.materials.append(m); bpy.ops.object.shade_smooth()
    elif n == 'print_desert':
        card(n, (x, -.1, z), .62, .62 / 1.563, m)
    elif n == 'clipboard_sheet':
        card(n, (x, -.1, z), .34, .34 / .773, m)
    elif n == 'ledger_page':
        card(n, (x, -.1, z), .62, .62 / 1.75, m)
    elif n == 'keytag_101':
        s = .26
        card(n, (x, -.1, z), 0, 0, m, quad=[(0, -s, .5, 0), (s, 0, 1, .5), (0, s, .5, 1), (-s, 0, 0, .5)])
    elif n == 'soda_label':
        can(n, (x, 0, z - .2), .095, 2 * math.pi * .095 / 2, m)
    elif n == 'takeout_print':
        card(n, (x, -.1, z), .44, .44, m)
    elif n == 'screen_tv':
        card(n, (x, -.1, z), .62, .62 / 1.89, m)
    elif n == 'plaque_front_desk':
        card(n, (x, -.1, z), .63, .21, m)
    label(n, (x, -.3, z - .36))

# backdrop, lights, camera
bd = bpy.data.materials.new('backdrop'); bd.use_nodes = True
bd.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (.06, .06, .065, 1)
bd.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = .9
bpy.ops.mesh.primitive_plane_add(size=30, location=(0, 1.2, 0), rotation=(math.radians(90), 0, 0))
bpy.context.active_object.data.materials.append(bd)

w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True
nt = w.node_tree; bg = nt.nodes['Background']
sky = nt.nodes.new('ShaderNodeTexGradient'); tc = nt.nodes.new('ShaderNodeTexCoord'); mp = nt.nodes.new('ShaderNodeMapping')
mp.inputs['Rotation'].default_value = (0, math.radians(-90), 0)
ramp = nt.nodes.new('ShaderNodeValToRGB')
ramp.color_ramp.elements[0].position = .45; ramp.color_ramp.elements[0].color = (.35, .28, .22, 1)
ramp.color_ramp.elements[1].position = .55; ramp.color_ramp.elements[1].color = (.75, .82, .9, 1)
nt.links.new(tc.outputs['Generated'], mp.inputs['Vector']); nt.links.new(mp.outputs[0], sky.inputs[0])
nt.links.new(sky.outputs['Fac'], ramp.inputs[0]); nt.links.new(ramp.outputs[0], bg.inputs[0])
bg.inputs[1].default_value = .6

key = link(bpy.data.objects.new('key', bpy.data.lights.new('key', 'AREA')))
key.data.energy = 650; key.data.size = 4; key.location = (-3, -5, 4); key.data.color = (1, .95, .88)
key.rotation_euler = (math.radians(55), 0, math.radians(-30))
fill = link(bpy.data.objects.new('fill', bpy.data.lights.new('fill', 'AREA')))
fill.data.energy = 220; fill.data.size = 5; fill.location = (4, -4, 1); fill.data.color = (.85, .92, 1)
fill.rotation_euler = (math.radians(75), 0, math.radians(45))

cam = link(bpy.data.objects.new('cam', bpy.data.cameras.new('cam')))
cam.data.type = 'ORTHO'; cam.data.ortho_scale = COLS * SP + .1
cam.rotation_euler = (math.radians(90) - TILT, 0, 0)
cam.location = (0, -10 * math.cos(TILT), 10 * math.sin(TILT) - .05)
sc.camera = cam

sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 28
sc.cycles.use_denoising = True
sc.render.threads_mode = 'FIXED'; sc.render.threads = 2
sc.render.resolution_x, sc.render.resolution_y = 1600, 1000
sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'None'
sc.render.filepath = '/home/claude/art/phase0/renders/material_sheet.png'
bpy.ops.render.render(write_still=True)
print('done')
