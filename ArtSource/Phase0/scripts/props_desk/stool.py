import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy, bmesh; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector, Matrix
SLOT='Lobby_Stool'
F, TOP = -.32, .40           # floor, seat top (UE 0 .. 72)
C = 'metal_chrome'
# ---- seat: chrome band ring + plump red vinyl cushion with piping
st = pk.Part('band')
st.lathe([(0, .300), (.165, .300), (.195, .308), (.2, .316), (.2, .352), (.196, .356), (.0, .356)], C, segs=40)
sto = st.build(bevel=.003, segs=2, angle=35)
cu = pk.Part('cushion')
prof = [(0, .352), (.192, .352)]
for i in range(0, 9):
    a = math.radians(90*i/8)
    prof.append((.166 + .030*math.cos(a), .368 + .026*math.sin(a)))
prof += [(.09, TOP - .0015), (.0, TOP)]
cu.lathe(prof, 'vinyl_red', segs=40)
# piping round the top seam + tufting button
cu.tube([(.193*math.cos(a*math.tau/40), .193*math.sin(a*math.tau/40), .369) for a in range(40)], .0055, 'vinyl_red', segs=8, closed=True)
cuo = cu.build(weighted=False)
# ---- seat pan + post under the seat
pp = pk.Part('post')
pp.lathe([(0, .27), (.07, .27), (.115, .292), (.12, .30), (0, .30)], C, segs=24)
ppo = pp.build(bevel=.002, segs=2, angle=35)
# ---- four splayed tube legs on the axes, foot ring, rubber feet
lg = pk.Part('legs')
R0, R1 = .105, .198
def leg_r(z): return R0 + (R1 - R0)*(.285 - z)/(.285 - (F + .012))
for k in range(4):
    a = k*math.pi/2
    d = Vector((math.cos(a), math.sin(a), 0))
    p0 = d*R0 + Vector((0, 0, .285)); p1 = d*R1 + Vector((0, 0, F + .012))
    lg.tube([p0.lerp(p1, t/6) for t in range(7)], .016, C, segs=12)
ZR = F + .26
lg.tube([(leg_r(ZR)*math.cos(a*math.tau/48), leg_r(ZR)*math.sin(a*math.tau/48), ZR) for a in range(48)], .0125, C, segs=10, closed=True)
lgo = lg.build(weighted=False)
ft = pk.Part('feet')
for k in range(4):
    a = k*math.pi/2
    fs = ft.lathe([(0, F), (.019, F), (.021, F + .006), (.018, F + .03), (0, F + .03)], 'rubber_dark', segs=14)
    ft.transform(fs, Matrix.Translation((R1*math.cos(a), R1*math.sin(a), 0)))
fto = ft.build(bevel=.002, segs=2, angle=35)
o = pk.finalize([sto, cuo, ppo, lgo, fto], 'SM_'+SLOT)
pk.ship(o, SLOT)
