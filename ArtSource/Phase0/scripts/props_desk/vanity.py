import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy, bmesh; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector, Matrix
SLOT='Room_Vanity'
CT = .50                 # counter top, UE Z 95.0 exact
GX = .22                 # mirror glass face, UE X 486.0 (glass is its own slot)
GY, GZ0, GZ1 = .54, .645, 1.735   # glass area
W = 'wood_walnut'
def place(part, faces, M):
    part.transform(faces, M)
# ---------------- cabinet
cb = pk.Part('cabinet')
cb.box((-.22, -.565, -.45), (.29, .565, -.355), 'rubber_dark')
cb.set_grain(cb.box((-.28, -.58, -.36), (.29, .58, .42), W), 'y')
cbo = cb.build(bevel=.008, segs=3)
cc = pk.Part('ccut'); cc.prism(pk.circle(1.0, 48), .20, .60, 'ceramic_white')
cc.transform(list(cc.bm.faces), Matrix.Translation((-.07, 0, 0)) @ Matrix.Diagonal((.155, .22, 1, 1)))
pk.boolean(cbo, cc.build(smooth=False, weighted=False))
dr = pk.Part('doors')
for s in (-1, 1):
    y0, y1 = sorted((s*.004, s*.572))
    dr.box((-.298, y0, -.345), (-.278, y1, .405), 'laminate_cream')
    dr.box((-.306, y0+.055, -.29), (-.296, y1-.055, .35), 'laminate_cream')     # raised centre panel
dro = dr.build(bevel=.006, segs=3)
pu = pk.Part('pulls')
for s in (-1, 1):
    y = s*.045
    pu.tube([(-.298, y, .13), (-.318, y, .14), (-.322, y, .17), (-.322, y, .25), (-.318, y, .28), (-.298, y, .29)], .0062, 'metal_brass', segs=10)
puo = pu.build(weighted=False)
# ---------------- counter with undermount basin opening
BX, BA, BB = -.07, .155, .22          # basin centre x, semi-axes x/y
ct = pk.Part('counter')
ct.box((-.37, -.61, .42), (.31, .61, CT), 'laminate_teal')
cto = ct.build(bevel=.008, segs=3)
hc = pk.Part('hole')
hc.prism(pk.circle(1, 48), .30, .60, 'ceramic_white')
hc.transform(list(hc.bm.faces), Matrix.Translation((BX, 0, 0)) @ Matrix.Diagonal((BA, BB, 1, 1)))
hco = hc.build(smooth=False, weighted=False)
pk.boolean(cto, hco)
eb = pk.Part('edgeband')
eb.box((-.3765, -.6165, .424), (-.3695, .6165, .497), 'metal_chrome')
for s in (-1, 1):
    y0, y1 = sorted((s*.6095, s*.6165)); eb.box((-.3765, y0, .424), (.31, y1, .497), 'metal_chrome')
ebo = eb.build(bevel=.0015, segs=2)
# basin bowl (ceramic): rim tucked under the counter, inner wall continues the cut
bw = pk.Part('basin')
prof = [(0, .26)]
for i in range(1, 9):
    t = math.radians(90*i/8); prof.append((1.12*math.sin(t), .42 - .16*math.cos(t)))
prof += [(1.12, .42), (1.0, .42)]
for i in range(8, -1, -1):
    t = math.radians(90*i/8); prof.append((1.0*math.sin(t), .42 - .135*math.cos(t)))
