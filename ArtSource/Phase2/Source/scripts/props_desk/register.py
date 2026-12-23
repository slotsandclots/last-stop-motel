import sys; sys.path.insert(0,'/home/claude/art/scripts/props_desk'); sys.path.insert(0,'/home/claude/art/scripts')
import bpy; bpy.ops.wm.read_factory_settings(use_empty=True)
import artkit as K, pk, math
from mathutils import Vector
SLOT='Lobby_Desk_Register'
Z0=-.015   # counter surface
# Open ledger: spine along X at Y=0. Guest (-X) reads it: viewer-right = -Y, page-up = +X.
CX, CY = .158, .279          # cover half extents
cov = pk.Part('cover')
for s in (1, -1):
    y0, y1 = (.004, CY) if s > 0 else (-CY, -.004)
    cov.box((-CX, y0, Z0), (CX, y1, Z0+.0035), 'vinyl_red')
# rounded spine hump under the gutter
cov.box((-CX+.002, -.007, Z0), (CX-.002, .007, Z0+.0075), 'vinyl_red')
covo = cov.build(bevel=.0012, segs=2, angle=35)
# page blocks: curved top surface rising from the outer edge to a crest, dipping into the gutter
pg = pk.Part('pages')
PX, PW = .150, .262
def h(t):  # t: 0 at gutter .. 1 at outer edge
    return Z0+.0035 + .0045 + .0105*math.sin(min(1, t/.16)*math.pi/2)**.7 - .0035*t
NU, NV = 22, 2
for s in (1, -1):
    grid = []
    for i in range(NU+1):
        t = i/NU; y = s*(.005 + t*(PW-.005))
        grid.append([pg.bm.verts.new((-PX + 2*PX*j/NV, y, h(t))) for j in range(NV+1)])
    bot = [[pg.bm.verts.new((-PX + 2*PX*j/NV, s*(.005 + i/NU*(PW-.005)), Z0+.0034)) for j in range(NV+1)] for i in range(NU+1)]
    top = []
    for i in range(NU):
        for j in range(NV):
            q = (grid[i][j], grid[i][j+1], grid[i+1][j+1], grid[i+1][j]) if s < 0 else (grid[i][j], grid[i+1][j], grid[i+1][j+1], grid[i][j+1])
            f = pg.bm.faces.new(q); f.material_index = pg.m('ledger_page'); top.append(f)
    side = []
    def wall(a, b):
        for k in range(len(a)-1):
            side.append(pg.bm.faces.new((a[k], a[k+1], b[k+1], b[k])))
    # four walls (page edges)
    wall([grid[i][0] for i in range(NU+1)], [bot[i][0] for i in range(NU+1)])
    wall([bot[i][NV] for i in range(NU+1)], [grid[i][NV] for i in range(NU+1)])
    wall([grid[NU][j] for j in range(NV+1)], [bot[NU][j] for j in range(NV+1)])
    wall([bot[0][j] for j in range(NV+1)], [grid[0][j] for j in range(NV+1)])
    for f in side: f.material_index = pg.m('paper_white')
    bmesh_ops = __import__('bmesh').ops
    bmesh_ops.recalc_face_normals(pg.bm, faces=top+side)
    # ledger_page is a full two-page spread: U across both pages to viewer-right (-Y), V away from guest (+X)
    pg.uv_planar(top, (-PX, PW, 0), (0,-1,0), (1,0,0), 2*PW, 2*PX)
pgo = pg.build(weighted=False)
# ribbon bookmark lying across the right page and hanging over the bottom (guest) edge
rb = pk.Part('ribbon')
pts = [(-PX+.02+ .0, -.012-.002*i, h(.012*i/ PW + .05)+.0006) for i in range(1)]
rb.box((-CX-.012, -.030, Z0+.0001), (.06, -.022, Z0+.0009), 'vinyl_red')
rbo = rb.build(bevel=.0003, segs=1)
for v in rbo.data.vertices:  # drape the ribbon over the page surface
    x, y = v.co.x, v.co.y; t = (abs(y)-.005)/(PW-.005)
    top_h = h(max(0, t)) if x > -PX else Z0+.0035
    if x > -PX: v.co.z += top_h - Z0 + .0002
    elif x > -CX: v.co.z += (Z0+.0035) - Z0 + .0002 + (h(t)-Z0-.0035)*max(0, (x+CX)/(CX-PX))
# pen lying on the right page
pn = pk.Part('pen')
a = math.radians(-25); d = Vector((math.cos(a), math.sin(a), 0)); P0 = Vector((-.07, -.07, 0))
L = .135; r = .0045
zc = lambda p: h((abs(p.y)-.005)/(PW-.005)) + r
p0 = P0; p1 = P0 + d*L
mid = (p0+p1)/2
z0, z1 = zc(p0), zc(p1)
def P(s): q = p0 + d*s*L; return Vector((q.x, q.y, z0 + (z1-z0)*s))
pn.tube([P(.10), P(.92)], r, 'plastic_black', segs=12)
pn.tube([P(.92), P(.975)], r, 'metal_chrome', segs=12, rfun=lambda t, rr: rr*(1-.7*t))
pn.tube([P(0), P(.10)], r*1.02, 'metal_chrome', segs=12, rfun=lambda t, rr: rr*(.75+.25*min(1,t*3)))
# clip
c0, c1 = P(.03), P(.28)
pn.box((0,0,0),(1,1,1),'metal_chrome')
pn.bm.faces.ensure_lookup_table(); clip = pn.bm.faces[-6:]
import bmesh
from mathutils import Matrix
M = Matrix.Translation(Vector((c0.x, c0.y, c0.z + r + .0008))) @ Matrix.Rotation(a, 4, 'Z') @ Matrix.Diagonal((.25*L, .0035, .0016, 1)) @ Matrix.Translation((0, -.5, -.5))
pn.transform(list(clip), M)
pno = pn.build(bevel=.0006, segs=2, angle=35)
o = pk.finalize([covo, pgo, rbo, pno], 'SM_'+SLOT)
pk.ship(o, SLOT)
