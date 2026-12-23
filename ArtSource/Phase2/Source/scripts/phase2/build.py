"""Build an MPFB test character: MPFB human + CC0 assets, palette-recoloured textures, game_engine rig,
hidden body geometry removed. Usage: python -I build.py <Name>
Writes /home/claude/art/phase2/build/work/<Name>_base.blend and build/<Name>/tex/*.png.
Phase 2: generalised from scripts/mpfb_ingame/build_ben.py (configs in chars2.py, recolour rules in recolour2.py),
adds drop earrings, scarf shell (Dot), hair removed under hat/scarf, grey streaks, scalp darkened under the hair."""
import bpy, sys, os, json, math, addon_utils
import numpy as np
sys.path.insert(0, '/home/claude/art/scripts/mpfb'); sys.path.insert(0, '/home/claude/art/scripts/phase2')
addon_utils.enable('bl_ext.user_default.mpfb', default_set=True)
from bl_ext.user_default.mpfb.services import HumanService, TargetService
import texkit as T
import polish as PO
from chars2 import CHARS

DATA = '/root/.config/blender/5.3/extensions/.user/user_default/mpfb/data'
OUT = '/home/claude/art/phase2/build'
NAME = sys.argv[sys.argv.index('--') + 1] if '--' in sys.argv else sys.argv[1]
C = CHARS[NAME]
TEX = f'{OUT}/{NAME}/tex'; os.makedirs(TEX, exist_ok=True)
os.makedirs(f'{OUT}/work', exist_ok=True)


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
hi['hair'] = C['hair']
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
note('eyebrows', 'eyebrows', C['eyebrows']); note('eyelashes', 'eyelashes', C['eyelashes']); note('hair', 'hair', C['hair'])
for c in C['clothes']: note(c['role'], 'clothes', c['mhclo'])
used_assets.append(dict(kind='basemesh+targets+rig', asset='hm08 basemesh, targets, game_engine rig', file='(bundled in add-on)', pack='mpfb add-on data'))

# map objects by role
objs = {o.name: o for o in bpy.data.objects if o.type == 'MESH'}


def find(stem):
    for n, o in objs.items():
        if n.split('.', 1)[-1] == stem: return o
    raise KeyError(stem)


role = {'body': body, 'eyes': find('high-poly'),
        'eyebrows': find(os.path.basename(C['eyebrows']).replace('.mhclo', '')),
        'eyelashes': find(os.path.basename(C['eyelashes']).replace('.mhclo', '')),
        'hair': find(os.path.basename(C['hair']).replace('.mhclo', ''))}
for c in C['clothes']:
    role[c['role']] = find(os.path.basename(c['mhclo']).replace('.mhclo', ''))
for r, o in role.items(): o.name = f'{NAME}_{r}'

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
if C.get('hair_jitter'):
    # afro01: ~340 single fringe cards sit in neat rows with identical UVs, which reads as tiling. Shift, turn, resize each
    # card a little and mirror about half of them; sunk a few mm so mostly the curls show
    from mathutils import Matrix as _Mx, Vector as _Vc
    hme = role['hair'].data; rj = np.random.default_rng(21); huv_ = hme.uv_layers.active.data; use_ = np.zeros(len(hme.vertices), int); nj = 0
    for p in hme.polygons:
        for v in p.vertices: use_[v] += 1
    for p in hme.polygons:
        if any(use_[v] > 1 for v in p.vertices): continue
        cc = p.center.copy(); rad = (cc - _Vc(c0)).normalized(); tg = rad.orthogonal().normalized(); bt = rad.cross(tg)
        if cc.z < _ec[2] + .03: continue                                   # hairline / nape cards stay put
        J = C['hair_jitter']; ang, a_, r_ = rj.normal(0, J['turn']), rj.uniform(0, 2 * np.pi), J['shift'] * rj.random() ** .5
        Rj = _Mx.Rotation(math.radians(float(ang)), 3, rad); sc_ = float(rj.uniform(.75, 1.0)); sh_ = tg * (r_ * math.cos(a_)) + bt * (r_ * math.sin(a_)) - rad * float(rj.uniform(*J['sink']))
        for v in p.vertices: hme.vertices[v].co = cc + sh_ + Rj @ (hme.vertices[v].co - cc) * sc_
        us = np.array([huv_[l].uv[0] for l in p.loop_indices])
        if np.ptp(us) > .8:
            w_, u0_ = 1.0, 0.0; fl = rj.random() < .5      # full width: only the outer card edges fade out
            for l, u in zip(p.loop_indices, us): huv_[l].uv[0] = u0_ + w_ * ((1 - u) if fl else u)
        nj += 1
    hme.update(); print('hair cards jittered', nj)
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


# ---- painted beard: per-vertex weight from face landmarks (joint helper cubes), computed before helpers are deleted
V = np.array([v.co[:] for v in body.data.vertices])
def centroid(g):
    w = group_weights(body, g); return V[w > 0].mean(0)
