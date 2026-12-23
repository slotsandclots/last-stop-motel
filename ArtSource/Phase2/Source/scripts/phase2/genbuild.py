"""Generated guests, step 0 (fork of build.py): MPFB human + CC0 assets from a generator spec, slots on the SHARED neutral
textures (generated/_Shared/textures, slot <base>__<HEX>), garments split into tint slots by the face labels genshared.py
stored, scalp cap under the hair (hair-tinted shell instead of a per-guest painted scalp), optional receding hairline,
bald, hat cut, budget decimation. Usage: python -I genbuild.py <Gnn>
Writes generated/build/work/<Gnn>_base.blend and generated/build/<Gnn>/build.json."""
import bpy, sys, os, json, math, addon_utils
import numpy as np
sys.path.insert(0, '/home/claude/art/scripts/mpfb'); sys.path.insert(0, '/home/claude/art/scripts/phase2'); sys.path.insert(0, '/home/claude/art/scripts/chars')
addon_utils.enable('bl_ext.user_default.mpfb', default_set=True)
from bl_ext.user_default.mpfb.services import HumanService, TargetService
import texkit as T
import genkit as K
import p2ctx as X
import palette as PAL

DATA = '/root/.config/blender/5.3/extensions/.user/user_default/mpfb/data'
NAME = sys.argv[-1]
C = X.char(NAME)
TEX = f'{X.build_dir(NAME)}/tex'; os.makedirs(TEX, exist_ok=True)      # per-guest temp textures (glasses, gold): never exported
os.makedirs(os.path.dirname(X.base_blend(NAME)), exist_ok=True)

def asset_path(sub, rel):
    return os.path.join(DATA, sub, rel)


def pack_of(path):
    rp = os.path.realpath(path)
    return rp.split('/mpfbx/packs/')[1].split('/')[0] if '/mpfbx/packs/' in rp else 'mpfb-addon'


def parse_mhmat(path):
    d = {}
    for line in open(path, encoding='utf-8', errors='ignore'):
        line = line.strip()
        if not line or line.startswith('#') or line.startswith('//'): continue
        k, _, v = line.partition(' ')
        d[k] = v.strip()
    return d


def mhclo_material(mhclo):
    for line in open(mhclo, encoding='utf-8', errors='ignore'):
        if line.startswith('material '):
            return os.path.normpath(os.path.join(os.path.dirname(mhclo), line.split(' ', 1)[1].strip()))


def tex_of(mhmat, key='diffuseTexture'):
    d = parse_mhmat(mhmat)
    if key in d:
        p = os.path.join(os.path.dirname(mhmat), d[key])
        return p if os.path.exists(p) else None
    return None


# ------------------------------------------------------------------ build human
for o in list(bpy.data.objects): bpy.data.objects.remove(o)
hi = HumanService._create_default_human_info_dict()
hi['name'] = NAME
hi['phenotype'].update(C['phenotype'])
hi['targets'] = [dict(target=k, value=v) for k, v in C['targets'].items()]
hi['rig'] = 'game_engine'
hi['eyes'] = 'high-poly/high-poly.mhclo'
hi['eyebrows'] = C['eyebrows']
hi['eyelashes'] = C['eyelashes']
hi['hair'] = C['hair'] or ''
hi['clothes'] = [c['mhclo'] for c in C['clothes']]
hi['skin_mhmat'] = C['skin']
hi['skin_material_type'] = 'MAKESKIN'
st = HumanService.get_default_deserialization_settings(); st['subdiv_levels'] = 0
body = HumanService.deserialize_from_dict(hi, st)
arm = body.parent
print('BUILT', body.name, arm.name)

used_assets = []


def note(kind, sub, rel):
    p = asset_path(sub, rel)
    used_assets.append(dict(kind=kind, asset=rel.split('/')[0], file=rel, pack=pack_of(p)))


note('skin', 'skins', C['skin']); note('eyes', 'eyes', 'high-poly/high-poly.mhclo')
note('eyebrows', 'eyebrows', C['eyebrows']); note('eyelashes', 'eyelashes', C['eyelashes'])
if C['hair']: note('hair', 'hair', C['hair'])
for c in C['clothes']: note(c['role'], 'clothes', c['mhclo'])
used_assets.append(dict(kind='basemesh+targets+rig', asset='hm08 basemesh, targets, game_engine rig', file='(bundled in add-on)', pack='mpfb add-on data'))

objs = {o.name: o for o in bpy.data.objects if o.type == 'MESH'}


def find(stem):
    for n, o in objs.items():
        if n.split('.', 1)[-1] == stem: return o
    raise KeyError(stem)


role = {'body': body, 'eyes': find('high-poly'),
        'eyebrows': find(os.path.basename(C['eyebrows']).replace('.mhclo', '')),
        'eyelashes': find(os.path.basename(C['eyelashes']).replace('.mhclo', ''))}
if C['hair']: role['hair'] = find(os.path.basename(C['hair']).replace('.mhclo', ''))
for c in C['clothes']:
    role[c['role']] = find(os.path.basename(c['mhclo']).replace('.mhclo', ''))
for r, o in role.items(): o.name = f'{NAME}_{r}'
if C.get('hair_long') and 'hair' in role:
    # long hair over the clothes: push cards out of every garment above the shoulders' height (June / Ria rule)
    C['hair_push'] = [c['role'] for c in C['clothes'] if c['role'] in ('outfit', 'jacket')]
    C['hair_gap'] = .012; C['hair_push_zmax'] = arm.data.bones['neck_01'].head_local.z + .06

