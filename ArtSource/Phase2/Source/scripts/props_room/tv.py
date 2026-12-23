"""Room_TV, review pass (P1-1 bracket + P2-6 period style).
A chunky 70s/80s-style wall set: beige rounded cabinet, walnut front bezel (4 cm sides/top, deeper chin),
teal accent strip, brass brand plaque, teal knobs, recessed flat glass (screen_tv: dark with a warm reflection).
Layout code owns the fit box (X 19-29): the wall bracket reaches X 14.05, i.e. the 5 cm tolerance limit.
The front wall's inner face is X 10, so 4 cm of air stays behind the wall plate until the fit box moves."""
import sys; sys.path.insert(0, '/home/claude/art/scripts/props_desk'); sys.path.insert(0, '/home/claude/art/scripts')
import bpy; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
sys.path.insert(0, '/home/claude/art/scripts/props_room'); import rk
SLOT = 'Room_TV'
XB = -.0995   # back of the wall plate (UE X 14.05): fit box min X 19 minus 4.95 cm
# local: x -0.05..0.05 (wall side -X, screen faces +X), y +-0.76, z +-0.45
W, H = 1.49, .87
FR = .047     # bezel front face
# ---------------- cabinet shell (beige plastic) + tapered back housing
sh = pk.Part('shell')
sh.prism(pk.rrect(W, H, .07, 6), -.03, .036, 'plastic_beige', axis='X')
sh.prism(pk.rrect(1.02, .56, .06, 5, 0, -.02), -.058, -.025, 'plastic_beige', axis='X')
sho = sh.build(bevel=.012, segs=3, angle=35)
# vents on the back housing
vt = pk.Part('vents')
for k in range(9):
    vt.box((-.061, -.28 + k * .07 - .022, .13), (-.056, -.28 + k * .07 + .022, .15), 'metal_black')
vto = vt.build(bevel=.002, segs=1)
# ---------------- walnut front bezel with the screen opening
OY0, OY1, OZ0, OZ1 = -.705, .705, -.30, .395
bz = pk.Part('bezel')
bz.set_grain(bz.prism(pk.rrect(W - .012, H - .012, .064, 6), .033, FR, 'wood_walnut', axis='X'), 'y')
bzo = bz.build(bevel=.006, segs=3, angle=35)
ct = pk.Part('opening'); ct.prism(pk.rrect(OY1 - OY0, OZ1 - OZ0, .045, 6, 0, (OZ0 + OZ1) / 2), .02, .06, 'wood_walnut', axis='X')
pk.boolean(bzo, ct.build(smooth=False, weighted=False))
tri = bzo.modifiers.new('tri', 'TRIANGULATE'); tri.min_vertices = 5
# ---------------- glass, recessed 7 mm, flat (keeps the fit box and reads as a period tube face)
gl = pk.Part('glass')
SW, SH = OY1 - OY0 + .02, OZ1 - OZ0 + .02
fs = gl.prism(pk.rrect(SW, SH, .05, 6, 0, (OZ0 + OZ1) / 2), .026, .040, 'screen_tv', axis='X')
gl.bm.normal_update()
gl.uv_planar([f for f in fs if f.normal.x > .5], (.04, -SW / 2, OZ0 - .01), (0, 1, 0), (0, 0, 1), SW, SH)
glo = gl.build(bevel=.004, segs=2, angle=35)
# ---------------- chin details: teal accent strip, speaker grille, brass plaque, knobs
ch = pk.Part('chin')
ch.box((FR - .002, -.68, -.338), (FR + .004, .68, -.324), 'plastic_teal')          # accent strip
ch.box((FR - .002, .28, -.405), (FR + .002, .64, -.352), 'metal_black')          # grille panel
for k in range(5):
    z = -.398 + k * .0105
    ch.box((FR + .001, .285, z), (FR + .0045, .635, z + .005), 'plastic_beige')  # grille slats
ch.box((FR - .002, -.075, -.398), (FR + .004, .075, -.362), 'metal_brass')       # brand plaque
cho = ch.build(bevel=.0018, segs=2, angle=35)
kn = pk.Part('knobs')
for y in (-.60, -.50):
    fs = kn.lathe([(0, 0), (.019, 0), (.02, .004), (.018, .016), (.014, .019), (0, .019)], 'plastic_teal', segs=20)
    kn.transform(fs, pk.Matrix.Translation((FR, y, -.378)) @ pk.Matrix.Rotation(math.radians(90), 4, 'Y'))
    kn.box((FR + .017, y - .003, -.392), (FR + .021, y + .003, -.364), 'metal_chrome')  # pointer
kno = kn.build(weighted=False)
led = pk.Part('led'); led.lathe([(0, 0), (.004, 0), (.004, .003), (0, .0035)], 'plastic_red', segs=10)
led.transform(list(led.bm.faces), pk.Matrix.Translation((FR, -.40, -.378)) @ pk.Matrix.Rotation(math.radians(90), 4, 'Y'))
ledo = led.build(weighted=False)
# ---------------- wall bracket: plate on the wall side + two arms into the back housing
br = pk.Part('bracket')
br.prism(pk.rrect(.42, .30, .02, 3, 0, -.02), XB, XB + .008, 'metal_black', axis='X')
for y in (-.13, .13):
    br.box((XB + .006, y - .018, -.15), (-.056, y + .018, .11), 'metal_black')
    for z in (-.12, .08):  # bolt heads on the plate
        fs = br.lathe([(0, 0), (.009, 0), (.009, .004), (.006, .006), (0, .006)], 'metal_chrome', segs=10)
        br.transform(fs, pk.Matrix.Translation((XB + .008, y + .055 * (1 if y > 0 else -1), z)) @ pk.Matrix.Rotation(math.radians(90), 4, 'Y'))
bro = br.build(bevel=.003, segs=2, angle=35)
o = pk.finalize([sho, vto, bzo, glo, cho, kno, ledo, bro], 'SM_' + SLOT)
ok, t = pk.ship(o, SLOT, preview=False)
mn = min((o.matrix_world @ v.co).x for v in o.data.vertices)
print(f'[tv] bracket back UE X {24 + mn * 100:.2f} (front wall inner face X 10), fit_ok={ok}, tris={t}')
o.rotation_euler.z = math.pi
K.preview(SLOT, [o], res=(480, 360), samples=24)
