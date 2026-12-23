"""Build an MPFB test character: MPFB human + CC0 assets, palette-recoloured textures, game_engine rig,
hidden body geometry removed. Usage: python -I build.py <Name>
Writes /home/claude/art/mpfb_ingame/build/work/<Name>_base.blend and build/<Name>/tex/*.png (copy of scripts/mpfb/build.py with the hand-decimation fix)."""
import bpy, sys, os, json, math, addon_utils
import numpy as np
sys.path.insert(0, '/home/claude/art/scripts/mpfb')
addon_utils.enable('bl_ext.user_default.mpfb', default_set=True)
from bl_ext.user_default.mpfb.services import HumanService, TargetService
import texkit as T
from chars import CHARS

DATA = '/root/.config/blender/5.3/extensions/.user/user_default/mpfb/data'
OUT = '/home/claude/art/mpfb_ingame/build'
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
if C.get('beard'):
    B = C['beard']
    lipsw = group_weights(body, 'lips'); earsw = group_weights(body, 'ears')
    LP = V[lipsw > 0]; Mo = LP.mean(0); lip_top = LP[:, 2].max(); lip_bot = LP[:, 2].min()
    Eye = (centroid('joint-l-eye') + centroid('joint-r-eye')) / 2
    EP = V[earsw > 0]; ear_front = EP[:, 1].min()
    x, y, z = V[:, 0] - Mo[0], V[:, 1], V[:, 2]
    ax = np.abs(x)
    def ss(e0, e1, t): t = np.clip((t - e0) / (e1 - e0), 0, 1); return t * t * (3 - 2 * t)
    # upper boundary: moustache line under the nose, mouth corners, cheek line up to the sideburn
    zt = np.interp(ax, [0, .012, .03, .05, .068, .09],
                   [lip_top + B.get('mous', .014), lip_top + B.get('mous', .014) - .002, lip_top + .004, Mo[2] + .03, Eye[2] - .02, Eye[2] - .01])
    up = 1 - ss(zt - .006, zt + .003, z)
    lo = ss(lip_bot - B.get('neck', .085), lip_bot - B.get('neck', .085) + .02, z)
    fb = 1 - ss(ear_front + .0, ear_front + .012, y)
    head = (z > lip_bot - .14).astype(float)
    Jaw = centroid('joint-jaw')   # chin tip
    under = 1 - ss(Jaw[1] + B.get('throat', .04), Jaw[1] + B.get('throat', .04) + .015, y)
    neckcut = np.where(z < Jaw[2] + .01, under, 1.0)
    BEARD_W = up * lo * fb * head * neckcut
    # keep lips clean: zero within ~2.5 mm of any lips vertex (lips themselves included)
    cand = np.nonzero(BEARD_W > 0)[0]
    # the MH 'lips' group also covers the skin ring around the mouth; keep only its inner (red-lip) part
    lc_, lh_ = LP.mean(0), (LP.max(0) - LP.min(0)) / 2
    LPi = LP[(np.abs(LP[:, 0] - lc_[0]) < .8 * lh_[0]) & (np.abs(LP[:, 2] - lc_[2]) < .62 * lh_[2])]
    if len(LPi) and len(cand):
        d = np.sqrt(((V[cand][:, None, :] - LPi[None, :, :]) ** 2).sum(-1)).min(1)
        BEARD_W[cand] *= ss(.0006, .0028, d)
    BEARD_W *= (earsw <= 0)
    # store as a vertex group to rasterize later (survives vertex deletion)
    vg = body.vertex_groups.new(name='paint_beard')
    for i in np.nonzero(BEARD_W > .001)[0]: vg.add([int(i)], float(BEARD_W[i]), 'REPLACE')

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
    import texkit as _T
    w = group_weights(body, 'paint_beard')
    uvl = body.data.uv_layers.active.data
    polys = [[tuple(uvl[li].uv) for li in p.loop_indices] for p in body.data.polygons]
    fw = np.array([w[list(p.vertices)].mean() for p in body.data.polygons])
    from PIL import Image as _I, ImageDraw as _D
    im = _I.new('L', (2048, 2048), 0); dr = _D.Draw(im)
    for uv, f in zip(polys, fw):
        if f > .01: dr.polygon([(u * 2048, (1 - v) * 2048) for u, v in uv], fill=int(f * 255))
    BEARD_MASK = _T.blur(np.asarray(im).astype(np.float32) / 255, C['beard'].get('blur', 5))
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
polys_ = [[tuple(uvl_[li].uv) for li in p.loop_indices] for p in body.data.polygons if hw[list(p.vertices)].mean() > .5]
reg = T.raster_masks(polys_, np.zeros(len(polys_), int), 2048, pad=0)[0] > .5
a = T.match_mean(a, C['skin_hex'], reg)
if C.get('skin_sat'): a = T.saturate(a, C['skin_sat'])
if BEARD_MASK is not None:
    B = C['beard']; rng = np.random.default_rng(7)
    n1 = T.blur(rng.random((2048, 2048)).astype(np.float32), 1.2); n1 = (n1 - n1.mean()) / (n1.std() + 1e-6)
    n2 = T.blur(rng.random((2048, 2048)).astype(np.float32), 6); n2 = (n2 - n2.mean()) / (n2.std() + 1e-6)
    core = np.clip(BEARD_MASK * 1.4, 0, 1)
    # noise only breaks up the edge; the core is fully covered (beard colour is ~30x darker than skin, so any gap shows)
    dens = np.clip(core * B.get('density', 1.0) + (core < .999) * .2 * n1 * core, 0, 1)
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