# ------------------------------------------------------------------ long hair vs bulky jacket: push hair cards that sit
# inside/too close to the listed clothes out along the clothes normal (rest pose, before skinning is evaluated)
if C.get('hair_scale'):
    # fuller hair volume: scale the hair about the skull centre (eye-joint centroid, raised 3 cm)
    hair = role['hair']; Vh = np.array([v.co[:] for v in hair.data.vertices])
    _V0 = np.array([v.co[:] for v in body.data.vertices])
    def _gw(g):
        gi = body.vertex_groups[g].index
        return np.array([any(e.group == gi and e.weight > 0 for e in v.groups) for v in body.data.vertices])
    _ec = np.mean([_V0[_gw(g)].mean(0) for g in ('joint-l-eye', 'joint-r-eye')], 0)
    c0 = np.array([0, _ec[1] + .04, _ec[2] + .03]); k = C['hair_scale']
    lowk = np.clip((Vh[:, 2] - (_ec[2] - .04)) / .06, 0, 1)[:, None]       # keep the nape/hairline edge in place
    Vh = c0 + (Vh - c0) * (1 + (k - 1) * lowk)
    for v, co in zip(hair.data.vertices, Vh): v.co = co
    hair.data.update(); print('hair scaled', k)
if C.get('hair_push'):
    from mathutils.bvhtree import BVHTree
    from mathutils import Vector
    hair = role['hair']; moved = 0
    for r in C['hair_push']:
        cl = role[r]
        bvh = BVHTree.FromPolygons([v.co.copy() for v in cl.data.vertices], [list(p.vertices) for p in cl.data.polygons])
        hz = np.array([v.co.z for v in hair.data.vertices])
        for v in hair.data.vertices:
            loc, nrm, idx, dist = bvh.find_nearest(v.co, .05)
            if loc is None: continue
            d = (v.co - loc).dot(nrm)
            gap = C.get('hair_gap', .012)
            if d < gap and v.co.z < C.get('hair_push_zmax', 99):
                v.co = v.co + nrm * (gap - d); moved += 1
    hair.data.update(); print('hair verts pushed', moved)

# ------------------------------------------------------------------ geometry finalize
TargetService.bake_targets(body)


def delete_verts(obj, kill):
    import bmesh
    bm = bmesh.new(); bm.from_mesh(obj.data); bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[bm.verts[i] for i in np.nonzero(kill)[0]], context='VERTS')
    bm.to_mesh(obj.data); bm.free(); obj.data.update()


def group_weights(obj, gname):
    w = np.zeros(len(obj.data.vertices), np.float32)
    g = obj.vertex_groups.get(gname)
    if g is None: return w
    gi = g.index
    for v in obj.data.vertices:
        for ge in v.groups:
            if ge.group == gi: w[v.index] = ge.weight
    return w


V = np.array([v.co[:] for v in body.data.vertices])
def centroid(g):
    w = group_weights(body, g); return V[w > 0].mean(0)
BEARD_W = None
EYE_C = (centroid('joint-l-eye') + centroid('joint-r-eye')) / 2
_ew = group_weights(body, 'ears'); _EP = V[_ew > 0]
EAR_BOX = (_EP.min(0), _EP.max(0))
EAR_POS = None
if C.get('earrings'):
    ew = group_weights(body, 'ears'); EPs = V[ew > 0]
    EAR_POS = []
    for sgn in (1, -1):
        side = EPs[EPs[:, 0] * sgn > 0]
        low = side[side[:, 2] < side[:, 2].min() + .006]
        EAR_POS.append(low.mean(0))

kill = group_weights(body, 'body') <= 0
_hw = sum(group_weights(body, n) for n in ('hand_l','hand_r','index_01_l','middle_02_r')) > .05
print('DBG hand verts', int(_hw.sum()), 'killed by not-body', int((kill & _hw).sum()))
for g in body.vertex_groups:
    if g.name.startswith('Delete.') or g.name in C.get('body_delete_groups', []):
        print('DBG group', g.name, 'kills hand verts', int(((group_weights(body, g.name) > 0) & _hw).sum()))
for g in body.vertex_groups:
    if g.name.startswith('Delete.'):
        kill |= group_weights(body, g.name) > 0
for extra in C.get('body_delete_groups', []):
    kill |= group_weights(body, extra) > 0
for m in list(body.modifiers):
    if m.type == 'MASK': body.modifiers.remove(m)
delete_verts(body, kill)
for g in list(body.vertex_groups):
    if g.name.startswith(('helper', 'joint', 'Delete.', 'paint_')) or g.name in ('body', 'HelperGeometry', 'JointCubes'):
        body.vertex_groups.remove(g)

# per-clothes optional face deletion by texture region (e.g. drop skirt part of a suit)

# ------------------------------------------------------------------ materials
ALL_MATS = []


def make_mat(name, base, normal=None, rough=.75, alpha=False, sss=0.0, spec=.5, normal_strength=1.0, metal=0.0, clearcoat=0.0):
    m = bpy.data.materials.new(name); m.use_nodes = True
    nt = m.node_tree; p = nt.nodes['Principled BSDF']
    tx = nt.nodes.new('ShaderNodeTexImage'); tx.image = bpy.data.images.load(base); tx.location = (-500, 200)
    nt.links.new(tx.outputs['Color'], p.inputs['Base Color'])
    if alpha:
        nt.links.new(tx.outputs['Alpha'], p.inputs['Alpha'])
        try: m.surface_render_method = 'DITHERED'
        except Exception: pass
    p.inputs['Roughness'].default_value = rough
    p.inputs['Metallic'].default_value = metal
    try: p.inputs['Specular IOR Level'].default_value = spec
    except Exception: pass
    if sss > 0:
        p.inputs['Subsurface Weight'].default_value = sss
        p.inputs['Subsurface Radius'].default_value = (1.0, .35, .2)
        p.inputs['Subsurface Scale'].default_value = .012
    if clearcoat: p.inputs['Coat Weight'].default_value = clearcoat
    if normal:
        tn = nt.nodes.new('ShaderNodeTexImage'); tn.image = bpy.data.images.load(normal); tn.image.colorspace_settings.name = 'Non-Color'
        tn.location = (-500, -200)
        nm = nt.nodes.new('ShaderNodeNormalMap'); nm.inputs['Strength'].default_value = normal_strength; nm.location = (-200, -200)
        nt.links.new(tn.outputs['Color'], nm.inputs['Color']); nt.links.new(nm.outputs['Normal'], p.inputs['Normal'])
    ALL_MATS.append(name)
    return m


