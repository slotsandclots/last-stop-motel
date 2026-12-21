import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector, Matrix
SLOT='Room_TowelShelf'
# pivot UE (340,11,136). Wall at Blender y=+.045; shelves stick out toward -Y. Shelf tops exact: UE Z 91,150,194
TOPS = (-.45, .14, .58)
W, O = 'wood_walnut', 'wood_oak'
YW, YF = .045, -.392         # wall face, shelf front
s = pk.Part('wood')
# back board (cream laminate in a walnut frame look)
s.box((-.655, .022, -.555), (.655, YW, .555), 'laminate_cream')
# side uprights with rounded top/front corner (profile prism along X)
side = pk.round_poly([(YW, -.555), (YW, .58), (YF + .02, .58), (YF + .02, -.40), (YF + .10, -.555)][::-1], .018, 3)
side = [(y, z) for y, z in side]
for x0 in (-.695, .665):
    fs = s.prism([(-y, z) for y, z in side], 0, 1, W, axis='X')
    s.transform(fs, Matrix.Translation((x0, 0, 0)) @ Matrix.Diagonal((.03, -1, 1, 1)))
    s.set_grain(fs, 'z')
# shelves: 3.5 cm slab + 6 cm front apron, top flush with the exact heights
for zt in TOPS:
    s.set_grain(s.box((-.668, YF + .02, zt - .035), (.668, YW - .002, zt), O), 'x')
    s.set_grain(s.box((-.668, YF, zt - .06), (.668, YF + .028, zt), O), 'x')
so = s.build(bevel=.008, segs=3)
# chrome hanging rail under the bottom shelf + brackets
r = pk.Part('rail')
r.tube([(-.64, YF + .04, -.535), (.64, YF + .04, -.535)], .012, 'metal_chrome', segs=14)
for x in (-.64, .64):
    r.lathe([(0, 0), (.018, 0), (.018, .006), (.009, .012), (.009, .03), (0, .03)], 'metal_chrome', segs=14)
for i, x in enumerate((-.665, .665)):
    pass
import bmesh
vs = list(r.bm.verts); n_t = 14*2  # tube rings
cap = [v for v in vs[n_t + 2*0:]]
# rotate the two lathe rosettes to face +-X, sitting against the uprights
L = len(vs) - n_t; per = L // 2
for k, x in enumerate((-.665, .665)):
    M = Matrix.Translation((x, YF + .04, -.535)) @ Matrix.Rotation(math.radians(90 if x < 0 else -90), 4, 'Y')
    for v in vs[n_t + k*per: n_t + (k+1)*per]:
        v.co = M @ v.co
ro = r.build(weighted=False)
o = pk.finalize([so, ro], 'SM_'+SLOT)
pk.ship(o, SLOT)
zs = sorted({round(v.co.z, 4) for v in o.data.vertices})
for zt in TOPS: print('shelf top', zt, 'max z near:', max(z for z in zs if z <= zt + 1e-4))