BEARD_W = None
EYE_C = (centroid('joint-l-eye') + centroid('joint-r-eye')) / 2
_ew = group_weights(body, 'ears'); _EP = V[_ew > 0]
EAR_BOX = (_EP.min(0), _EP.max(0))
if C.get('beard'):
    B = C['beard']
    lipsw = group_weights(body, 'lips'); earsw = group_weights(body, 'ears')
    LP = V[lipsw > 0]; Mo = LP.mean(0); lip_top = LP[:, 2].max(); lip_bot = LP[:, 2].min()
    Eye = (centroid('joint-l-eye') + centroid('joint-r-eye')) / 2
    EP = V[earsw > 0]; ear_front = EP[:, 1].min()
    Jaw = centroid('joint-jaw')   # chin tip
    def ss(e0, e1, t): t = np.clip((t - e0) / (e1 - e0), 0, 1); return t * t * (3 - 2 * t)
    def beard_shape(x, y, z, soft=0.0, n=0.0):
        '''Coverage 0..1 at a position. soft widens the fades (m), n shifts the edges (hair-stroke noise, m).'''
        ax = np.abs(x - Mo[0]); zn = z + n
        # upper boundary: moustache line under the nose, mouth corners, cheek line up to the sideburn
        zt = np.interp(ax, [0, .012, .03, .05, .068, .09],
                       [lip_top + B.get('mous', .014), lip_top + B.get('mous', .014) - .002, lip_top + .004, Mo[2] + .03, Eye[2] - .02, Eye[2] - .01])
        sm = soft * np.clip((ax - .02) / .03, .25, 1)          # the moustache keeps a tighter edge than the cheeks
        up = 1 - ss(zt - .006 - sm, zt + .003 + .4 * sm, zn)
        nk = lip_bot - B.get('neck', .085)
        lo = ss(nk - .3 * soft, nk + .02 + soft, z - n)
        back = ear_front - 1.0 * soft / .010 * .35 * np.clip(Mo[2] + .02 - z, 0, .07)     # the edge runs forward down the jaw
        fb = 1 - ss(back - 1.2 * soft, back + .010, y + n)
        head = (z > lip_bot - .14).astype(float)
        th_ = Jaw[1] + B.get('throat', .04)
        under = 1 - ss(th_ - soft, th_ + .015 + soft * .5, y + n)
        cut = ss(Jaw[2] + .01 - .001 - soft, Jaw[2] + .01 + soft * .01, z)       # below the jaw the throat limit applies
        return up * lo * fb * head * (under * (1 - cut) + cut)
    BEARD_W = beard_shape(V[:, 0], V[:, 1], V[:, 2])
    LIPK = np.ones(len(V))
    # keep lips clean: zero within ~2.5 mm of any lips vertex (lips themselves included)
    cand = np.nonzero(BEARD_W > 0)[0]
    # the MH 'lips' group also covers the skin ring around the mouth; keep only its inner (red-lip) part
    lc_, lh_ = LP.mean(0), (LP.max(0) - LP.min(0)) / 2
    LPi = LP[(np.abs(LP[:, 0] - lc_[0]) < .8 * lh_[0]) & (np.abs(LP[:, 2] - lc_[2]) < .62 * lh_[2])]
    if len(LPi) and len(cand):
        d = np.sqrt(((V[cand][:, None, :] - LPi[None, :, :]) ** 2).sum(-1)).min(1)
        LIPK[cand] = ss(.0006, .0028, d)
    LIPK *= (earsw <= 0)
    BEARD_W *= LIPK
    # store as a vertex group to rasterize later (survives vertex deletion)
    vg = body.vertex_groups.new(name='paint_beard')
    for i in np.nonzero(BEARD_W > .001)[0]: vg.add([int(i)], float(BEARD_W[i]), 'REPLACE')
    vg = body.vertex_groups.new(name='paint_lipk')
    for i in np.nonzero(LIPK > .001)[0]: vg.add([int(i)], float(LIPK[i]), 'REPLACE')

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
BEARD_MASK = None
if C.get('beard'):
    # evaluated per texel on interpolated positions (per-face values gave stair-stepped edges)
    _A = np.c_[np.array([v.co[:] for v in body.data.vertices]), group_weights(body, 'paint_lipk')]
    _P, _cov = PO.attr_raster(body, _A.astype(np.float32), 2048)
    STRAND = np.clip(PO.strand_noise(_P, _ey := float(EYE_C[1]) + .07), -2.2, 2.2)
    BS = C['beard'].get('soft', .010)
    BEARD_MASK = beard_shape(_P[..., 0], _P[..., 1], _P[..., 2], BS, STRAND * C['beard'].get('fray', .0022)) * _P[..., 3] * _cov
    BEARD_MASK = T.blur(BEARD_MASK.astype(np.float32), 1.2)
# ---- scalp under the hair: darken the skin texels the hair cards sit on (gaps between cards read dark, not skin)
SCALP_MASK = None
if not C.get('no_scalp_tint'):
    from mathutils.bvhtree import BVHTree
    from mathutils import Vector
    hair = role['hair']
    hb = BVHTree.FromPolygons([v.co.copy() for v in hair.data.vertices], [list(p.vertices) for p in hair.data.polygons])
    Vb = np.array([v.co[:] for v in body.data.vertices]); Nb = np.array([v.normal[:] for v in body.data.vertices])
    hw_ = group_weights(body, 'head') + group_weights(body, 'neck_01')
    # only above the brow line, or behind the ear front (sideburns / nape), never on the face
    cand = np.nonzero((hw_ > .3) & ((Vb[:, 2] > EYE_C[2] + C.get('scalp_zmin', .035)) | ((Vb[:, 1] > EAR_BOX[0][1] + .005) & (Vb[:, 2] > EAR_BOX[0][2] - .03))))[0]
    sw = np.zeros(len(Vb), np.float32)
    for i in cand:
        R_ = C.get('scalp_reach', .03)
        loc, nrm, idx, dist = hb.find_nearest(Vector(Vb[i]), R_)
        if loc is None: continue
        if (np.array(loc) - Vb[i]) @ Nb[i] > -.003:
            sw[i] = 1.0 - max(0.0, (dist - .012) / (R_ - .012))
    uvl = body.data.uv_layers.active.data
    from PIL import Image as _I, ImageDraw as _D
    im = _I.new('L', (2048, 2048), 0); dr = _D.Draw(im)
    for p in body.data.polygons:
        f = sw[list(p.vertices)].mean()
        if f > .02: dr.polygon([(uvl[li].uv[0] * 2048, (1 - uvl[li].uv[1]) * 2048) for li in p.loop_indices], fill=int(f * 255))
    SCALP_MASK = T.blur(np.asarray(im).astype(np.float32) / 255, 6)
    print('scalp verts under hair', int((sw > .5).sum()))
