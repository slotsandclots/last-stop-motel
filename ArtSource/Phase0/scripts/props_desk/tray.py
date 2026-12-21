import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy, bmesh; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector, Matrix
SLOT='Room_Tray'
ZB, ZT = -.025, .080
M = 'plastic_teal'
t = pk.Part('tray')
def ring(w, h, r, z): return [(a, b, z) for a, b in pk.rrect(w, h, r, 6)]
pk.loft(t, [ring(1.415, .485, .055, ZB), ring(1.43, .50, .06, ZB + .012), ring(1.455, .525, .07, ZT)], M, cap0=True, cap1=False)
to = t.build(solidify=.011, bevel=.003, segs=2, angle=35)
# handle slots through both end walls
cut = pk.Part('cut')
for s in (-1, 1):
    fs = cut.prism(pk.rrect(.16, .034, .016, 4), 0, 1, M, axis='X')
    cut.transform(fs, Matrix.Translation((s*.69 - .05, 0, .047)) @ Matrix.Diagonal((.10, 1, 1, 1)))
co = cut.build(smooth=False, weighted=False)
b = to.modifiers.new('bool', 'BOOLEAN'); b.object = co; b.solver = 'EXACT'; co.hide_render = co.hide_viewport = True
bpy.context.view_layer.objects.active = to
bpy.ops.object.modifier_move_to_index(modifier='bool', index=1)
# rolled rim lip
rl = pk.Part('rim')
rl.tube([(a, b, ZT) for a, b in pk.rrect(1.455 + .004, .525 + .004, .072, 6)], .0085, M, segs=10, closed=True)
rlo = rl.build(weighted=False)
# moulded floor ribs
fr = pk.Part('ribs')
for y in (-.15, -.05, .05, .15):
    fr.box((-.60, y - .008, ZB + .008), (.60, y + .008, ZB + .017), M)
fro = fr.build(bevel=.003, segs=2)
o = pk.finalize([to, rlo, fro], 'SM_'+SLOT)
pk.ship(o, SLOT)