def assign(obj, mat):
    obj.data.materials.clear(); obj.data.materials.append(mat)
    for p in obj.data.polygons: p.material_index = 0


def remap_uv(obj, v0):
    uvl = obj.data.uv_layers.active.data
    for l in uvl:
        u, v = l.uv; l.uv = (u, v * .5 + v0)
from PIL import Image

# ------------------------------------------------------------------ materials: shared slots
def shared_mat(slot):
    m = bpy.data.materials.get(slot)
    if m: return m
    base, tint = K.split_slot(slot)
    return make_mat(slot, f'{K.TEX}/{base}_BaseColor.png', alpha=base.endswith(('_hair', '_browlash')) or base.startswith('gen_eyes'))


S = C['slots']
assign(body, shared_mat(S['skin']))
assign(role['eyes'], shared_mat(S['eyes']))
remap_uv(role['eyebrows'], .5); remap_uv(role['eyelashes'], 0.0)
assign(role['eyebrows'], shared_mat(S['browlash'])); assign(role['eyelashes'], shared_mat(S['browlash']))
if 'hair' in role: assign(role['hair'], shared_mat(S['hair']))
import bmesh
import recolour as RC
import recolour2 as RC2


def atlas_mat():
    return bpy.data.materials.get('char_atlas') or make_mat('char_atlas', f'{K.P1}/char_atlas_BaseColor.png')


def kill_faces(obj, kill):
    if not kill.any(): return
    bm = bmesh.new(); bm.from_mesh(obj.data); bm.faces.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[bm.faces[i] for i in np.nonzero(kill)[0]], context='FACES')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bm.to_mesh(obj.data); bm.free(); obj.data.update()


def uv_rect_kill(obj, rect):
    polys = T.face_uv_data(obj); u0, v0, u1, v1 = rect
    return np.array([u0 <= np.mean(uv, 0)[0] <= u1 and v0 <= np.mean(uv, 0)[1] <= v1 for uv in polys])


for c in C['clothes']:
    obj = role[c['role']]; me = obj.data
    if c['role'] == 'glasses':
        mm = mhclo_material(asset_path('clothes', c['mhclo'])); d = tex_of(mm)
        a = T.load(d, min(1024, max(Image.open(d).size)))
        fn = getattr(RC2, c['recolour'], None) or getattr(RC, c['recolour'])
        a, _ = fn(obj, a, c)
        p = f'{TEX}/T_{NAME}_Glasses_D.png'; T.save(a, p, alpha=True)
        assign(obj, make_mat(f'M_{NAME}_Glasses', p, alpha=True))          # prep.py drops the lenses and moves the frame to char_atlas
        continue
    if 'slot' in c:                                                          # shoes / hat: one slot
        assign(obj, shared_mat(c['slot']))
        if c.get('kill'): kill_faces(obj, uv_rect_kill(obj, c['kill']))
        continue
    mt = K.meta(c['base']); lab = np.array(mt['labels'])
    assert len(lab) == len(me.polygons), (c['base'], len(lab), len(me.polygons))
    me.materials.clear(); idx = {}; kill = np.zeros(len(lab), bool); swatch = {}
    for L in np.unique(lab):
        pv = c['parts'].get(str(L), 'missing')
        if pv is None: kill |= lab == L; continue
        if isinstance(pv, dict) and 'swatch' in pv: slot = 'char_atlas'; swatch[int(L)] = pv['swatch']
        else: slot = pv
        if slot not in idx: me.materials.append(atlas_mat() if slot == 'char_atlas' else shared_mat(slot)); idx[slot] = len(me.materials) - 1
        for i in np.nonzero(lab == L)[0]: me.polygons[i].material_index = idx[slot]
    if swatch:
        uvl = me.uv_layers.active.data
        for L, sw in swatch.items():
            u0, v0, u1, v1 = PAL.swatch_uv(sw, .3)
            for i in np.nonzero(lab == L)[0]:
                for li in me.polygons[i].loop_indices:
                    uvl[li].uv = ((u0 + u1) / 2 + (uvl[li].uv[0] - .5) * (u1 - u0) * .2, (v0 + v1) / 2 + (uvl[li].uv[1] - .5) * (v1 - v0) * .2)
    kill_faces(obj, kill)
    print(c['role'], c['base'], 'slots', [m.name for m in me.materials], 'killed', int(kill.sum()))
from PIL import Image