def remap_uv(obj, v0):
    uvl = obj.data.uv_layers.active.data
    for l in uvl:
        u, v = l.uv; l.uv = (u, v * .5 + v0)


remap_uv(role['eyebrows'], .5); remap_uv(role['eyelashes'], 0.0)
m_bl = make_mat(f'M_{NAME}_BrowLash', f'{TEX}/T_{NAME}_BrowLash_D.png', rough=.8, alpha=True, spec=.2)
assign(role['eyebrows'], m_bl); assign(role['eyelashes'], m_bl)

# --- hair
hmat = mhclo_material(asset_path('hair', C['hair']))
a = T.load(tex_of(hmat), 2048)
mask = (a[..., 3] > .02).astype(np.float32)
a = T.recolor(a, mask, C['hair_hex'], detail=C.get('hair_detail', .85), gain=C.get('hair_gain', 1.0), maxr=C.get('hair_maxr', 1.6))
p_hair = f'{TEX}/T_{NAME}_Hair_D.png'; T.save(a, p_hair)
hn = tex_of(hmat, 'normalmapTexture')
assign(role['hair'], make_mat(f'M_{NAME}_Hair', p_hair, normal=hn, rough=C.get('hair_rough', .6), alpha=True, spec=.3))

# --- clothes
import recolour as RC
for c in C['clothes']:
    obj = role[c['role']]
    mm = mhclo_material(asset_path('clothes', c['mhclo']))
    d = tex_of(mm); n = tex_of(mm, 'normalmapTexture') or tex_of(mm, 'normalTexture')
    if c.get('alt_mhmat'):
        mm2 = asset_path('clothes', c['alt_mhmat']); d = tex_of(mm2) or d
    size = min(2048, max(Image.open(d).size))
    a = T.load(d, size)
    fn = getattr(RC, c['recolour'])
    a, kill_faces = fn(obj, a, c)
    if kill_faces is not None and kill_faces.any():
        import bmesh
        bm = bmesh.new(); bm.from_mesh(obj.data); bm.faces.ensure_lookup_table()
        bmesh.ops.delete(bm, geom=[bm.faces[i] for i in np.nonzero(kill_faces)[0]], context='FACES')
        bm.to_mesh(obj.data); bm.free()
    p = f'{TEX}/T_{NAME}_{c["role"].capitalize()}_D.png'; T.save(a, p, alpha=c.get('alpha', False))
    mat = make_mat(f'M_{NAME}_{c["role"].capitalize()}', p, normal=n, rough=c.get('rough', .8), alpha=c.get('alpha', False),
                   spec=c.get('spec', .4), normal_strength=c.get('normal_strength', 1.0), metal=c.get('metal', 0.0))
    assign(obj, mat)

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
        c = np.array(p) + np.array([0, -.002, -E['r'] * .85])
        base = len(verts)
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
