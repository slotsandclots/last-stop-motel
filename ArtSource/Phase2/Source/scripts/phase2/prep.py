"""Step 1 (Phase 2, any character): MPFB base build -> in-game layout (no animation yet). Generalised from
scripts/mpfb_ingame/prep.py: faces +X, armature 'Armature', soles at z=0, cornea shell removed, glasses lenses removed
(frame -> char_atlas swatch), earrings/scarf/extras -> char_atlas swatches, slots renamed <name>_<role>, Phase 1 bag appended.
Usage: python -I prep.py <Name>   -> /home/claude/art/phase2/build/<Name>/work/prep.blend"""
import bpy, sys, os, math, numpy as np, bmesh
from mathutils import Matrix, Vector
sys.path.insert(0, '/home/claude/art/scripts/chars'); sys.path.insert(0, '/home/claude/art/scripts/phase2')
import palette as PAL
import p2ctx as X
NAME = sys.argv[-1]; C = X.char(NAME); G = X.cfg(NAME); low = NAME.lower()
SRC = X.base_blend(NAME)
BAG_SRC = G.get('bag_src', NAME)                     # generated guests carry a Phase 1 guest's bag (recoloured)
OLD = f'/home/claude/art/phase1/characters/{BAG_SRC}/{BAG_SRC}.blend'
W_DIR = X.work_dir(NAME); os.makedirs(W_DIR, exist_ok=True)
bpy.ops.wm.open_mainfile(filepath=SRC)
for a in list(bpy.data.actions): bpy.data.actions.remove(a)
arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
arm.name = 'Armature'; arm.data.name = 'Armature'
if arm.animation_data: arm.animation_data.action = None
R = Matrix.Rotation(math.radians(90), 4, 'Z')        # MPFB faces -Y; -Y -> +X, left (+X) -> +Y
arm.data.transform(R)
meshes = [o for o in bpy.data.objects if o.type == 'MESH']
for o in meshes: o.data.transform(R); o.data.update()
bpy.context.view_layer.update()
# soles at z=0 in the bind pose (CC0 shoes sit a little under MPFB's feet). Lift meshes + every bone except Root.
sh = bpy.data.objects[f'{NAME}_shoes']; dz = -min(v.co.z for v in sh.data.vertices)
T = Matrix.Translation((0, 0, dz))
for o in meshes: o.data.transform(T); o.data.update()
bpy.context.view_layer.objects.active = arm; arm.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
for eb in arm.data.edit_bones:
    if eb.name != 'Root': eb.head.z += dz; eb.tail.z += dz
bpy.ops.object.mode_set(mode='OBJECT')
print('lifted rest by %.4f m (soles to z=0)' % dz)
b = arm.data.bones
print('facing check: ball_l', b['ball_l'].tail_local, 'hand_r', b['hand_r'].head_local)
assert b['ball_l'].tail_local.x > 0.1 and b['hand_r'].head_local.y < -0.25


def tex_alpha(o):
    img = [n.image for n in o.data.materials[0].node_tree.nodes if n.type == 'TEX_IMAGE' and n.image][0]
    W, H = img.size; return np.array(img.pixels[:]).reshape(H, W, 4), W, H


def drop_transparent_faces(o, thr=.5):
    """Deletes faces whose UV centre samples alpha < thr in the material's base texture."""
    px, W, H = tex_alpha(o)
    uvl = o.data.uv_layers.active.data; kill = []
    for p in o.data.polygons:
        uv = np.mean([uvl[i].uv[:] for i in p.loop_indices], axis=0)
        x = min(W - 1, max(0, int(uv[0] * W))); y = min(H - 1, max(0, int(uv[1] * H)))
        if px[y, x, 3] < thr: kill.append(p.index)
    bm = bmesh.new(); bm.from_mesh(o.data); bm.faces.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[bm.faces[i] for i in kill], context='FACES')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bm.to_mesh(o.data); bm.free(); o.data.update()
    return len(kill)


print('eyes: removed', drop_transparent_faces(bpy.data.objects[f'{NAME}_eyes']), 'cornea faces (transparent shell)')

# ---------------------------------------------------------------- bag (+ its materials) from Phase 1
NO_BAG = G.get('no_bag')                             # clerk: the Phase 1 prop only brings in char_atlas, then goes
with bpy.data.libraries.load(OLD, link=False) as (src, dst):
    dst.objects = [f'{BAG_SRC}_Prop']
bag = dst.objects[0]; bag.name = f'{NAME}_Bag'
if G.get('bag_tint'):
    # recolour: the bag's tinted library slot <lib>__<HEX> -> <lib>__<new HEX> (same shared library texture)
    for i, m in enumerate(bag.data.materials):
        if m and '__' in m.name:
            nm = m.name.split('__')[0] + '__' + G['bag_tint']
            m2 = bpy.data.materials.get(nm) or m.copy(); m2.name = nm; bag.data.materials[i] = m2