# --- earrings (no CC0 jewellery pack in the kit: two small modelled gold hoops, skinned 100% to the head bone)
if EAR_POS is not None:
    import bmesh
    E = C['earrings']; bm = bmesh.new()
    for p in EAR_POS:
        res = bmesh.ops.create_circle(bm, segments=12, radius=E['r'])
        # sweep a small tube: build a torus manually
    bm.free()
    me = bpy.data.meshes.new(f'{NAME}_earrings'); verts = []; faces = []
    nu, nv = 14, 5
    for p in EAR_POS:
        base = len(verts)
        if E.get('style', 'hoop') == 'hoop':
            c = np.array(p) + np.array([0, -.002, -E['r'] * .85])
            for i in range(nu):
                a1 = 2 * np.pi * i / nu
                for j in range(nv):
                    a2 = 2 * np.pi * j / nv
                    rr = E['r'] + E['t'] * np.cos(a2)
                    verts.append(tuple(c + np.array([E['t'] * np.sin(a2) * 0 + 0, rr * np.cos(a1), rr * np.sin(a1)]) + np.array([E['t'] * np.sin(a2), 0, 0])))
            for i in range(nu):
                for j in range(nv):
                    a_ = base + i * nv + j; b_ = base + ((i + 1) % nu) * nv + j
                    c_ = base + ((i + 1) % nu) * nv + (j + 1) % nv; d_ = base + i * nv + (j + 1) % nv
                    faces.append((a_, b_, c_, d_))
        else:
            # drop: short post + teardrop (lathe), hanging under the lobe
            c = np.array(p) + np.array([0, -.001, -.002])
            prof = [(0, 0), (.0012, -.001), (.0012, -.004), (E['r'] * .55, -.006), (E['r'], -.006 - E['r'] * .8),
                    (E['r'] * .8, -.006 - E['r'] * 1.6), (0, -.006 - E['r'] * 2.0)]
            nseg = 8
            for r_, z_ in prof:
                for i in range(nseg):
                    a1 = 2 * np.pi * i / nseg
                    verts.append(tuple(c + np.array([r_ * np.cos(a1) * .6, r_ * np.sin(a1), z_])))
            for k in range(len(prof) - 1):
                for i in range(nseg):
                    a_ = base + k * nseg + i; b_ = base + k * nseg + (i + 1) % nseg
                    faces.append((a_, base + (k + 1) * nseg + i, base + (k + 1) * nseg + (i + 1) % nseg, b_))
    me.from_pydata(verts, [], faces); me.update()
    me.uv_layers.new(name='UVMap')
    eo = bpy.data.objects.new(f'{NAME}_earrings', me); bpy.context.scene.collection.objects.link(eo)
    for p_ in me.polygons: p_.use_smooth = True
    eo.parent = arm
    vg = eo.vertex_groups.new(name='head'); vg.add(list(range(len(verts))), 1.0, 'REPLACE')
    md = eo.modifiers.new('Armature', 'ARMATURE'); md.object = arm
    gold = np.ones((8, 8, 4), np.float32); gold[..., :3] = T.hexrgb(E['hex'])
    T.save(gold, f'{TEX}/T_{NAME}_Gold_D.png', alpha=False)
    assign(eo, make_mat(f'M_{NAME}_Gold', f'{TEX}/T_{NAME}_Gold_D.png', rough=.25, metal=1.0, spec=.5))
    role['earrings'] = eo
    used_assets.append(dict(kind='earrings', asset='modelled in script (2 torus hoops)', file='-', pack='own'))

# ------------------------------------------------------------------ optional hat fit (briefs): lift, wider brim
if 'hat' in role and (C.get('hat_lift') or C.get('hat_brim')):
    ho = role['hat']; H_ = np.array([v.co[:] for v in ho.data.vertices]); H_[:, 2] += C.get('hat_lift', 0)
    if C.get('hat_brim'):                                                   # (inner radius scale, brim factor): outside the crown's ellipse, push outward
        zl = H_[:, 2].min(); cr = H_[(H_[:, 2] > zl + .045) & (H_[:, 2] < zl + .07)]; c_ = (cr[:, :2].max(0) + cr[:, :2].min(0)) / 2; r_ = np.ptp(cr[:, :2], 0) / 2
        q = np.hypot(*((H_[:, :2] - c_) / r_).T); k_ = np.where(q > 1.06, 1 + (C['hat_brim'] - 1) * np.clip((q - 1.06) / .2, 0, 1), 1) * (H_[:, 2] < zl + .045) + (H_[:, 2] >= zl + .045)
        H_[:, :2] = c_ + (H_[:, :2] - c_) * k_[:, None]
    for v, co in zip(ho.data.vertices, H_): v.co = co
    if C.get('hat_lift', 0) < 0:                                            # pulled down over the head: the hidden top of the skull makes room
        c_y = EYE_C[1] + .085
        for r_ in ('body', 'scalp'):
            if r_ not in role: continue
            for v in role[r_].data.vertices:
                t_ = min(1, max(0, (v.co.z - EYE_C[2] - (.064 if v.co.y < EYE_C[1] + .035 else .048)) / .030)); v.co.x *= 1 - .16 * t_; v.co.y = c_y + (v.co.y - c_y) * (1 - .16 * t_); v.co.z -= .024 * t_
    ho.data.update(); print('hat fit: lift', C.get('hat_lift'), 'brim', C.get('hat_brim'))

# ------------------------------------------------------------------ hair under a hat: delete hair the crown covers
import bmesh
from mathutils.bvhtree import BVHTree
from mathutils import Vector
def delete_hair_verts(kill, why):
    hair = role['hair']; bm = bmesh.new(); bm.from_mesh(hair.data); bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[bm.verts[i] for i in np.nonzero(kill)[0]], context='VERTS')
    bm.to_mesh(hair.data); bm.free(); hair.data.update(); print(why, 'hair verts deleted', int(kill.sum()), 'left', len(hair.data.vertices))

