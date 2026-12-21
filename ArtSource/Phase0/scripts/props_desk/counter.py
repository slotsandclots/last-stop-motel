import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy, bmesh; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector, Matrix
SLOT='Lobby_Desk_Counter'
TOP = .575            # UE Z 107.5 exact
F = -.50              # floor
W = 'wood_walnut'; O = 'wood_oak'
# ---------------- counter top: teal laminate slab + chrome edge band
tp = pk.Part('top')
tp.box((-.465, -1.66, .487), (.465, 1.66, TOP), 'laminate_teal')
tpo = tp.build(bevel=.006, segs=3)
bd = pk.Part('band')
for (mn, mx) in [((-.4705, -1.6655, .489), (-.4635, 1.6655, .573)), ((.4635, -1.6655, .489), (.4705, 1.6655, .573)),
                 ((-.4705, -1.6655, .489), (.4705, -1.6585, .573)), ((-.4705, 1.6585, .489), (.4705, 1.6655, .573))]:
    bd.box(mn, mx, 'metal_chrome')
# groove line in the band
for (mn, mx) in [((-.4725, -1.6675, .527), (-.4705, 1.6675, .535)), ((.4705, -1.6675, .527), (.4725, 1.6675, .535)),
                 ((-.4725, -1.6675, .527), (.4725, -1.6655, .535)), ((-.4725, 1.6655, .527), (.4725, 1.6675, .535))]:
    bd.box(mn, mx, 'metal_black')
bdo = bd.build(bevel=.0015, segs=2)
# ---------------- carcass
cc = pk.Part('carcass')
cc.box((-.345, -1.545, F), (.345, 1.545, -.42), 'rubber_dark')                         # recessed cove base
cc.set_grain(cc.box((-.385, -1.58, -.425), (-.36, 1.58, .487), W), 'y')               # guest-side panel
cc.box((-.36, -1.58, -.425), (-.35, 1.58, .487), 'laminate_cream')                     # cream cubby back
for s in (-1, 1):                                                                      # end panels
    y0, y1 = sorted((s*1.578, s*1.602))
    cc.set_grain(cc.box((-.418, y0, F+.004), (.40, y1, .487), W), 'z')
cc.set_grain(cc.box((-.36, -1.58, .455), (.395, 1.58, .487), W), 'y')                 # sub-top / top rail
cc.set_grain(cc.box((.36, -1.58, -.425), (.395, 1.58, -.34), W), 'y')                 # owner bottom rail (kick)
cc.set_grain(cc.box((-.35, -1.58, -.36), (.37, 1.58, -.335), O), 'y')                 # bottom deck
cc.set_grain(cc.box((-.35, -1.58, .02), (.37, 1.58, .045), O), 'y')                   # mid shelf
bay = 3.16/5
for k in range(1, 5):
    y = -1.58 + k*bay
    cc.set_grain(cc.box((-.35, y-.0125, -.34), (.395, y+.0125, .456), W), 'z')         # dividers
cco = cc.build(bevel=.008, segs=3)
# ---------------- guest face: vertical walnut battens between rails
gb = pk.Part('battens')
N = 31; pitch = 3.16/N
for i in range(N):
    y0 = -1.58 + i*pitch + .003
    gb.set_grain(gb.box((-.402, y0, -.36), (-.385, y0 + pitch - .006, .44), W), 'z')
gb.set_grain(gb.box((-.418, -1.582, -.425), (-.385, 1.582, -.355), W), 'y')            # base rail
gb.set_grain(gb.box((-.418, -1.582, .438), (-.385, 1.582, .487), W), 'y')              # top rail
gbo = gb.build(bevel=.004, segs=2)
# ---------------- owner side: two cash drawers in the middle bays
dr = pk.Part('drawers')
for k in (1, 3):
    yc = -1.58 + (k+.5)*bay; hw = bay/2 - .0125 - .004
    dr.box((-.25, yc-hw+.01, .30), (.37, yc+hw-.01, .41), O)                            # drawer box
    dr.set_grain(dr.box((.37, yc-hw, .292), (.392, yc+hw, .418), W), 'y')              # front
pl = pk.Part('pulls')
for k in (1, 3):
    yc = -1.58 + (k+.5)*bay
    pl.tube([(.392, yc-.07, .355), (.405, yc-.07, .355), (.41, yc-.06, .355), (.41, yc+.06, .355), (.405, yc+.07, .355), (.392, yc+.07, .355)], .0055, 'metal_brass', segs=10)
dro = dr.build(bevel=.006, segs=3)
plo = pl.build(weighted=False)
# ---------------- FRONT DESK plaque (guest side, faces -X) in a brass frame
pq = pk.Part('plaque')
fs = pq.box((-.444, -.70, -.085), (-.40, .70, .345), 'plaque_front_desk')
pq.bm.normal_update()
pq.uv_planar([f for f in fs], (-.444, .70, -.085), (0, -1, 0), (0, 0, 1), 1.40, .43)
pqo = pq.build(bevel=.004, segs=2)
fr = pk.Part('frame')
fr.box((-.452, -.74, -.125), (-.40, .74, .385), 'metal_brass')
fro = fr.build(bevel=.006, segs=3, angle=30)
cut = pk.Part('cut'); cut.box((-.47, -.70, -.085), (-.39, .70, .345), 'metal_brass'); co = cut.build(smooth=False, weighted=False)
pk.boolean(fro, co)
tri = fro.modifiers.new('tri', 'TRIANGULATE'); tri.min_vertices = 5   # review P3-15: the boolean left concave n-gons with a hole (read as 5x UV density)
# brass rosette screws at the frame corners
sc = pk.Part('screws')
for y in (-.72, .72):
    for z in (-.105, .365):
        sc.lathe([(0, 0), (.009, 0), (.008, .003), (0, .0045)], 'metal_brass', segs=12)
        sc.transform(sc.bm.faces[-13:] if False else [f for f in sc.bm.faces if not f.tag], Matrix.Identity(4))
        for f in sc.bm.faces: f.tag = True
scb = sc.bm
for f in scb.faces: f.tag = False
# position the screws: built at origin along +Z, rotate to face -X
vs = list(scb.verts); per = len(vs)//4
pos = [(y, z) for y in (-.72, .72) for z in (-.105, .365)]
for i, (y, z) in enumerate(pos):
    for v in vs[i*per:(i+1)*per]:
        p = Matrix.Rotation(math.radians(-90), 3, 'Y') @ v.co
        v.co = Vector((-.452 + p.x, y + p.y, z + p.z))
sco = sc.build(weighted=False)
o = pk.finalize([tpo, bdo, cco, gbo, dro, plo, pqo, fro, sco], 'SM_'+SLOT)
pk.ship(o, SLOT)
# owner-side check view
cam = bpy.data.objects['_cam']; cam.location = (3.2, 2.4, 1.6)
cam.rotation_euler = (Vector((0, 0, 0)) - cam.location).to_track_quat('-Z','Y').to_euler()
bpy.context.scene.render.filepath = '/tmp/counter_back.png'; bpy.ops.render.render(write_still=True)