# drop helper/joint/delete groups (not needed in engine)
for g in list(body.vertex_groups):
    if g.name.startswith(('helper', 'joint', 'Delete.', 'paint_')) or g.name in ('body', 'HelperGeometry', 'JointCubes'):
        body.vertex_groups.remove(g)

# per-clothes optional face deletion by texture region (e.g. drop skirt part of a suit)
custom_labels = {}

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


def tex_for(obj_role, sub, rel):
    mh = asset_path(sub, rel)
    mat = mhclo_material(mh) if rel.endswith('.mhclo') else mh
    return mat


# --- skin
skin_mhmat = asset_path('skins', C['skin'])
src = tex_of(skin_mhmat)
a = T.load(src, 2048)
a = T.smooth_detail(a, C.get('skin_smooth_r', 3), C.get('skin_smooth', .45))
# match the mean albedo over the head/face texels only (what the player sees; skin atlases have large unused areas)
uvl_ = body.data.uv_layers.active.data
hw = group_weights(body, 'head')
# face only (in front of the ears, brow to chin): MH scalps/necks carry painted hair and shading that skewed the mean
_Vf = np.array([v.co[:] for v in body.data.vertices])
def _face(p):
    c = _Vf[list(p.vertices)].mean(0)
    return hw[list(p.vertices)].mean() > .5 and c[1] < EAR_BOX[0][1] - .005 and EYE_C[2] - .11 < c[2] < EYE_C[2] + .045
_sel = (lambda p: hw[list(p.vertices)].mean() > .5) if C.get('match_region') == 'head' else _face   # Ben: as shipped
polys_ = [[tuple(uvl_[li].uv) for li in p.loop_indices] for p in body.data.polygons if _sel(p)]
reg = T.raster_masks(polys_, np.zeros(len(polys_), int), 2048, pad=0)[0] > .5
a = T.match_mean(a, C['skin_hex'], reg)
if C.get('skin_sat'): a = T.saturate(a, C['skin_sat'])
if C.get('forehead'):
    # pull the forehead's broad luminance toward the face colour (k = share of the ratio removed, gain = target level)
    FH = C['forehead']; _Pf, _cf = PO.attr_raster(body, np.array([v.co[:] for v in body.data.vertices], np.float32), 2048)
    lin = T.to_lin(a[..., :3]); lf = np.maximum(T.blur(T.lum(lin), 40), 1e-3)
    wf = PO.ss(EYE_C[2] + .008, EYE_C[2] + .035, _Pf[..., 2]) * (1 - PO.ss(EAR_BOX[0][1] - .03, EAR_BOX[0][1], _Pf[..., 1])) * _cf
    want = T.lum(T.to_lin(T.hexrgb(C['skin_hex']))) * FH['gain']
    print('forehead level before', round(float((lf * wf).sum() / wf.sum()), 3), 'target', round(float(want), 3))
    kf = np.clip((want / lf) ** FH['k'], .5, 1.15); kf = T.blur((1 + (kf - 1) * wf).astype(np.float32), 8)
    a[..., :3] = T.to_srgb(lin * kf[..., None] ** np.array([.8, 1.05, 1.2]))
if BEARD_MASK is not None:
    B = C['beard']; rng = np.random.default_rng(7)
    n1 = T.blur(rng.random((2048, 2048)).astype(np.float32), 1.2); n1 = (n1 - n1.mean()) / (n1.std() + 1e-6)
    n2 = T.blur(rng.random((2048, 2048)).astype(np.float32), 6); n2 = (n2 - n2.mean()) / (n2.std() + 1e-6)
    core = np.clip(BEARD_MASK * 1.25, 0, 1)
    core = np.clip(core + 1.1 * core * (1 - core) * STRAND, 0, 1)          # single hairs thin out through the fade
    # noise only breaks up the edge; the core is fully covered (beard colour is ~30x darker than skin, so any gap shows)
    dens = np.clip(core * B.get('density', 1.0), 0, 1)
    # soft stubble shadow around the beard so its edge fades into the skin (the source skin is pale around the mouth)
    stub = np.clip(T.blur(BEARD_MASK, B.get('stubble_r', 14)) * 1.6, 0, 1) * B.get('stubble', .35)
    dens = np.maximum(dens, stub * np.clip(1 + .3 * n1, 0, 2))
    BEARD_DENS = dens
    bc = T.to_lin(T.hexrgb(B['hex'])); lin = T.to_lin(a[..., :3])
    n0 = rng.standard_normal((2048, 2048)).astype(np.float32)
    var = np.clip(1 + .55 * n0 + .12 * n1, .25, 2.2)[..., None]
    # in the fade/stubble zone darken the skin's own hue instead of mixing grey (grey mixing read as a pale halo)
    cw = core[..., None]
    col = (bc[None, None, :] * var) * cw + (lin * .38 * var) * (1 - cw)
    lin = lin * (1 - dens[..., None]) + col * dens[..., None]
    a[..., :3] = T.to_srgb(lin)
    T.save(np.dstack([BEARD_MASK] * 3 + [np.ones_like(BEARD_MASK)]), f'{OUT}/work/dbg_{NAME}_beardmask.png', alpha=False)