if C.get('hair_cut_under'):
    hat = role[C['hair_cut_under']]
    hb = BVHTree.FromPolygons([v.co.copy() for v in hat.data.vertices], [list(p.vertices) for p in hat.data.polygons])
    HC = np.array([v.co[:] for v in hat.data.vertices]); ctr = HC.mean(0)
    hair = role['hair']; kill = np.zeros(len(hair.data.vertices), bool)
    # everything above the hat band (crown bottom, sampled per direction around the head) goes: it is inside the
    # crown or would poke through it; hair below the band (sides, nape) stays and shows under the brim
    hn = np.array([p.normal[:] for p in hat.data.polygons]); hcen = np.array([HC[list(p.vertices)].mean(0) for p in hat.data.polygons])
    rxy = np.hypot(hcen[:, 0] - ctr[0], hcen[:, 1] - ctr[1])
    side = (np.abs(hn[:, 2]) < .5) & (rxy < .115)
    ang = np.arctan2(hcen[side, 1] - ctr[1], hcen[side, 0] - ctr[0]); zs = hcen[side, 2]
    bins = np.linspace(-np.pi, np.pi, 17); zb = np.zeros(16)
    for k in range(16):
        m = (ang >= bins[k]) & (ang < bins[k + 1]); zb[k] = np.percentile(zs[m], 5) if m.sum() > 2 else np.percentile(zs, 5)
    gap = C.get('hat_hair_gap', .004)
    bc = np.concatenate([(bins[:-1] + bins[1:]) / 2 - 2 * np.pi, (bins[:-1] + bins[1:]) / 2, (bins[:-1] + bins[1:]) / 2 + 2 * np.pi])
    zbb = np.convolve(np.concatenate([zb, zb, zb]), np.ones(3) / 3, 'same')      # smooth band, periodic
    def band(co): return float(np.interp(math.atan2(co.y - ctr[1], co.x - ctr[0]), bc, zbb)) - gap
    # clean cut instead of dropping whole faces (that left a saw-tooth edge with skin showing under the brim):
    # a vertex above the band that shares an edge with one below slides down that edge onto the band, its UV with it,
    # so every card ends in a straight line just under the hat; vertices with nothing below are deleted
    bm = bmesh.new(); bm.from_mesh(hair.data); bm.verts.ensure_lookup_table(); uvl = bm.loops.layers.uv.active
    above = {v.index: v.co.z > band(v.co) for v in bm.verts}
    newco = {}; newuv = {}
    for v in bm.verts:
        if not above[v.index]: continue
        hits = []
        for e in v.link_edges:
            o = e.other_vert(v)
            if above[o.index]: continue
            zo, zv = o.co.z - band(o.co), v.co.z - band(v.co)
            t = zo / (zo - zv) if zo != zv else 0.
            hits.append((o, t))
        if not hits: continue
        newco[v.index] = sum(((o.co.lerp(v.co, t)) for o, t in hits), Vector()) / len(hits)
        for f in v.link_faces:
            lv = next(l for l in f.loops if l.vert == v); ls = [l for l in f.loops if l.vert in [o for o, _ in hits]]
            if ls:
                o = ls[0].vert; t = next(t for oo, t in hits if oo == o)
                newuv[(f.index, v.index)] = ls[0][uvl].uv.lerp(lv[uvl].uv, t)
    for f in bm.faces:
        for l in f.loops:
            if (f.index, l.vert.index) in newuv: l[uvl].uv = newuv[(f.index, l.vert.index)]
    for i, c in newco.items(): bm.verts[i].co = c
    kill_v = [v for v in bm.verts if above[v.index] and v.index not in newco]
    bmesh.ops.delete(bm, geom=kill_v, context='VERTS')
    bm.to_mesh(hair.data); bm.free(); hair.data.update()
    print('under hat: hair verts clamped to band', len(newco), 'deleted', len(kill_v), 'left', len(hair.data.vertices))


# ------------------------------------------------------------------ receding hairline / thinning crown (older men)
from mathutils.bvhtree import BVHTree
from mathutils import Vector
if C.get('recede') and 'hair' in role:
    hair = role['hair']; Hc = np.array([v.co[:] for v in hair.data.vertices]); rc = C['recede']
    top = Hc[:, 2].max(); yf = Hc[Hc[:, 2] > EYE_C[2] + .04, 1].min()
    ax_ = np.abs(Hc[:, 0] - EYE_C[0])
    ycut = yf + rc * (.012 + .038 * np.clip(ax_ / .06, 0, 1.2) ** 1.5)       # mostly at the temples (M-shape), centre kept
    kill = (Hc[:, 1] < ycut) & (Hc[:, 2] > EYE_C[2] + .03)
    delete_hair_verts(kill, 'receding')