bpy.context.scene.collection.objects.link(bag)
bag.parent = None; bag.modifiers.clear(); bag.vertex_groups.clear(); bag.matrix_world = Matrix.Identity(4)
# a generated guest's base file may already hold char_atlas (tie swatch): fold the appended duplicates back onto it
for m in list(bpy.data.materials):
    b = m.name.rsplit('.', 1)[0]
    if m.name != b and m.name[len(b) + 1:].isdigit() and b in bpy.data.materials:
        m.user_remap(bpy.data.materials[b]); bpy.data.materials.remove(m)
atlas = bpy.data.materials['char_atlas']
print('bag slots', [m.name for m in bag.data.materials])
if NO_BAG: bpy.data.objects.remove(bag, do_unlink=True)


def to_swatch(o, sw, shrink=.2):
    o.data.materials.clear(); o.data.materials.append(atlas)
    if not o.data.uv_layers: o.data.uv_layers.new(name='UVMap')
    u0, v0, u1, v1 = PAL.swatch_uv(sw, .3)
    for l in o.data.uv_layers.active.data:
        l.uv = ((u0 + u1) / 2 + (l.uv[0] - .5) * (u1 - u0) * shrink, (v0 + v1) / 2 + (l.uv[1] - .5) * (v1 - v0) * shrink)


# glasses: lenses (alpha 0) dropped, frame -> char_atlas swatch
g = bpy.data.objects.get(f'{NAME}_glasses')
if g:
    print('glasses: removed', drop_transparent_faces(g), 'lens faces, left', len(g.data.polygons))
    to_swatch(g, G.get('glasses_swatch', 'frame_dark'))
for role, sw in (('earrings', 'gold'), ('scarf', G.get('scarf_swatch', 'scarf_red'))):
    o = bpy.data.objects.get(f'{NAME}_{role}')
    if o and sw: to_swatch(o, sw)          # sw None: the part keeps its own material (Dot's scarf)


# ---------------------------------------------------------------- modelled extras (rigid, char_atlas swatches)
def rigid_part(name, bm, bone, sw):
    # convex closed solids: wind every face outward from the part centre (some of the mappings above mirror)
    bm.normal_update(); c = sum((v.co for v in bm.verts), Vector()) / len(bm.verts)
    bmesh.ops.reverse_faces(bm, faces=[f for f in bm.faces if (f.calc_center_median() - c).dot(f.normal) < 0])
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    me.uv_layers.new(name='UVMap')
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
    for p in me.polygons: p.use_smooth = False
    o.parent = arm
    vg = o.vertex_groups.new(name=bone); vg.add(list(range(len(me.vertices))), 1.0, 'REPLACE')
    md = o.modifiers.new('Armature', 'ARMATURE'); md.object = arm
    to_swatch(o, sw)
    return o


def mesh_sample(o, pred):
    co = np.array([v.co[:] for v in o.data.vertices]); return co[pred(co)]


body = bpy.data.objects[f'{NAME}_body']
if G.get('camera'):
    # small film camera on the chest (Phase 1 Cal): body box + lens, rigid on spine_03, strap omitted
    out = bpy.data.objects[f'{NAME}_outfit']
    co = np.array([v.co[:] for v in out.data.vertices])
    zc = arm.data.bones['spine_03'].head_local.z + G['camera'].get('dz', .03)   # on the chest, just under the pecs
    band = co[(np.abs(co[:, 2] - zc) < .02) & (np.abs(co[:, 1]) < .04)]
    xf = band[:, 0].max()                               # chest front surface at that height
    bm = bmesh.new()
    r = bmesh.ops.create_cube(bm, size=1.0)
    for v in r['verts']: v.co = Vector((xf + .025 + v.co.x * .045, v.co.y * .12, zc + v.co.z * .075))
    body_cam = rigid_part(f'{NAME}_camera', bm, 'spine_03', 'camera_black')
    bm = bmesh.new()
    r = bmesh.ops.create_cone(bm, cap_ends=True, segments=12, radius1=.028, radius2=.026, depth=.05)
    for v in r['verts']: v.co = Vector((xf + .07 + v.co.z, v.co.y, zc - .004 + v.co.x))
    rigid_part(f'{NAME}_lens', bm, 'spine_03', 'camera_chrome')
    bm = bmesh.new()
    r = bmesh.ops.create_cone(bm, cap_ends=True, segments=12, radius1=.02, radius2=.02, depth=.004)
    for v in r['verts']: v.co = Vector((xf + .097 + v.co.z, v.co.y, zc - .004 + v.co.x))
    rigid_part(f'{NAME}_glass', bm, 'spine_03', 'glass_dark')
