"""Shared helpers for the Phase 0 art team. Import from Blender (bpy) scripts:
    import sys; sys.path.insert(0, '/home/claude/art/scripts'); import artkit as K
Units: Blender metres. Axis map: Blender (x, y, z) = Unreal (X, -Y, Z) / 100.
"""
import bpy, json, os, math
ROOT = '/home/claude/art/phase0'
TEX = ROOT + '/textures'
SPEC = json.load(open(ROOT + '/spec/fit_boxes.json'))['slots']

# name: (base colour sRGB hex, roughness, metallic). Textures in TEX/<name>_BaseColor.png,
# <name>_Normal.png, <name>_ORM.png (R=AO, G=roughness, B=metallic) replace these when present.
MATERIALS = {
 'wood_walnut': ('6B4130', .55, 0), 'wood_oak': ('B97546', .5, 0), 'laminate_cream': ('F2E6CC', .35, 0),
 'laminate_teal': ('1F6E73', .4, 0), 'fabric_bedspread': ('C8713F', .9, 0), 'linen_white': ('F6EFE2', .85, 0),
 'linen_used': ('CDBF9F', .9, 0), 'towel_white': ('FFF6E6', .95, 0), 'towel_teal': ('7FC1B4', .95, 0),
 'carpet_motel': ('358182', .95, 0), 'metal_chrome': ('D8DCDD', .15, 1), 'metal_brass': ('C9A24A', .3, 1),
 'metal_black': ('2A2D31', .45, 1), 'plastic_beige': ('D8CFB8', .45, 0), 'plastic_black': ('26282B', .4, 0),
 'plastic_teal': ('32575C', .45, 0), 'plastic_red': ('B93F29', .4, 0), 'plastic_gold': ('E8A53C', .4, 0),
 'ceramic_white': ('F4F1EA', .2, 0), 'mirror': ('FFFFFF', .02, 1), 'glass': ('BFD7DA', .05, 0),
 'paint_door_teal': ('1D8283', .5, 0), 'stucco_terracotta': ('CD7342', .85, 0), 'paper_white': ('FBF5E8', .8, 0),
 'cardboard': ('C99A62', .85, 0), 'lampshade_fabric': ('EFE3C8', .9, 0), 'rubber_dark': ('1E2324', .8, 0),
 'vinyl_red': ('A8382A', .45, 0), 'screen_dark': ('1B2930', .2, 0),
 # frosted vanity globes: own slot so the game can drive Glow on them like the lamp shade (review P2-9)
 'bulb_frosted': ('FFF4DE', .35, 0),
 # unique, UV 0-1 textures
 'print_desert': ('F0AE6A', .6, 0), 'clipboard_sheet': ('FFF1CC', .8, 0), 'ledger_page': ('FCEBC9', .8, 0),
 'keytag_101': ('D75A35', .4, 0), 'soda_label': ('BC462C', .3, .6), 'takeout_print': ('F0DFC6', .8, 0),
 'plaque_front_desk': ('165959', .4, 0),
 # Room_TV glass: dark screen with a faint warm reflection gradient baked in (review P2-6)
 'screen_tv': ('202A2D', .12, 0),
}

def srgb(h):
    c = [int(h[i:i+2], 16) / 255 for i in (0, 2, 4)]
    return [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c] + [1]

def mat(name):
    if name in bpy.data.materials: return bpy.data.materials[name]
    hexc, rough, metal = MATERIALS[name]
    m = bpy.data.materials.new(name); m.use_nodes = True
    nt = m.node_tree; p = nt.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = srgb(hexc)
    p.inputs['Roughness'].default_value = rough; p.inputs['Metallic'].default_value = metal
    base = f'{TEX}/{name}_BaseColor.png'
    if os.path.exists(base):
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(base)
        nt.links.new(t.outputs['Color'], p.inputs['Base Color'])
        orm = f'{TEX}/{name}_ORM.png'
        if os.path.exists(orm):
            o = nt.nodes.new('ShaderNodeTexImage'); o.image = bpy.data.images.load(orm); o.image.colorspace_settings.name = 'Non-Color'
            s = nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(o.outputs['Color'], s.inputs[0])
            nt.links.new(s.outputs[1], p.inputs['Roughness']); nt.links.new(s.outputs[2], p.inputs['Metallic'])
        nrm = f'{TEX}/{name}_Normal.png'
        if os.path.exists(nrm):
            n = nt.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(nrm); n.image.colorspace_settings.name = 'Non-Color'
            nm = nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(n.outputs['Color'], nm.inputs['Color'])
            nt.links.new(nm.outputs['Normal'], p.inputs['Normal'])
    if name in ('glass',): p.inputs['Alpha'].default_value = .35
    return m