# ------------------------------------------------------------------ scalp cap: body faces under the hair, copied 0.8 mm out, UVs on an
# opaque dark texel of the hair texture (so gaps between cards read as hair-coloured scalp; replaces the per-guest painted scalp)
CAP = None
if 'hair' in role and len(role['hair'].data.vertices):
    hair = role['hair']; hm = K.meta(K.split_slot(S['hair'])[0])
    hb = BVHTree.FromPolygons([v.co.copy() for v in hair.data.vertices], [list(p.vertices) for p in hair.data.polygons])
    Vb = np.array([v.co[:] for v in body.data.vertices]); Nb = np.array([v.normal[:] for v in body.data.vertices])
    hw_ = group_weights(body, 'head') + group_weights(body, 'neck_01')
    cand = np.nonzero((hw_ > .3) & ((Vb[:, 2] > EYE_C[2] + C.get('scalp_zmin', .045)) | ((Vb[:, 1] > EAR_BOX[0][1] + .005) & (Vb[:, 2] > EAR_BOX[0][2] - .02))))[0]
    sw = np.zeros(len(Vb), bool); R_ = C.get('scalp_reach', .03)
    for i in cand:
        loc, nrm, idx, dist = hb.find_nearest(Vector(Vb[i]), R_)
        if loc is None: continue
        # hair above this skin point (outside it) and the skin faces up/out
        if (np.array(loc) - Vb[i]) @ Nb[i] > -.003 and dist > .004: sw[i] = True     # hair lying on the skin: no cap (it would poke through)
    # erode twice: the cap edge stays ~2 face rings under the hair, never at a visible hairline
    for _ in range(C.get('cap_erode', 2)):
        edge = np.zeros(len(Vb), bool)
        for p in body.data.polygons:
            vs = list(p.vertices); s_ = sw[vs]
            if s_.any() and not s_.all(): edge[vs] = True
        sw &= ~edge
    faces = [p for p in body.data.polygons if sw[list(p.vertices)].all()]
    if faces and hm and hm.get('cap_uv'):
        vids = sorted({v for p in faces for v in p.vertices}); vmap = {v: k for k, v in enumerate(vids)}
        verts = [tuple(Vb[v] + Nb[v] * .0008) for v in vids]
        me = bpy.data.meshes.new(f'{NAME}_scalp'); me.from_pydata(verts, [], [[vmap[v] for v in p.vertices] for p in faces]); me.update()
        me.uv_layers.new(name='UVMap'); cu = hm['cap_uv']
        for l in me.uv_layers.active.data: l.uv = cu
        CAP = bpy.data.objects.new(f'{NAME}_scalp', me); bpy.context.scene.collection.objects.link(CAP)
        for p in me.polygons: p.use_smooth = True
        CAP.parent = arm
        names = {g.index: g.name for g in body.vertex_groups}
        for v in vids:
            for ge in body.data.vertices[v].groups:
                gn = names[ge.group]
                if gn in arm.data.bones and ge.weight > 0:
                    vg = CAP.vertex_groups.get(gn) or CAP.vertex_groups.new(name=gn); vg.add([vmap[v]], ge.weight, 'REPLACE')
        md = CAP.modifiers.new('Armature', 'ARMATURE'); md.object = arm
        assign(CAP, shared_mat(S['hair'])); role['scalp'] = CAP
        print('scalp cap faces', len(faces))

# ------------------------------------------------------------------ hair through the hat check (rest pose): hair vertices above the hat
# band (the crown) that lie outside the hat surface along the ray from the skull centre
HAIR_THROUGH_HAT = 0
if 'hat' in role and 'hair' in role:
    hat = role['hat']; hb2 = BVHTree.FromPolygons([v.co.copy() for v in hat.data.vertices], [list(p.vertices) for p in hat.data.polygons])
    ctr = Vector((EYE_C[0], EYE_C[1] + .05, EYE_C[2] + .03)); HC = np.array([v.co[:] for v in hat.data.vertices])
    zb = HC[:, 2].min()
    for v in role['hair'].data.vertices:
        if v.co.z < zb + .01 or (C.get('hair_cut_under') and v.co.z < band(v.co) + .012): continue    # at / under the brim edge hair may show (cloche flare)
        d = (v.co - ctr); L = d.length
        hit = hb2.ray_cast(ctr, d.normalized(), 1.0)
        if hit[0] is not None and (hit[0] - ctr).length < L - .004: HAIR_THROUGH_HAT += 1          # > 4 mm outside the hat
    print('hair verts outside the hat', HAIR_THROUGH_HAT)

# ------------------------------------------------------------------ budget: decimate hands (6.4k tris in MH hands) and heavy shoes
def decimate(obj, ratio, group=None):
    if obj.data.shape_keys: 
        bpy.context.view_layer.objects.active = obj; obj.shape_key_clear()
    m = obj.modifiers.new('dec', 'DECIMATE'); m.decimate_type = 'COLLAPSE'; m.ratio = ratio
    m.use_symmetry = True; m.symmetry_axis = 'X'
    if group: m.vertex_group = group; m.vertex_group_factor = 1.0
    with bpy.context.temp_override(object=obj, active_object=obj):
        bpy.ops.object.modifier_move_to_index(modifier='dec', index=0)
        bpy.ops.object.modifier_apply(modifier='dec')


if C.get('dec_hands'):
    hb = [b.name for b in arm.data.bones if b.name.startswith(('hand', 'thumb', 'index', 'middle', 'ring', 'pinky'))]
    wsum = np.zeros(len(body.data.vertices), np.float32)
    for n in hb: wsum += group_weights(body, n)
    vg = body.vertex_groups.new(name='dec_hands')
    for i in np.nonzero(wsum > .02)[0]: vg.add([int(i)], 1.0, 'REPLACE')
    # FIX (ingame): the decimate ratio applies to the whole body, so ratio .3 with a soft vertex-group bias collapsed the
    # hands completely. Ratio is now computed so only the hand faces lose (1 - dec_hands), and the rest is protected.
    hv = set(int(i) for i in np.nonzero(wsum > .02)[0])
    fh = sum(1 for p in body.data.polygons if all(v in hv for v in p.vertices))
    ft = len(body.data.polygons)
    ratio = 1 - (1 - C['dec_hands']) * fh / ft
    print('DBG hand faces', fh, 'of', ft, 'ratio', round(ratio, 4))
    m = body.modifiers.new('dec', 'DECIMATE'); m.decimate_type = 'COLLAPSE'; m.ratio = ratio
    m.use_symmetry = True; m.symmetry_axis = 'X'; m.vertex_group = 'dec_hands'; m.vertex_group_factor = 1000
    with bpy.context.temp_override(object=body, active_object=body):
        bpy.ops.object.modifier_move_to_index(modifier='dec', index=0)
        bpy.ops.object.modifier_apply(modifier='dec')
    body.vertex_groups.remove(body.vertex_groups['dec_hands'])
for r, ratio in C.get('dec_parts', {}).items():
    decimate(role[r], ratio)