if G.get('rag'):
    # folded cleaning cloth flat under the left palm (100% hand_l), Phase 1 review #15. Palm plane from the hand
    # vertices (PCA: thinnest axis = palm normal, signed toward the body, which is where the A-pose palm faces)
    hb = arm.data.bones['hand_l']
    hl = np.array(hb.head_local); fwd = np.array(hb.tail_local) - hl; fwd /= np.linalg.norm(fwd)
    co = np.array([v.co[:] for v in body.data.vertices])
    gi = body.vertex_groups['hand_l'].index
    sel = np.array([any(g.group == gi and g.weight > .5 for g in v.groups) for v in body.data.vertices])
    P = co[sel]; c = P.mean(0)
    w, U = np.linalg.eigh(np.cov((P - c).T)); n = U[:, 0]
    if n[1] > 0: n = -n                                   # left hand: palm faces -Y (toward the body)
    a1 = fwd - n * (fwd @ n); a1 /= np.linalg.norm(a1); a2 = np.cross(n, a1)
    th = float(np.ptp((P - c) @ n))
    cc = c + a1 * .02 + n * (th / 2 + .006)
    bm = bmesh.new(); r = bmesh.ops.create_cube(bm, size=1.0)
    for v in r['verts']:
        x, y, z = v.co
        v.co = Vector(cc + a1 * y * .12 + a2 * x * .09 + n * z * .01)
    rigid_part(f'{NAME}_rag', bm, 'hand_l', 'cream')
    print('rag under the left palm, palm normal', n.round(2))

if NAME == 'Dot':
    # the caddy's centre divider stops 10 cm below her fist: add the arched handle she actually holds (bar at the grip point)
    d_ = np.array([v.co[:] for v in bag.data.vertices]); yc = -.478; top = .8709
    uvl = bag.data.uv_layers.active.data
    div = [l.index for l in bag.data.loops if abs(d_[l.vertex_index][1] - yc) < .02 and .64 < d_[l.vertex_index][2] < .68]
    uv = Vector(np.median([uvl[i].uv[:] for i in div], 0))
    path = [(-.105, .655), (-.105, .79), (-.10, .835), (-.082, .860), (-.055, top), (0, top), (.055, top), (.082, .860), (.10, .835), (.105, .79), (.105, .655)]
    P_ = [Vector((.02 + x_, yc, z_)) for x_, z_ in path]; bm = bmesh.new(); bm.from_mesh(bag.data); ul = bm.loops.layers.uv.active; K_ = 10; rings = []
    for i, q in enumerate(P_):
        t_ = (P_[min(i + 1, len(P_) - 1)] - P_[max(i - 1, 0)]).normalized(); n1 = Vector((0, 1, 0)); n2 = t_.cross(n1)
        rings.append([bm.verts.new(q + (n1 * math.cos(6.28319 * k / K_) + n2 * math.sin(6.28319 * k / K_)) * .0115) for k in range(K_)])
    for a_, b_ in zip(rings, rings[1:]):
        for k in range(K_):
            f = bm.faces.new((a_[k], a_[(k + 1) % K_], b_[(k + 1) % K_], b_[k])); f.smooth = True
            m_ = f.calc_center_median(); near = min(P_, key=lambda q: (q - m_).length)
            f.normal_update()
            seg = (sum((v.co for v in a_), Vector()) + sum((v.co for v in b_), Vector())) / (2 * K_)
            if (m_ - seg).dot(f.normal) < 0: f.normal_flip()
            for l in f.loops: l[ul].uv = uv
    bm.to_mesh(bag.data); bm.free(); bag.data.update(); print('caddy handle added, uv', tuple(uv))