def ue_to_bl(v):  # Unreal cm -> Blender m
    return (v[0] / 100, -v[1] / 100, v[2] / 100)

def fit_box_local(slot):
    """Union of the slot's placeholder boxes, relative to its pivot, in Blender metres: (min, max)."""
    s = SPEC[slot]; px = s['pivot']; lo = [1e9] * 3; hi = [-1e9] * 3
    for b in s['parts']:
        for i in range(3):
            lo[i] = min(lo[i], b['center'][i] - b['size'][i] / 2 - px[i]); hi[i] = max(hi[i], b['center'][i] + b['size'][i] / 2 - px[i])
    lo_b = (lo[0] / 100, -hi[1] / 100, lo[2] / 100); hi_b = (hi[0] / 100, -lo[1] / 100, hi[2] / 100)
    return lo_b, hi_b

def check_fit(obj, slot, tol=0.05):
    """Prints and returns the overflow (m) of obj's evaluated bounds outside the fit box. tol in metres."""
    import mathutils
    dg = bpy.context.evaluated_depsgraph_get(); ev = obj.evaluated_get(dg)
    pts = [obj.matrix_world @ mathutils.Vector(c) for c in ev.bound_box]
    mn = [min(p[i] for p in pts) for i in range(3)]; mx = [max(p[i] for p in pts) for i in range(3)]
    lo, hi = fit_box_local(slot)
    over = max(max(lo[i] - mn[i], mx[i] - hi[i]) for i in range(3))
    print(f'[fit] {slot}: mesh {["%.3f" % v for v in mn]}..{["%.3f" % v for v in mx]} box {["%.3f" % v for v in lo]}..{["%.3f" % v for v in hi]} overflow {over*100:.1f} cm')
    return over <= tol

def export(objs, slot):
    """Join-free export of objs as SM_<slot>.fbx (+ .blend) into props/<slot>/. Pivot = Blender origin."""
    d = f'{ROOT}/props/{slot}'; os.makedirs(d, exist_ok=True)
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.fbx(filepath=f'{d}/SM_{slot}.fbx', use_selection=True, object_types={'MESH'},
        apply_scale_options='FBX_SCALE_ALL', axis_forward='-Z', axis_up='Y', use_mesh_modifiers=True,
        mesh_smooth_type='FACE', add_leaf_bones=False, path_mode='STRIP', use_tspace=True)
    bpy.ops.wm.save_as_mainfile(filepath=f'{d}/{slot}.blend')

def preview(slot, objs, res=(640, 480), samples=32):
    """Quick three-quarter Cycles render into props/<slot>/preview.png."""
    import mathutils
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = samples
    sc.render.resolution_x, sc.render.resolution_y = res; sc.view_settings.view_transform = 'AgX'
    dg = bpy.context.evaluated_depsgraph_get(); pts = []
    for o in objs:
        ev = o.evaluated_get(dg); pts += [o.matrix_world @ mathutils.Vector(c) for c in ev.bound_box]
    mn = mathutils.Vector([min(p[i] for p in pts) for i in range(3)]); mx = mathutils.Vector([max(p[i] for p in pts) for i in range(3)])
    ctr = (mn + mx) / 2; r = max((mx - mn).length, .05)
    cam = bpy.data.objects.get('_cam') or bpy.data.objects.new('_cam', bpy.data.cameras.new('_cam'))
    if cam.name not in sc.collection.objects: sc.collection.objects.link(cam)
    cam.location = ctr + mathutils.Vector((-1.1, -1.0, .75)) * r * 1.1
    cam.rotation_euler = (ctr - cam.location).to_track_quat('-Z', 'Y').to_euler(); sc.camera = cam
    if not bpy.data.objects.get('_key'):
        k = bpy.data.objects.new('_key', bpy.data.lights.new('_key', 'SUN')); k.data.energy = 3.5; k.rotation_euler = (.9, .2, -.6); sc.collection.objects.link(k)
    w = sc.world or bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True
    w.node_tree.nodes['Background'].inputs[0].default_value = (.55, .5, .45, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .8
    sc.render.filepath = f'{ROOT}/props/{slot}/preview.png'; bpy.ops.render.render(write_still=True)
