import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy, bmesh; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector, Matrix
SLOT='Lobby_Desk_Keyboard'
ZC = -.010   # counter
# staff stands at +X: space-bar row nearest +X, rows run along Y. Viewer-left (staff looking -X) = -Y
# ---- wedge case: thicker at the back (-X)
cs = pk.Part('case')
prof = [(-.0825, ZC), (.0825, ZC), (.0825, ZC+.012), (-.0825, ZC+.020)]   # (x, z) side profile, CCW in x-z
cs.prism([(x, z) for x, z in prof], -.2275, .2275, 'plastic_beige', axis='Y')
cso = cs.build(bevel=.004, segs=3, angle=30)
# key well recess (cut)
cut = pk.Part('cut'); cut.box((-.071, -.218, ZC+.008), (.074, .218, ZC+.05), 'plastic_black'); co = cut.build(smooth=False, weighted=False)
pk.boolean(cso, co)
# ---- keys
U = .0214          # key pitch (scaled-down period board so it fits 46 cm with numpad)
ky = pk.Part('keys')
def top_z(x): return ZC + .012 + (.020-.012)*(.0825 - x)/.165   # case top surface height at x
def key(x, y, w, mat, d=1.0):
    """key centred at (x,y), width w units along Y, depth d units along X"""
    hw, hd = (w*U - .0032)/2, (d*U - .0032)/2
    zb = ZC + .008 + (.0045)*(.0825-x)/.165   # sits in the well
    h = .0105
    bot = [(x-hd, y-hw), (x+hd, y-hw), (x+hd, y+hw), (x-hd, y+hw)]
    ins = .0022
    topl = [(x-hd+ins, y-hw+ins), (x+hd-ins, y-hw+ins), (x+hd-ins, y+hw-ins), (x-hd+ins, y+hw-ins)]
    vb = [ky.bm.verts.new((a, b, zb)) for a, b in bot]
    vt = [ky.bm.verts.new((a, b, zb+h)) for a, b in topl]
    fs = [ky.bm.faces.new(vt)]
    for i in range(4):
        j = (i+1) % 4; fs.append(ky.bm.faces.new((vb[i], vb[j], vt[j], vt[i])))
    for f in fs: f.material_index = ky.m(mat)
# rows (x from back to front): F-row, number, QWERTY, home, shift, space
rows_x = [-.0575, -.0331, -.0117, .0097, .0311, .0525]
L0 = -.2085          # left edge (viewer-left = -Y)
def row(xc, spec, y0=L0):
    y = y0
    for w, m in spec:
        if m: key(xc, y + w*U/2, w, m)
        y += w*U
A, M = 'laminate_cream', 'plastic_beige'
row(rows_x[0], [(1, M), (1, None)] + [(1, A)]*4 + [(.5, None)] + [(1, A)]*4 + [(.5, None)] + [(1, A)]*4 + [(.5, None)] + [(1, M)]*3)
row(rows_x[1], [(1, A)]*13 + [(2, M)])
row(rows_x[2], [(1.5, M)] + [(1, A)]*12 + [(1.5, M)])
row(rows_x[3], [(1.75, M)] + [(1, A)]*11 + [(2.25, M)])
row(rows_x[4], [(2.25, M)] + [(1, A)]*10 + [(2.75, M)])
row(rows_x[5], [(1.5, M), (1.25, M), (6.5, A), (1.25, M), (1.5, M)] + [(2.5, None)])
# arrow cluster + numpad to the right
NX = L0 + 15.5*U
for i, xr in enumerate(rows_x[1:]):
    row(xr, [(1, A)]*4 if i < 4 else [(2, A), (1, A), (1, M)], NX)
o_keys = ky.build(smooth=False, weighted=False)
# ---- coiled-free short cable out of the back
cb = pk.Part('cable')
cb.tube([(-.0825, .05, ZC+.008), (-.095, .052, ZC+.006), (-.108, .06, ZC+.004), (-.118, .075, ZC+.004)], .0032, 'plastic_beige', segs=8)
# two flip-up feet hint (dark rubber pads under the back edge)
cb.box((-.080, -.20, ZC), (-.068, -.17, ZC+.002), 'rubber_dark'); cb.box((-.080, .17, ZC), (-.068, .20, ZC+.002), 'rubber_dark')
cbo = cb.build(bevel=.0006, segs=1)
o = pk.finalize([cso, o_keys, cbo], 'SM_'+SLOT)
pk.ship(o, SLOT)
