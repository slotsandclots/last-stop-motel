import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy, bmesh; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector, Matrix
SLOT='Room_SoapPair'
Z0 = -.21     # shelf surface UE 91 (review P2-10: dropped 1 cm, was floating 1.1 cm)
def bottle(xc, body_mat, nozzle_dir):
    b = pk.Part('body')
    R = .079
    prof = [(0, Z0), (R - .012, Z0), (R - .003, Z0 + .003), (R, Z0 + .012), (R, Z0 + .205), (R - .004, Z0 + .228),
            (R - .018, Z0 + .248), (R - .04, Z0 + .262), (.03, Z0 + .268), (.024, Z0 + .272), (.024, Z0 + .285), (0, Z0 + .285)]
    b.lathe(prof, body_mat, segs=28, center=(xc, 0, 0))
    bo = b.build(weighted=False)
    # paper label band, slightly proud, front half wrap
    lb = pk.Part('label')
    prof2 = [(R + .0012, Z0 + .06), (R + .0012, Z0 + .165)]
    lb.lathe([(R - .002, Z0 + .059), (R + .0014, Z0 + .06), (R + .0014, Z0 + .165), (R - .002, Z0 + .166)], 'paper_white', segs=32, center=(xc, 0, 0), cap_bottom=False, cap_top=False)
    # gold/teal stripe on the label
    lbo = lb.build(weighted=False)
    st = pk.Part('stripe')
    st.lathe([(R + .0014, Z0 + .128), (R + .0022, Z0 + .129), (R + .0022, Z0 + .142), (R + .0014, Z0 + .143)], 'plastic_teal' if body_mat == 'plastic_gold' else 'plastic_gold', segs=32, center=(xc, 0, 0), cap_bottom=False, cap_top=False)
    sto = st.build(weighted=False)
    # pump: ribbed collar, chrome stem, black head with nozzle toward the room (-Y)
    pm = pk.Part('pump')
    pm.lathe([(0, Z0 + .27), (.031, Z0 + .27), (.032, Z0 + .274), (.032, Z0 + .29), (.029, Z0 + .296), (.012, Z0 + .298), (0, Z0 + .298)], 'plastic_black', segs=24, center=(xc, 0, 0))
    rb = pk.Part('ribs')
    for i in range(16):
        a = math.tau*i/16
        f6 = rb.box((-.0016, -.0016, Z0 + .275), (.0016, .0016, Z0 + .289), 'plastic_black')
        rb.transform(f6, Matrix.Translation((xc + .0318*math.cos(a), .0318*math.sin(a), 0)) @ Matrix.Rotation(a, 4, 'Z'))
    rbo = rb.build(smooth=False, weighted=False)
    pm.lathe([(0, Z0 + .297), (.0075, Z0 + .297), (.0075, Z0 + .328), (0, Z0 + .328)], 'metal_chrome', segs=14, center=(xc, 0, 0))
    hz = Z0 + .326
    head = pk.round_poly([(-.022, -.018), (.022, -.018), (.022, .022), (-.022, .022)], .008, 3)
    fs = pm.prism(head, hz, hz + .026, 'plastic_black')
    pm.transform(fs, Matrix.Translation((xc, 0, 0)))
    # nozzle
    pn = pk.Part('nozzle')
    pn.tube([(xc, -.012, hz + .019), (xc, -.045, hz + .019), (xc, -.062, hz + .015), (xc, -.068, hz + .008)], .0058, 'plastic_black', segs=10)
    pmo = pm.build(bevel=.002, segs=2, angle=40)
    pno = pn.build(weighted=False)
    return [bo, lbo, sto, pmo, rbo, pno]
objs = bottle(-.11, 'plastic_teal', -1) + bottle(.11, 'plastic_gold', -1)
o = pk.finalize(objs, 'SM_'+SLOT)
pk.ship(o, SLOT)