# ------------------------------------------------------------------ budget: garments decimated if the guest is over 29k tris
def tri_count(o): return sum(len(p.vertices) - 2 for p in o.data.polygons)
for _pass in range(3):                                                     # decimate's ratio is not exact (symmetry): re-check
    tot = sum(tri_count(o) for o in role.values()) + 1400 - 900            # + bag, - cornea faces prep removes
    if tot <= 27500: break
    over = tot - 27000
    heavy = sorted([r for r in role if r in ('outfit', 'jacket', 'shoes', 'hat')], key=lambda r: -tri_count(role[r]))   # never the hair cards
    for r in heavy:
        t = tri_count(role[r]); cut = min(over, int(t * .6))
        if cut < 200: continue
        decimate(role[r], 1 - cut / t); over -= t - tri_count(role[r]); print('budget: decimated', r, t, '->', tri_count(role[r]))
        if over <= 0: break

# ------------------------------------------------------------------ waistcoat (clerk): straight armhole. Everything outside a vertical
# plane at the shoulder joint that belongs to the sleeve side goes to the shirt slot; the plane is cut into the mesh for a clean edge
if C.get('armhole'):
    o = role['outfit']; vest, shirt = [[i for i, m in enumerate(o.data.materials) if m.name == C['armhole'][k]][0] for k in ('vest', 'shirt')]
    x0 = abs(arm.data.bones['upperarm_l'].head_local.x) - C['armhole'].get('inset', .012); zc = arm.data.bones['upperarm_l'].head_local.z - .10
    bm = bmesh.new(); bm.from_mesh(o.data)
    for sg in (1, -1):
        g_ = [f for f in bm.faces if f.material_index == vest and f.calc_center_median().z > zc]
        g_ += list({e for f in g_ for e in f.edges}) + list({v for f in g_ for v in f.verts})
        bmesh.ops.bisect_plane(bm, geom=g_, plane_co=(sg * x0, 0, 0), plane_no=(sg, 0, 0), dist=1e-5)
    n_ = 0
    for f in bm.faces:
        c_ = f.calc_center_median()
        if f.material_index == vest and abs(c_.x) > x0 and c_.z > zc: f.material_index = shirt; n_ += 1
    bm.to_mesh(o.data); bm.free(); o.data.update(); print('armhole: faces to the shirt', n_)

# ------------------------------------------------------------------ undershirt (briefs): of an inner top keep only the front faces that show in
# the outer garment's neck opening, so nothing underneath can poke through
if C.get('undershirt'):
    o = role['outfit']; jk = role['jacket']; bv = BVHTree.FromPolygons([v.co.copy() for v in jk.data.vertices], [list(p.vertices) for p in jk.data.polygons])
    mi = [i for i, m in enumerate(o.data.materials) if m.name.startswith('char_atlas')][0]; kl = np.zeros(len(o.data.polygons), bool)
    rays = [Vector((x_, -1, z_)).normalized() for x_ in (-.4, 0, .4) for z_ in (0, .5)]
    zc = arm.data.bones['spine_03'].head_local.z + C.get('undershirt_z', .13)
    for p in o.data.polygons:
        if p.material_index != mi: continue
        c_ = p.center; pts = [c_] + [o.data.vertices[i].co for i in p.vertices]
        kl[p.index] = not (p.normal.y < -.2 and abs(c_.x) < .055 and c_.z > zc and any(bv.ray_cast(q, r_, .2)[0] is None for q in pts for r_ in rays))
    kill_faces(o, kl); print('undershirt: faces killed', int(kl.sum()))

def slim_neck(outer):
    """Neck skin inside a collar: pulled toward the neck axis by a smooth amount, so it clears the cloth without creasing."""
    oo = role[outer]; bv = BVHTree.FromPolygons([v.co.copy() for v in oo.data.vertices], [list(p.vertices) for p in oo.data.polygons])
    nb = arm.data.bones['neck_01']; z0 = nb.head_local.z; vs = body.data.vertices; amt = np.zeros(len(vs)); ax = {}
    for v in vs:
        if not (z0 - .05 < v.co.z < z0 + .075) or abs(v.co.x) > .11: continue
        t_ = (v.co.z - z0) / max(1e-4, nb.tail_local.z - z0); c_ = nb.head_local.lerp(nb.tail_local, t_); r_ = Vector((v.co.x - c_.x, v.co.y - c_.y, 0)); ax[v.index] = r_
        if r_.length < 1e-4: continue
        u_ = r_.normalized(); hit = bv.ray_cast(Vector((c_.x, c_.y, v.co.z)), u_, .14)
        if hit[0] is not None:
            room = (hit[0] - Vector((c_.x, c_.y, v.co.z))).length - .006; amt[v.index] = min(.022, max(0, r_.length - room))
    nbr = [[] for _ in vs]
    for e in body.data.edges: a_, b_ = e.vertices; nbr[a_].append(b_); nbr[b_].append(a_)
    raw = amt.copy()
    for _ in range(10): amt = np.array([max(raw[i], np.mean(amt[n])) if i in ax and n else 0 for i, n in enumerate(nbr)])
    for i, r_ in ax.items():
        if amt[i] > 1e-5 and r_.length > .01: vs[i].co = vs[i].co - r_.normalized() * float(min(amt[i], r_.length * .4))
    body.data.update(); print('neck slimmed', int((amt > 1e-4).sum()), 'max', amt.max())


if C.get('slim_neck'): slim_neck(C['slim_neck'])