if G.get('camera'):
    # neck strap: two ribbons from the camera up over the chest, joined behind the neck, laid 3 mm on the sweater
    from mathutils.bvhtree import BVHTree
    out = bpy.data.objects[f'{NAME}_outfit']
    vs, fs = [], []
    for o_ in (out, body):
        k0 = len(vs); vs += [v.co.copy() for v in o_.data.vertices]; fs += [[i + k0 for i in p.vertices] for p in o_.data.polygons]
    bv = BVHTree.FromPolygons(vs, fs); nb = arm.data.bones['neck_01'].head_local
    zt = nb.z + .035; pts = []
    N_ = 26
    for i in range(N_ + 1):                              # +Y side: chest up to the side of the neck
        t_ = i / N_; y_ = .058 + .030 * t_; z_ = zc + .02 + (zt - zc - .02) * t_
        h_ = bv.ray_cast(Vector((xf + .3, y_, z_)), Vector((-1, 0, 0)))
        if h_[0] is not None and h_[0].x > nb.x + .015: pts.append((h_[0], h_[1]))
        else: break
    front = pts[-1][0]
    for k in range(1, 15):                               # round behind the neck, from above/behind onto the collar
        a_ = math.radians(75 + 105 * k / 14) if k else 0
        d2 = Vector((math.cos(a_), math.sin(a_), 0)); z_ = front.z + (nb.z + .025 - front.z) * k / 14
        h_ = bv.ray_cast(Vector((nb.x, 0, z_)) + d2 * .35, -d2)
        if h_[0] is not None: pts.append((h_[0], h_[1]))
    half = [(p_ + n_ * .003, n_) for p_, n_ in pts]
    full = half + [(Vector((p_.x, -p_.y, p_.z)), Vector((n_.x, -n_.y, n_.z))) for p_, n_ in reversed(half[:-1])]
    C_ = [p_ for p_, _ in full]
    for _ in range(3): C_ = [C_[0]] + [(C_[i - 1] + C_[i] * 2 + C_[i + 1]) / 4 for i in range(1, len(C_) - 1)] + [C_[-1]]
    C_[0] = Vector((xf + .02, .055, zc + .025)); C_[-1] = Vector((xf + .02, -.055, zc + .025))
    bm = bmesh.new(); rows = []
    for i, c_ in enumerate(C_):
        t_ = (C_[min(i + 1, len(C_) - 1)] - C_[max(i - 1, 0)]).normalized(); n_ = full[i][1]; w_ = n_.cross(t_).normalized(); n_ = t_.cross(w_).normalized()
        if n_.dot(full[i][1]) < 0: n_ = -n_
        rows.append([bm.verts.new(c_ + w_ * s1 * .0085 + n_ * s2) for s1, s2 in ((-1, -.001), (-1, .0025), (1, .0025), (1, -.001))])
    for a_, b_ in zip(rows, rows[1:]):
        for k in range(4): bm.faces.new((a_[k], a_[(k + 1) % 4], b_[(k + 1) % 4], b_[k]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(f'{NAME}_strap'); bm.to_mesh(me); bm.free(); me.uv_layers.new(name='UVMap')
    st = bpy.data.objects.new(f'{NAME}_strap', me); bpy.context.scene.collection.objects.link(st); st.parent = arm
    from mathutils.kdtree import KDTree
    kd = KDTree(len(out.data.vertices)); [kd.insert(v.co, v.index) for v in out.data.vertices]; kd.balance()
    gn = {g.index: g.name for g in out.vertex_groups}
    for v in me.vertices:
        if v.co.x > xf + .01: ws = {'spine_03': 1.0}
        else:
            ws = {}
            for _, vi, _ in kd.find_n(v.co, 3):
                for g_ in out.data.vertices[vi].groups: ws[gn[g_.group]] = ws.get(gn[g_.group], 0) + g_.weight
            ws = dict(sorted(((n, w) for n, w in ws.items() if n in arm.data.bones), key=lambda q: -q[1])[:4])
        tot = sum(ws.values())
        for n, w in ws.items(): (st.vertex_groups.get(n) or st.vertex_groups.new(name=n)).add([v.index], w / tot, 'REPLACE')
    for p in me.polygons: p.use_smooth = True
    md = st.modifiers.new('Armature', 'ARMATURE'); md.object = arm; to_swatch(st, 'camera_black'); print('camera strap', len(C_), 'rows')

if G.get('vip') or NAME == 'Opal':                      # Opal: only her hair is hand-made
    import vipkit; vipkit.build(globals()); bag = bpy.data.objects.get(f'{NAME}_Bag'); body = bpy.data.objects[f'{NAME}_body']

# ---------------------------------------------------------------- slot names (Unreal MI_<slot>, textures T_<slot>_*)
for m in list(bpy.data.materials):
    if m.name.startswith(f'M_{NAME}_'):
        role = m.name[len(f'M_{NAME}_'):].lower()
        if role in ('glasses', 'gold', 'scarf'): continue
        m.name = f'{low}_{role}'
for n in (f'M_{NAME}_Glasses', f'M_{NAME}_Gold', f'M_{NAME}_Scarf'):
    if n in bpy.data.materials: bpy.data.materials.remove(bpy.data.materials[n])
slots = sorted({m.name for o in bpy.data.objects if o.type == 'MESH' for m in o.data.materials})
print('slots', len(slots), slots)
tris = sum(len(p.vertices) - 2 for o in bpy.data.objects if o.type == 'MESH' for p in o.data.polygons)
print('tris', tris)
bpy.ops.wm.save_as_mainfile(filepath=f'{W_DIR}/prep.blend')
