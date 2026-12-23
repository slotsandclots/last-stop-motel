import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector, Matrix
SLOT='Lobby_Desk_Computer'
ZC = -.315             # counter surface (UE Z 107.5)
XS = .055              # screen plane (UE X 236.5), faces +X
# ---- bezel shell (front block) with screen opening
bz = pk.Part('bezel')
bz.prism(pk.rrect(.77, .52, .035, 4, 0, -.0125), .012, .066, 'plastic_beige', axis='X')
bzo = bz.build(bevel=.006, segs=3, angle=35)
cut = pk.Part('cut')
def rect(x, hw, hh): return [(x, -hw, -hh), (x, hw, -hh), (x, hw, hh), (x, -hw, hh)]
pk.loft(cut, [rect(XS-.012, .35, .21), rect(XS, .35, .21), rect(.0665, .362, .222), rect(.09, .38, .24)], 'plastic_beige')
co = cut.build(smooth=False, weighted=False)
pk.boolean(bzo, co)
# ---- CRT rear hump (lofted, tapers back)
hp = pk.Part('hump')
def rl(x, w, h, r, zc): return [(x, a, b) for a, b in pk.rrect(w, h, r, 3, 0, zc)]
pk.loft(hp, [rl(.016, .70, .46, .04, -.012), rl(-.03, .675, .44, .06, -.008), rl(-.062, .60, .395, .08, -.004), rl(-.088, .50, .335, .09, .0), rl(-.106, .38, .26, .08, .004)], 'plastic_beige')
hpo = hp.build(bevel=.008, segs=3, angle=50)
# ---- screen: flat 70 x 42 at X .055, 0-1 UVs (viewer looks -X: U -> +Y, V -> +Z)
sc = pk.Part('screen')
fs = sc.box((XS-.01, -.35, -.21), (XS, .35, .21), 'screen_dark')
front = [f for f in fs if f.normal.x > .5] if False else None
sc.bm.normal_update()
front = [f for f in sc.bm.faces if f.normal.x > .5]
sc.uv_planar(front, (XS, -.35, -.21), (0,1,0), (0,0,1), .70, .42)
sco = sc.build(smooth=False, weighted=False)
# ---- details: power button + amber LED on bottom bezel, vent slots on the hump
dt = pk.Part('details')
dt.box((.062, .275, -.258), (.071, .315, -.238), 'plastic_black')
dt.lathe([(0,.0), (.0042,.0), (.0042,.006), (.0,.0065)], 'plastic_gold', segs=12, center=(0,0,0))
dt.transform(dt.bm.faces[:] if False else [f for f in dt.bm.faces if f.material_index == dt.m('plastic_gold')],
             Matrix.Translation((.064, .25, -.248)) @ Matrix.Rotation(math.radians(90), 4, 'Y'))
# vents: dark slots following the top slope of the hump
for i in range(8):
    y = -.14 + i*.04
    x0, x1 = -.058, -.032
    z0, z1 = .1955, .2125
    sl = math.atan2(z1 - z0, x1 - x0)
    f6 = dt.box((0, -.0075, -.002), (math.hypot(x1-x0, z1-z0), .0075, .002), 'plastic_black')
    dt.transform(f6, Matrix.Translation((x0, y, z0)) @ Matrix.Rotation(-sl, 4, 'Y'))
dto = dt.build(bevel=.0015, segs=2, angle=35)
# ---- tilt/swivel stand
st = pk.Part('stand')
st.prism(pk.rrect(.26, .30, .06, 5, .02, 0), ZC, ZC+.018, 'plastic_beige')
st.lathe([(0, ZC+.017), (.085, ZC+.017), (.085, ZC+.026), (0, ZC+.026)], 'plastic_beige', segs=32, center=(.0, 0, 0))
st.box((-.06, -.075, ZC+.024), (.045, .075, -.262), 'plastic_beige')
sto = st.build(bevel=.005, segs=3, angle=35)
o = pk.finalize([bzo, hpo, sco, dto, sto], 'SM_'+SLOT)
pk.ship(o, SLOT)
# extra check view from the staff side (+X)
cam = bpy.data.objects['_cam']; cam.location = (1.1, .75, .35)
cam.rotation_euler = (Vector((0,0,-.03)) - cam.location).to_track_quat('-Z','Y').to_euler()
bpy.context.scene.render.filepath = '/tmp/computer_front.png'; bpy.ops.render.render(write_still=True)