if SCALP_MASK is not None:
    hl = T.to_lin(T.hexrgb(C.get('scalp_hex', C['hair_hex']))) * .8
    lin = T.to_lin(a[..., :3]); m = np.clip(SCALP_MASK * 1.3, 0, 1)[..., None] * C.get('scalp_tint', .85)
    a[..., :3] = T.to_srgb(lin * (1 - m) + (hl[None, None] * .6 + lin * .25) * m)
a[..., 3] = 1
p_skin = f'{TEX}/T_{NAME}_Skin_D.png'; T.save(a, p_skin, alpha=False)
p_skin_n = None
if BEARD_MASK is not None:
    # tangent-space normal map: short-hair grain inside the beard only (OpenGL green-up)
    Hh = T.blur(n0, 1.0) * .5
    gy, gx = np.gradient(Hh)
    k = 2.5 * BEARD_DENS          # grain strength fades with coverage (no rim at the beard edge)
    nx, ny, nz = -gx * k, gy * k, np.ones_like(Hh)
    ln = np.sqrt(nx * nx + ny * ny + nz * nz)
    nm = np.dstack([nx / ln * .5 + .5, ny / ln * .5 + .5, nz / ln * .5 + .5, np.ones_like(Hh)])
    p_skin_n = f'{TEX}/T_{NAME}_Skin_N.png'; T.save(nm, p_skin_n, alpha=False)
assign(body, make_mat(f'M_{NAME}_Skin', p_skin, normal=p_skin_n, rough=.55, sss=C.get('sss', .15), spec=.45))

# --- eyes (texture recolour iris toward warm brown)
eye_tex = tex_of(asset_path('eyes', 'materials/brown.mhmat'))
a = T.load(eye_tex)
if C.get('iris_hex'):
    h, s, v = T.hsv(a)
    iris = (s > .25) & (v < .85)
    a = T.recolor(a, iris.astype(np.float32), C['iris_hex'], detail=.9)
if C.get('iris_scale'): a = T.enlarge_iris(a, C['iris_scale'])
p_eye = f'{TEX}/T_{NAME}_Eyes_D.png'; T.save(a, p_eye)
assign(role['eyes'], make_mat(f'M_{NAME}_Eyes', p_eye, rough=.22, spec=.35, alpha=True))

# --- brows + lashes atlas (1024x1024: top half brows, bottom half lashes)
bt = tex_of(mhclo_material(asset_path('eyebrows', C['eyebrows'])))
lt = tex_of(mhclo_material(asset_path('eyelashes', C['eyelashes'])))
ab = T.load(bt, 1024); al = T.load(lt, 1024)
ab_ = T.recolor(ab, (ab[..., 3] > .01).astype(np.float32), C['brow_hex'], detail=.6)
al_ = T.recolor(al, (al[..., 3] > .01).astype(np.float32), '1A1514', detail=.3)
ab_[..., 3] = np.clip(ab[..., 3] * C.get('brow_alpha', 1.0), 0, 1)
atlas = np.zeros((2048, 1024, 4), np.float32); atlas[:1024] = ab_; atlas[1024:] = al_
from PIL import Image
Image.fromarray((np.clip(atlas, 0, 1) * 255).astype(np.uint8), 'RGBA').save(f'{TEX}/T_{NAME}_BrowLash_D.png')


if C.get('hairline'):
    # Dot: a strip of fine hair in the right half of the brow/lash atlas (masked slot, so no new material)
    wide = np.zeros((2048, 2048, 4), np.float32); wide[:, :1024] = atlas
    wide[:1024, 1024:] = PO.hair_strip_texture(1024, 1024, C['hair_hex'], C.get('hair_grey', 0))
    Image.fromarray((np.clip(wide, 0, 1) * 255).astype(np.uint8), 'RGBA').save(f'{TEX}/T_{NAME}_BrowLash_D.png')


def remap_uv(obj, v0):
    uvl = obj.data.uv_layers.active.data
    for l in uvl:
        u, v = l.uv; l.uv = (u * (.5 if C.get('hairline') else 1), v * .5 + v0)


remap_uv(role['eyebrows'], .5); remap_uv(role['eyelashes'], 0.0)
m_bl = make_mat(f'M_{NAME}_BrowLash', f'{TEX}/T_{NAME}_BrowLash_D.png', rough=.8, alpha=True, spec=.2)
assign(role['eyebrows'], m_bl); assign(role['eyelashes'], m_bl)

# --- hair
hmat = mhclo_material(asset_path('hair', C['hair']))
a = T.load(tex_of(hmat), 2048)
mask = (a[..., 3] > .02).astype(np.float32)
a = T.recolor(a, mask, C['hair_hex'], detail=C.get('hair_detail', .85), gain=C.get('hair_gain', 1.0), maxr=C.get('hair_maxr', 1.6))
if C.get('hair_grey'):
    # salt-and-pepper: streak noise along the texture's strand direction (vertical in MH hair atlases)
    rng = np.random.default_rng(3); H_ = a.shape[0]
    n = rng.random((H_, H_)).astype(np.float32); n = T._box1(T._box1(n, 1, 1), 18, 0)
    n = (n - n.mean()) / (n.std() + 1e-6)
    g = np.clip((n - .2) * 1.5, 0, 1)[..., None] * C['hair_grey'] * 2
    grey = T.to_lin(T.hexrgb('9A938C'))
    lin = T.to_lin(a[..., :3]); a[..., :3] = T.to_srgb(lin * (1 - g) + grey[None, None] * g * (lin.mean(-1, keepdims=True) / max(T.to_lin(T.hexrgb(C['hair_hex'])).mean(), 1e-4)) ** .5)
