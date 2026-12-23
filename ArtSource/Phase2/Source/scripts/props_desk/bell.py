import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
SLOT='Lobby_Desk_Bell'
# base: stepped cast-iron plinth
b = pk.Part('base')
b.lathe([(0,-.025),(.0925,-.025),(.0925,-.017),(.086,-.013),(.086,-.008),(.079,-.004),(.0,-.004)], 'metal_black', segs=32)
# brass trim ring on the step
b.tube([(0.0861*math.cos(a*math.tau/32), .0861*math.sin(a*math.tau/32), -.0125) for a in range(32)], .0022, 'metal_brass', segs=5, closed=True)
ob = b.build(bevel=.003, segs=2)
# dome
d = pk.Part('dome')
prof = [(0,-.004),(.0735,-.004),(.0765,-.001),(.0765,.003),(.074,.0065)]
for i in range(1,11):
    t = math.radians(90*i/10)
    prof.append((.0715*math.cos(t)**.8, .0065+.0575*math.sin(t)**1.05))
prof[-1]=(0,.064)
d.lathe(prof, 'metal_brass', segs=32)
# raised band near the lip
d.tube([(0.0732*math.cos(a*math.tau/32), .0732*math.sin(a*math.tau/32), .011) for a in range(32)], .0018, 'metal_brass', segs=5, closed=True)
od = d.build(weighted=False)
# plunger: collar, stem, knob
p = pk.Part('plunger')
p.lathe([(0,.058),(.013,.058),(.013,.064),(.0095,.068),(.0055,.068),(.0055,.086),(.0,.086)], 'metal_brass', segs=20)
p.sphere((0,0,.0905), (.0165,.0165,.0095), 'metal_brass', segs=20, rings=8)
op = p.build(bevel=.0015, segs=2, angle=50)
o = pk.finalize([ob, od, op], 'SM_'+SLOT)
pk.ship(o, SLOT)