prof[-1] = (0, .285)
fs = bw.lathe(prof, 'ceramic_white', segs=40, cap_bottom=False, cap_top=False)
bw.transform(fs, Matrix.Translation((BX, 0, 0)) @ Matrix.Diagonal((BA, BB, 1, 1)))
for f in fs: f[bw.lock] = 0   # review P3-15: lathe UVs were in unit-circle space (33x density); box-project at 1 UV/m
# chrome drain + dark centre
fs = bw.lathe([(0, .2855), (.024, .2855), (.024, .288), (.018, .2895), (0, .2895)], 'metal_chrome', segs=20, center=(BX, 0, 0))
fs = bw.lathe([(0, .2898), (.012, .2898), (0, .2899)], 'plastic_black', segs=12, center=(BX, 0, 0))
bwo = bw.build(weighted=False)
# backsplash
bs = pk.Part('splash')
bs.box((.255, -.605, CT - .002), (.31, .605, .605), 'laminate_teal')
bso = bs.build(bevel=.006, segs=3)
# ---------------- faucet: centerset deck plate, gooseneck spout, two cross handles with H/C caps
fc = pk.Part('faucet')
fc.prism(pk.rrect(.06, .21, .025, 5, .19, 0), CT, CT + .014, 'metal_chrome')
fc.lathe([(0, CT+.01), (.017, CT+.01), (.015, CT+.03), (.0105, CT+.04), (.0105, CT+.05), (0, CT+.05)], 'metal_chrome', segs=20, center=(.19, 0, 0))
sp = [(.19, 0, CT+.04)]
for i in range(1, 13):
    a = math.radians(180*i/12)
    sp.append((.19 - .045*(1 - math.cos(a)), 0, CT+.075 + .045*math.sin(a) - .035*(1 if i == 0 else 0)))
sp.insert(1, (.19, 0, CT+.075))
sp.append((.10, 0, CT+.055))
fc.tube(sp, .0105, 'metal_chrome', segs=14)
fc.lathe([(.0, CT+.048), (.0125, CT+.048), (.0125, CT+.06), (0, CT+.06)], 'metal_chrome', segs=14, center=(.10, 0, 0))
for s in (-1, 1):
    y = s*.078
    fc.lathe([(0, CT+.01), (.02, CT+.01), (.016, CT+.024), (.009, CT+.03), (.009, CT+.042), (0, CT+.042)], 'metal_chrome', segs=16, center=(.19, y, 0))
    for a in (45, 135):
        d = Vector((math.cos(math.radians(a)), math.sin(math.radians(a)), 0))*.026
        c = Vector((.19, y, CT+.038))
        fc.tube([c - d, c + d], .0055, 'metal_chrome', segs=10)
        for e in (c - d, c + d):
            fc.sphere(e, (.0075, .0075, .0075), 'metal_chrome', segs=10, rings=6)
    fc.lathe([(0, CT+.042), (.009, CT+.042), (.0085, CT+.047), (0, CT+.0485)], 'ceramic_white', segs=14, center=(.19, y, 0))
fco = fc.build(bevel=.0015, segs=2, angle=50, weighted=False)
# ---------------- mirror frame (walnut) around the exact glass area
fr = pk.Part('frame')
fr.set_grain(fr.box((GX - .015, -.60, .605), (.31, .60, 1.80), W), 'y')
fro = fr.build(bevel=.008, segs=3, angle=30)
fcut = pk.Part('fcut'); fcut.box((GX - .05, -GY, GZ0), (.30, GY, GZ1), W); fco2 = fcut.build(smooth=False, weighted=False)
pk.boolean(fro, fco2)
bk = pk.Part('backer'); bk.box((GX + .02, -GY - .005, GZ0 - .005), (.305, GY + .005, GZ1 + .005), 'metal_black'); bko = bk.build(smooth=False, weighted=False)
# ---------------- chrome light bar with four frosted globes (above the glass)
lb = pk.Part('lightbar')
lb.box((.152, -.46, 1.748), (GX - .015, .46, 1.796), 'metal_chrome')
for y in (-.33, -.11, .11, .33):
    fs = lb.lathe([(0, 0), (.014, 0), (.014, .012), (.011, .018), (.011, .032), (0, .032)], 'metal_chrome', segs=14)
    lb.transform(fs, Matrix.Translation((.153, y, 1.772)) @ Matrix.Rotation(math.radians(-90), 4, 'Y'))
lbo = lb.build(bevel=.003, segs=2, angle=50)
gl = pk.Part('globes')
for y in (-.33, -.11, .11, .33):
    gl.sphere((.088, y, 1.772), (.035, .035, .035), 'bulb_frosted', segs=20, rings=10)   # review P2-9: own Glow slot
glo = gl.build(weighted=False)
o = pk.finalize([cbo, dro, puo, cto, ebo, bwo, bso, fco, fro, bko, lbo, glo], 'SM_'+SLOT)
pk.ship(o, SLOT)