if C.get('hair_curl'):
    # the source has a repeating grid of dark blotches: divide its broad shading out, then add aperiodic curls + clumps
    HC_ = C['hair_curl']; lin = T.to_lin(a[..., :3]); L_ = T.lum(lin); op_ = (a[..., 3] > .3).astype(np.float32)
    for r_ in HC_['flatten']:
        lf = T.blur(L_ * op_, r_) / np.maximum(T.blur(op_, r_), 1e-3); L_ = L_ / np.maximum(lf, 1e-4)
    L_ = np.clip(L_, .2, 2.0) ** HC_.get('keep', .6)
    cn = PO.curl_noise(a.shape[0]); clump = PO.norm_noise(np.random.default_rng(9), a.shape[:2], [(45, 0), (45, 1)])
    L_ = L_ * np.clip(1 + HC_['curl'] * cn + .10 * clump, .3, 2.0)
    a[..., :3] = T.to_srgb(T.to_lin(T.hexrgb(C['hair_hex']))[None, None] * HC_.get('gain', 1.0) * L_[..., None])
p_hair = f'{TEX}/T_{NAME}_Hair_D.png'; T.save(a, p_hair)
hn = tex_of(hmat, 'normalmapTexture')
assign(role['hair'], make_mat(f'M_{NAME}_Hair', p_hair, normal=hn, rough=C.get('hair_rough', .6), alpha=True, spec=.3))

# --- clothes
import recolour as RC
import recolour2 as RC2
def normal_of(mm):
    n = tex_of(mm, 'normalmapTexture') or tex_of(mm, 'normalTexture')
    if n: return n
    b = tex_of(mm, 'bumpTexture')
    return b if b and 'norm' in os.path.basename(b).lower() else None
for c in C['clothes']:
    obj = role[c['role']]
    mm = mhclo_material(asset_path('clothes', c['mhclo']))
    d = tex_of(mm); n = normal_of(mm)
    if c.get('alt_mhmat'):
        mm2 = asset_path('clothes', c['alt_mhmat']); d = tex_of(mm2) or d
    size = min(2048, max(Image.open(d).size))
    a = T.load(d, size)
    fn = getattr(RC2, c['recolour'], None) or getattr(RC, c['recolour'])
    a, kill_faces = fn(obj, a, c)
    if kill_faces is not None and kill_faces.any():
        import bmesh
        bm = bmesh.new(); bm.from_mesh(obj.data); bm.faces.ensure_lookup_table()
        bmesh.ops.delete(bm, geom=[bm.faces[i] for i in np.nonzero(kill_faces)[0]], context='FACES')
        bm.to_mesh(obj.data); bm.free()
    if c.get('skirt'):
        nn = f'{TEX}/T_{NAME}_{c["role"].capitalize()}_N.png'; a = PO.paint_dot(a, n, nn); n = nn
    p = f'{TEX}/T_{NAME}_{c["role"].capitalize()}_D.png'; T.save(a, p, alpha=c.get('alpha', False))
    mat = make_mat(f'M_{NAME}_{c["role"].capitalize()}', p, normal=n, rough=c.get('rough', .8), alpha=c.get('alpha', False),
                   spec=c.get('spec', .4), normal_strength=c.get('normal_strength', 1.0), metal=c.get('metal', 0.0))
    assign(obj, mat)
    if c.get('skirt'): PO.dot_skirt(obj, arm, c['skirt'])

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
    if C.get('hat_hair_front') is not None:      # scraps of the fringe left on the forehead under the brim
        yf = EAR_BOX[0][1] - C['hat_hair_front']; ks = set(kill_v); kill_v += [v for v in bm.verts if v.co.y < yf and abs(v.co.x) < .056 and v not in ks]
    bmesh.ops.delete(bm, geom=kill_v, context='VERTS')
    bm.to_mesh(hair.data); bm.free(); hair.data.update()
    print('under hat: hair verts clamped to band', len(newco), 'deleted', len(kill_v), 'left', len(hair.data.vertices))

