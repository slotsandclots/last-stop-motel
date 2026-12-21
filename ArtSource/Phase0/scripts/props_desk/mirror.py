import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
SLOT='Room_Vanity_Mirror'
# pivot UE (488,68,164); glass face = plane UE X 486.0 -> local x -0.02, facing -X; area Y 14..122, Z 109.5..218.5
g = pk.Part('glass')
fs = g.box((-.02, -.54, -.545), (.006, .54, .545), 'mirror')
g.bm.normal_update()
g.uv_planar([f for f in fs if f.normal.x < -.5], (-.02, .54, -.545), (0, -1, 0), (0, 0, 1), 1.08, 1.09)
o = g.build(bevel=.002, segs=2)
o = pk.finalize([o], 'SM_'+SLOT)
pk.ship(o, SLOT, preview=False)
# review P3-14: the preview used to reflect a uniform grey world (blank frame). Give the glass something to show:
# a preview-only checker room behind the camera (not exported).
def _checker_plane(name, loc, rot, size):
    bpy.ops.mesh.primitive_plane_add(size=size, location=loc, rotation=rot)
    pl = bpy.context.active_object; pl.name = name
    m = bpy.data.materials.new('preview_checker'); m.use_nodes = True; nt = m.node_tree
    ck = nt.nodes.new('ShaderNodeTexChecker'); ck.inputs['Scale'].default_value = size * 2.5
    ck.inputs['Color1'].default_value = K.srgb('1F6E73'); ck.inputs['Color2'].default_value = K.srgb('FFEECE')
    nt.links.new(ck.outputs['Color'], nt.nodes['Principled BSDF'].inputs['Base Color']); pl.data.materials.append(m)
    return pl
_checker_plane('pv_floor', (-1.5, 1.0, -.75), (0, 0, 0), 6)
_checker_plane('pv_wall', (-3.2, 1.0, .5), (0, math.radians(90), 0), 6)
_checker_plane('pv_side', (-1.5, 3.0, .5), (math.radians(90), 0, 0), 6)
import math
K.preview(SLOT, [o], res=(480, 360), samples=24)
import bmesh
xs = sorted({round(v.co.x, 5) for v in o.data.vertices})
front = [p for p in o.data.polygons if p.normal.x < -.99]
print('front face x', {round(o.data.vertices[i].co.x, 6) for p in front for i in p.vertices}, 'area', sum(p.area for p in front))