# ------------------------------------------------------------------ tuck (briefs): vertices of an inner mesh that would poke through the
# garment over it go 3 mm under its surface (same rule as the clipping check below)
for inner, outer in C.get('tuck', []):
    from mathutils.kdtree import KDTree
    oo = role[outer]; bv = BVHTree.FromPolygons([v.co.copy() for v in oo.data.vertices], [list(p.vertices) for p in oo.data.polygons])
    bm = bmesh.new(); bm.from_mesh(oo.data); bd = [v.co.copy() for v in bm.verts if v.is_boundary]; bm.free()
    kd = KDTree(len(bd)); [kd.insert(c, i) for i, c in enumerate(bd)]; kd.balance(); n_ = 0
    for v in role[inner].data.vertices:
        loc, nrm, idx, dist = bv.find_nearest(v.co, .025)
        if loc is None or kd.find(v.co)[2] < .015: continue
        if C.get('slim_neck') and inner == 'body' and v.co.z > arm.data.bones['neck_01'].head_local.z - .015 and abs(v.co.x) < .11: continue
        d = v.co - loc; s_ = d.dot(nrm)
        if s_ > -.003 and abs(s_) > .8 * d.length: v.co = v.co - nrm * (s_ + .003); n_ += 1
    role[inner].data.update(); print('tuck', inner, 'under', outer, n_)

# ------------------------------------------------------------------ skin weights: bone groups only, max 4 influences, normalized
bone_names = {b.name for b in arm.data.bones}
for o in role.values():
    for g in list(o.vertex_groups):
        if g.name not in bone_names: o.vertex_groups.remove(g)
    # (bpy.ops.object.vertex_group_limit_total reports FINISHED but changes nothing in the bpy module, so do it by hand)
    vgs = o.vertex_groups
    for v in o.data.vertices:
        ws = sorted([(g.weight, g.group) for g in v.groups if g.weight > 0], reverse=True)
        keep, drop = ws[:4], ws[4:]
        for _, gi in drop: vgs[gi].remove([v.index])
        for g in v.groups:
            if g.weight <= 0: vgs[g.group].remove([v.index])
        tot = sum(w for w, _ in keep)
        if tot > 0:
            for w, gi in keep: vgs[gi].add([v.index], w / tot, 'REPLACE')

# ------------------------------------------------------------------ shoes: the sole/heel must follow the foot only (MPFB copies
# calf weights onto low heel verts, which then sweep with the shin and slide on the floor while the foot is planted)
if 'shoes' in role:
    sh = role['shoes']; vgs = sh.vertex_groups
    zf = min(arm.data.bones['foot_l'].head_local.z, arm.data.bones['foot_r'].head_local.z)
    fixed = 0
    for v in sh.data.vertices:
        if v.co.z > zf - .01: continue
        ws = {vgs[g.group].name: g.weight for g in v.groups if g.weight > 0}
        calf = [n for n in ws if n.startswith('calf')]
        if not calf: continue
        side = 'l' if v.co.x > 0 else 'r'
        keep = {n: w for n, w in ws.items() if not n.startswith('calf')}
        tot = sum(keep.values())
        if tot < 1e-4: keep = {f'foot_{side}': 1.0}; tot = 1.0
        for n in calf: vgs[n].remove([v.index])
        for n, w in keep.items(): (vgs.get(n) or vgs.new(name=n)).add([v.index], w / tot, 'REPLACE')
        fixed += 1
    print('shoe verts below the ankle freed from calf weights:', fixed)


# ------------------------------------------------------------------ clipping check (rest pose): body skin poking out through a garment
# (vertex directly above the garment surface, > 1.5 mm outside, within 2 cm, >= 3 cm from collars/cuffs/hems) and inner garment through the jacket
def poke(inner, outer):
    """inner vertices > 1.5 mm outside the outer surface, directly above it, at least 3 cm from the outer's open edges
    (collars, cuffs, hems are not clipping)"""
    import bmesh
    from mathutils.bvhtree import BVHTree
    from mathutils.kdtree import KDTree
    bv = BVHTree.FromPolygons([v.co.copy() for v in outer.data.vertices], [list(p.vertices) for p in outer.data.polygons])
    bm = bmesh.new(); bm.from_mesh(outer.data)
    bd = [v.co.copy() for v in bm.verts if v.is_boundary]; bm.free()
    kd = KDTree(max(1, len(bd)))
    for i, c in enumerate(bd): kd.insert(c, i)
    kd.balance(); n = 0
    for v in inner.data.vertices:
        loc, nrm, idx, dist = bv.find_nearest(v.co, .02)
        if loc is None: continue
        d = v.co - loc; s = d.dot(nrm)
        if s > .0015 and abs(s) > .9 * d.length:
            if bd and kd.find(v.co)[2] < .03: continue
            n += 1
    return n


CLIP = {}
for r in ('outfit', 'jacket'):
    if r in role: CLIP[f'body_through_{r}'] = poke(body, role[r])
if 'jacket' in role and 'outfit' in role: CLIP['outfit_through_jacket'] = poke(role['outfit'], role['jacket'])
print('clipping', CLIP)
dg = bpy.context.evaluated_depsgraph_get()
tris = {}
for r, o in role.items():
    me = o.evaluated_get(dg).to_mesh(); me.calc_loop_triangles(); tris[r] = len(me.loop_triangles); o.evaluated_get(dg).to_mesh_clear()
mats = sorted({s.material.name for o in role.values() for s in o.material_slots if s.material})
zs = [v.co.z for v in body.data.vertices]
info = dict(name=NAME, tris_total=sum(tris.values()), tris=tris, materials=mats, n_materials=len(mats),
            bones=len(arm.data.bones), rig='MPFB game_engine (UE-style names)', height_m=round(max(zs), 3),
            assets=used_assets, phenotype=C['phenotype'], targets=C['targets'], hair_through_hat=HAIR_THROUGH_HAT, clipping=CLIP)
json.dump(info, open(f'{X.build_dir(NAME)}/build.json', 'w'), indent=1)
print(json.dumps({k: info[k] for k in ('tris_total', 'tris', 'n_materials', 'height_m', 'bones', 'hair_through_hat', 'clipping')}))
arm.name = f'{NAME}_rig'
bpy.ops.wm.save_as_mainfile(filepath=X.base_blend(NAME))