# ------------------------------------------------------------------ headscarf (Dot): a cloth cap over the scalp + hair, ears free
if C.get('scarf'):
    SC = C['scarf']
    from mathutils.kdtree import KDTree
    Vb = np.array([v.co[:] for v in body.data.vertices])
    bb = BVHTree.FromPolygons([v.co.copy() for v in body.data.vertices], [list(p.vertices) for p in body.data.polygons])
    hw_ = group_weights(body, 'head')
    ylo, yhi = Vb[hw_ > .5, 1].min(), Vb[hw_ > .5, 1].max()          # face front (-Y) .. back of head
    e0, e1 = EAR_BOX
    def line_z(y):   # kerchief edge: forehead hairline -> above the ears -> under the occiput at the nape
        return float(np.interp(y, [ylo, e0[1] - .015, (e0[1] + e1[1]) / 2, e1[1] + .01, yhi],
                               [EYE_C[2] + SC.get('front', .05), EYE_C[2] + SC.get('temple', .042), e1[2] + .008, e1[2] - .01, e0[2] - .015]))
    cen = Vector((0, (e0[1] + e1[1]) / 2, EYE_C[2] + .02))
    hair = role['hair']; Hc = np.array([v.co[:] for v in hair.data.vertices])
    hk = KDTree(len(Hc))
    for j, hv in enumerate(Hc): hk.insert(hv, j)
    hk.balance()
    NT, NP = SC.get('grid', (56, 16))
    def surf(th, ph):
        d = Vector((math.sin(ph) * math.cos(th), math.sin(ph) * math.sin(th), math.cos(ph)))
        loc, nrm, idx, dist = bb.ray_cast(cen + d * .4, -d, .5)
        return (loc, nrm) if loc is not None else (cen + d * .09, d)
    grid = []          # rows from top to the edge, each NT points (position on scalp, normal)
    phb = []
    for t in range(NT):
        th = 2 * math.pi * t / NT
        lo, hi = .05, 2.6
        for _ in range(22):                                       # bisection: first polar angle under the edge line
            mid = (lo + hi) / 2; loc, n_ = surf(th, mid)
            if loc.z > line_z(loc.y): lo = mid
            else: hi = mid
        phb.append(lo)
    for r in range(1, NP + 1):
        row = []
        for t in range(NT):
            th = 2 * math.pi * t / NT; row.append(surf(th, phb[t] * (1 - (1 - r / NP) ** 1.25)))     # rows tighten toward the edge
        grid.append(row)
    top = surf(0, 0)
    # thickness: how far the hair stands off the scalp near each point, + cloth ease; smoothed over the grid
    off = np.zeros((NP, NT), np.float32)
    for r in range(NP):
        for t in range(NT):
            loc, n_ = grid[r][t]; m = SC.get('min_off', .009)
            for co, j, dd in hk.find_range(loc, .035):
                m = max(m, (Vector(co) - loc).dot(n_) + .005)
            off[r, t] = min(m, .05)
    # a little extra volume at the back of the crown (hair gathered under the scarf)
    for r in range(NP):
        for t in range(NT):
            loc, n_ = grid[r][t]
            off[r, t] += SC.get('bun', .012) * math.exp(-(((loc.y - (yhi - .03)) / .05) ** 2 + ((loc.z - (EYE_C[2] + .03)) / .06) ** 2))
    for it in range(6):
        o2 = off.copy()
        o2[1:-1] = (off[:-2] + off[2:] + np.roll(off, 1, 1)[1:-1] + np.roll(off, -1, 1)[1:-1] + off[1:-1] * 2) / 6
        off = np.maximum(o2, off * .85)
    if SC.get('folds'):
        FO = SC['folds']; PG = np.array([[grid[r][t][0][:] for t in range(NT)] for r in range(NP)])
        # distance to the edge along each column: the cloth lies close to the head there and lifts over the hair further up
        seg = np.linalg.norm(np.diff(PG, axis=0), axis=2); de = np.concatenate([np.cumsum(seg[::-1], 0)[::-1], np.zeros((1, NT))])
        lift = PO.ss(0, FO.get('rise', .055), de)
        off = FO['edge'] + (off - FO['edge']) * lift
        off += FO['band'] * np.exp(-((de - .017) / .008) ** 2)                      # soft rolled fold along the front edge
        # folds radiate from the knot: azimuth about the knot direction, rounded ridges with tight valleys between
        tk = int(np.argmax(PG[NP - 1, :, 1])); U = PG - np.array(cen[:]); U /= np.linalg.norm(U, axis=2, keepdims=True)
        kd_ = U[NP - 1, tk]; e1_ = np.array([1., 0, 0]); e2_ = np.cross(kd_, e1_); e2_ /= np.linalg.norm(e2_)
        dl = np.arccos(np.clip(U @ kd_, -1, 1)); al_ = np.arctan2(U @ e2_, U @ e1_)
        ph_ = FO['n'] / 2 * al_ + .55 * np.sin(3 * al_ + .7) + .35 * np.sin(5 * al_ + 2.1 + dl) + .25 * np.sin(2.3 * dl)
        rid = np.abs(np.sin(ph_)) ** .65 - .68
        amp = FO['amp'] * (.75 + .35 * np.sin(4 * al_ + 1.3)) * (.38 + .62 * np.exp(-(dl / 1.0) ** 2)) * PO.ss(.0, .25, dl) * (.30 + .70 * PO.ss(0, .03, de))
        rid2 = np.sin(FO['n'] * 1.7 * al_ + 1.1 + 1.5 * np.sin(dl * 2.2)) * .22          # finer creases near the knot
        off = np.maximum(off + amp * (rid + rid2 * np.exp(-(dl / .8) ** 2)), FO['edge'] * .8)
        FOLD_SHADE = 1.06 - .62 * np.clip(1 - np.abs(np.sin(ph_)) * 1.9, 0, 1) ** 1.3 * np.clip(amp / FO['amp'] * 1.5, 0, 1) - .10 * np.clip(-rid2 / .22, 0, 1) * np.exp(-(dl / .8) ** 2)
        FOLD_SHADE *= 1 - .22 * np.exp(-((de - .030) / .005) ** 2) - .25 * np.exp(-(dl / .18) ** 2)
        # pulled in where everything is gathered
        off -= .006 * np.exp(-(dl / .16) ** 2)
        off = off.astype(np.float32)
    sbm = bmesh.new()
    pole = sbm.verts.new(top[0] + top[1] * float(off[0].mean()))
    rows = [[sbm.verts.new(grid[r][t][0] + grid[r][t][1] * float(off[r, t])) for t in range(NT)] for r in range(NP)]
    for t in range(NT): sbm.faces.new((pole, rows[0][t], rows[0][(t + 1) % NT]))
    for r in range(NP - 1):
        for t in range(NT):
            sbm.faces.new((rows[r][t], rows[r + 1][t], rows[r + 1][(t + 1) % NT], rows[r][(t + 1) % NT]))
    # turned-under hem: one ring 6 mm in toward the scalp
    hem = [sbm.verts.new(grid[NP - 1][t][0] + grid[NP - 1][t][1] * max(.0008, float(off[NP - 1, t]) - SC.get('hem', .006)) - Vector((0, 0, SC.get('hem', .006) / 3))) for t in range(NT)]
    for t in range(NT): sbm.faces.new((rows[NP - 1][t], hem[t], hem[(t + 1) % NT], rows[NP - 1][(t + 1) % NT]))
    sbm.normal_update()
    sbm.faces.ensure_lookup_table()
    outward = sum((f.calc_center_median() - cen).dot(f.normal) for f in sbm.faces)
    if outward < 0: bmesh.ops.reverse_faces(sbm, faces=list(sbm.faces))
    # knot at the nape + two short tails
    tb = int(np.argmax([grid[NP - 1][t][0].y for t in range(NT)]))
    kp, kn = grid[NP - 1][tb]
    kc = kp + kn * (float(off[NP - 1, tb]) + .012) + Vector((0, 0, .005))
    r_ = bmesh.ops.create_uvsphere(sbm, u_segments=20, v_segments=10, radius=1)
    for v in r_['verts']:                                            # wrapped knot: a flattened ball with cloth creases
        d_ = v.co.normalized(); k_ = 1 + .10 * abs(math.sin(4.0 * math.atan2(d_.z, d_.x) + 2.2 * d_.y)) - .05
        v.co = kc + Vector((d_.x * .024 * k_, d_.y * .015 * k_, d_.z * .017 * k_))
    def leaf(sgn, L_, w_, out_, turn):
        # cloth tail: narrow at the knot, widening, cut on the diagonal, with a lengthwise fold and a slight curl
        nr, nc = 7, 5; g_ = []
        for side_ in (1, -1):
            for i in range(nr):
                k = i / (nr - 1); wd = w_ * (.30 + .70 * k ** .7)
                for j in range(nc):
                    q = j / (nc - 1) - .5
                    fold_ = .0045 * math.cos(q * 2 * math.pi * 1.2) * (1 - .4 * k) + side_ * .0012
                    dn = L_ * k + .012 * k * k * k * (q * 2) * sgn
                    g_.append(sbm.verts.new(kc + Vector((sgn * (.010 + out_ * k) + q * wd, .009 + turn * math.sin(k * 2.4) + fold_, -.006 - dn))))
        n_ = nr * nc
        for i in range(nr - 1):
            for j in range(nc - 1):
                a0, a1, a2, a3 = i * nc + j, i * nc + j + 1, (i + 1) * nc + j + 1, (i + 1) * nc + j
                sbm.faces.new([g_[x_] for x_ in (a3, a2, a1, a0)]); sbm.faces.new([g_[n_ + x_] for x_ in (a0, a1, a2, a3)])
        rim = [(0, j) for j in range(nc)] + [(i, nc - 1) for i in range(1, nr)] + [(nr - 1, j) for j in range(nc - 2, -1, -1)] + [(i, 0) for i in range(nr - 2, 0, -1)]
        for (i0, j0), (i1, j1) in zip(rim, rim[1:] + rim[:1]):
            sbm.faces.new((g_[i0 * nc + j0], g_[i1 * nc + j1], g_[n_ + i1 * nc + j1], g_[n_ + i0 * nc + j0]))
    leaf(1, .070, .036, .020, .010); leaf(-1, .058, .034, .026, .006)
    sbm.normal_update()
    sme = bpy.data.meshes.new(f'{NAME}_scarf'); sbm.to_mesh(sme); sbm.free()
    sme.uv_layers.new(name='UVMap')
    so = bpy.data.objects.new(f'{NAME}_scarf', sme); bpy.context.scene.collection.objects.link(so)
    for p_ in sme.polygons: p_.use_smooth = True
    so.parent = arm
    kd2 = KDTree(len(Vb))
    for i, v in enumerate(Vb): kd2.insert(v, i)
    kd2.balance()
    for v in sme.vertices:
        co, i, d = kd2.find(v.co)
        for g in body.data.vertices[i].groups:
            gn = body.vertex_groups[g.group].name
            if gn in arm.data.bones and g.weight > .01:
                vg = so.vertex_groups.get(gn) or so.vertex_groups.new(name=gn)
                vg.add([v.index], g.weight, 'REPLACE')
    md = so.modifiers.new('Armature', 'ARMATURE'); md.object = arm
    if C.get('hairline'):
        # a little hair in front of the scarf, at the temples and the nape: a thin shell from under the edge to the hairline
        HL = C['hairline']; NH, NRH = 112, 6
        def hair_z(y):
            return float(np.interp(y, [ylo, e0[1] - .055, e0[1] - .022, e0[1] - .008, e0[1] - .002, e1[1] + .004, e1[1] + .014, yhi],
                                   [EYE_C[2] + HL['front'], EYE_C[2] + HL['front'] - .004, EYE_C[2] + .018, EYE_C[2] - HL['burn'], line_z(e0[1]) - .001, line_z(e1[1]) - .001, e0[2] + .005, e0[2] - HL['nape']]))
        def edge_phi(th, fz):
            lo, hi = .05, 2.6
            for _ in range(22):
                mid = (lo + hi) / 2; loc, n_ = surf(th, mid)
                if loc.z > fz(loc.y): lo = mid
                else: hi = mid
            return lo
        hv, hf, huv = [], [], []
        for layer in (0, 1):
            cols = []
            for t in range(NH):
                th = 2 * math.pi * (t + .5 * layer) / NH; p0 = edge_phi(th, line_z); p1 = edge_phi(th, hair_z)
                loc, _n = surf(th, p0)
                if p1 - p0 < .02 or (e0[1] - .001 < loc.y < e1[1] + .002): cols.append(None); continue
                p1 = p0 + (p1 - p0) * (1.0 if layer == 0 else .72); ps = p0 - .12; col = []
                fr = abs(((th + math.pi / 2 + math.pi) % (2 * math.pi)) - math.pi) / math.pi           # 0 front .. 1 back
                for r in range(NRH):
                    k = r / (NRH - 1); loc, n_ = surf(th, ps + (p1 - ps) * k)
                    o_ = float(np.interp(k, [0, .35, .6, 1], [.0012, .0026, .0046 if layer == 0 else .0062, .0008 if layer == 0 else .003]))
                    hv.append(tuple(loc + n_ * o_)); huv.append((.5 + .5 * min(.995, max(.005, fr * .97 + .012 * layer + .045 * k)), 1 - .5 * (.02 + .96 * k)))
                    col.append(len(hv) - 1)
                cols.append(col)
            for t in range(NH):
                a_, b_ = cols[t], cols[(t + 1) % NH]
                if a_ and b_:
                    for r in range(NRH - 1): hf.append((a_[r], a_[r + 1], b_[r + 1], b_[r]))
        hm = bpy.data.meshes.new(f'{NAME}_hairline'); hm.from_pydata(hv, [], hf); lay = hm.uv_layers.new(name='UVMap')
        for p_ in hm.polygons:
            p_.use_smooth = True
            for li in p_.loop_indices: lay.data[li].uv = huv[hm.loops[li].vertex_index]
        ho = bpy.data.objects.new(f'{NAME}_hairline', hm); bpy.context.scene.collection.objects.link(ho); ho.parent = arm
        vg = ho.vertex_groups.new(name='head')
        for v in hm.vertices:
            co, i, d = kd2.find(v.co)
            for g in body.data.vertices[i].groups:
                gn = body.vertex_groups[g.group].name
                if gn in arm.data.bones and g.weight > .01: (ho.vertex_groups.get(gn) or ho.vertex_groups.new(name=gn)).add([v.index], g.weight, 'REPLACE')
        md = ho.modifiers.new('Armature', 'ARMATURE'); md.object = arm
        assign(ho, m_bl); role['hairline'] = ho
        used_assets.append(dict(kind='hairline', asset='modelled in script (thin hair shell at the scarf edge, painted strands in the brow/lash atlas)', file='-', pack='own'))
        print('hairline tris', 2 * len(hf))
    if SC.get('folds'):
        # cloth colour with baked fold shading: lower right quarter of the brow/lash atlas (u = around, v = crown -> edge)
        pth = f'{TEX}/T_{NAME}_BrowLash_D.png'; at = np.asarray(Image.open(pth)).copy()
        at[1024:, 1024:] = (np.clip(PO.scarf_texture(1024, FOLD_SHADE, 'C2493C'), 0, 1) * 255).astype(np.uint8); Image.fromarray(at, 'RGBA').save(pth)
        for im_ in bpy.data.images:
            if im_.filepath and bpy.path.abspath(im_.filepath) == pth: im_.reload()
        ncap = 1 + (NP + 1) * NT; lay = sme.uv_layers.active.data
        for p_ in sme.polygons:
            ids = [sme.loops[l].vertex_index for l in p_.loop_indices]
            if max(ids) < ncap:
                tt = [((i - 1) % NT) for i in ids]; big = max(t_ for i, t_ in zip(ids, tt) if i)
                rr = [0 if i == 0 else min((i - 1) // NT + 1, NP) / NP for i in ids]
                tt = [big if i == 0 else (t_ + NT if big - t_ > NT / 2 else t_) for i, t_ in zip(ids, tt)]
                for l, t_, r_ in zip(p_.loop_indices, tt, rr): lay[l].uv = (.5 + .5 * min(t_ / NT, .999), .5 - .5 * (.002 + r_ * (15 / 16 - .006)))
            else:
                for l, i in zip(p_.loop_indices, ids):
                    v_ = sme.vertices[i].co; lay[l].uv = (.75 + v_.x * 2, .5 * (.032 + .2 * ((v_.z - kc.z) % .1)))
    red = np.ones((8, 8, 4), np.float32); red[..., :3] = T.hexrgb('C2493C')
    T.save(red, f'{TEX}/T_{NAME}_Scarf_D.png', alpha=False)
    assign(so, make_mat(f'M_{NAME}_Scarf', f'{TEX}/T_{NAME}_Scarf_D.png', rough=.9))
    if SC.get('folds'): assign(so, m_bl)
    role['scarf'] = so
    used_assets.append(dict(kind='headscarf', asset='modelled in script (cap ray-projected on the scalp over the hair volume, hem, knot, tails)', file='-', pack='own'))
    if SC.get('drop_hair', True):
        # the scarf hides the hair mesh; the hairline/temples are painted on the skin (scalp tint), so drop the mesh
        bpy.data.objects.remove(role.pop('hair'), do_unlink=True)
        print('hair mesh dropped (under the scarf; hairline painted into the skin)')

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

# ------------------------------------------------------------------ stats + save
dg = bpy.context.evaluated_depsgraph_get()
tris = {}
for r, o in role.items():
    me = o.evaluated_get(dg).to_mesh(); me.calc_loop_triangles(); tris[r] = len(me.loop_triangles); o.evaluated_get(dg).to_mesh_clear()
mats = sorted({s.material.name for o in role.values() for s in o.material_slots if s.material})
h = max((arm.matrix_world @ v.co).z for v in []) if False else None
zs = [(o.matrix_world @ v.co).z for v in body.data.vertices for o in [body]]
info = dict(name=NAME, tris_total=sum(tris.values()), tris=tris, materials=mats, n_materials=len(mats),
            bones=len(arm.data.bones), rig='MPFB game_engine (UE-style names)', height_m=round(max(zs), 3),
            assets=used_assets, phenotype=C['phenotype'], targets=C['targets'])
json.dump(info, open(f'{OUT}/{NAME}/build.json', 'w'), indent=1)
print(json.dumps({k: info[k] for k in ('tris_total', 'tris', 'n_materials', 'height_m', 'bones')}))
arm.name = f'{NAME}_rig'
bpy.ops.wm.save_as_mainfile(filepath=f'{OUT}/work/{NAME}_base.blend')
