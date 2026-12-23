"""Generated guests: makes the shared neutral textures (once per source asset + variant) into
generated/_Shared/textures and their region means / face labels into generated/build/shared_meta.
Usage: python -I genshared.py <requests.json>   (list of dicts from generate.py; existing bases are skipped)"""
import bpy, sys, os, json, glob, shutil, addon_utils
import numpy as np
sys.path.insert(0, '/home/claude/art/scripts/mpfb'); sys.path.insert(0, '/home/claude/art/scripts/phase2')
addon_utils.enable('bl_ext.user_default.mpfb', default_set=True)
from bl_ext.user_default.mpfb.services import HumanService
import texkit as T
import genkit as K
import gen_pools as P
from PIL import Image

DATA = '/root/.config/blender/5.3/extensions/.user/user_default/mpfb/data'
DEBUG = f'{K.GEN}/build/debug'; os.makedirs(DEBUG, exist_ok=True)
REQ = json.load(open(sys.argv[-1]))


def parse_mhmat(path):
    d = {}
    for line in open(path, encoding='utf-8', errors='ignore'):
        line = line.strip()
        if not line or line.startswith('#') or line.startswith('//'): continue
        k, _, v = line.partition(' '); d[k] = v.strip()
    return d


def mhclo_material(mhclo):
    for line in open(mhclo, encoding='utf-8', errors='ignore'):
        if line.startswith('material '):
            return os.path.normpath(os.path.join(os.path.dirname(mhclo), line.split(' ', 1)[1].strip()))


def tex_of(mhmat, key='diffuseTexture'):
    d = parse_mhmat(mhmat)
    if key in d:
        p = os.path.join(os.path.dirname(mhmat), d[key]); return p if os.path.exists(p) else None


def normal_of(mm):
    n = tex_of(mm, 'normalmapTexture') or tex_of(mm, 'normalTexture')
    if n: return n
    b = tex_of(mm, 'bumpTexture')
    return b if b and 'norm' in os.path.basename(b).lower() else None


def ref_human(gender, clothes=()):
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    hi = HumanService._create_default_human_info_dict()
    hi['name'] = 'Ref'; hi['phenotype'].update(dict(gender=gender, age=.5, muscle=.5, weight=.5, height=.5))
    hi['targets'] = [dict(target=k, value=v) for k, v in P.HEAD_BASE.items()]
    hi['rig'] = 'game_engine'; hi['eyes'] = 'high-poly/high-poly.mhclo'; hi['eyebrows'] = ''; hi['eyelashes'] = ''; hi['hair'] = ''
    hi['clothes'] = list(clothes)
    st = HumanService.get_default_deserialization_settings(); st['subdiv_levels'] = 0
    body = HumanService.deserialize_from_dict(hi, st)
    return body


def group_weights(obj, gname):
    w = np.zeros(len(obj.data.vertices), np.float32); g = obj.vertex_groups.get(gname)
    if g is None: return w
    gi = g.index
    for v in obj.data.vertices:
        for ge in v.groups:
            if ge.group == gi: w[v.index] = ge.weight
    return w


def find(stem):
    for o in bpy.data.objects:
        if o.type == 'MESH' and o.name.split('.', 1)[-1] == stem: return o
    raise KeyError(stem)


def ss(e0, e1, t): t = np.clip((t - e0) / (e1 - e0), 0, 1); return t * t * (3 - 2 * t)


# ---------------------------------------------------------------- skin
_SKINREF = {}


def skin_ref():
    """Face-region UV mask + beard weights from a default male (UVs are the same basemesh for every guest)."""
    if _SKINREF: return _SKINREF
    body = ref_human(1.0)
    V = np.array([v.co[:] for v in body.data.vertices])
    def centroid(g): w = group_weights(body, g); return V[w > 0].mean(0)
    EYE_C = (centroid('joint-l-eye') + centroid('joint-r-eye')) / 2
    ew = group_weights(body, 'ears'); EP = V[ew > 0]; EAR_BOX = (EP.min(0), EP.max(0))
    bodyw = group_weights(body, 'body') > 0
    hw = group_weights(body, 'head')
    uvl = body.data.uv_layers.active.data
    polys, face, bw, bodyreg, lipf = [], [], [], [], []
    B = dict(mous=.016, neck=.075, throat=.03)
    lipsw = group_weights(body, 'lips'); LP = V[lipsw > 0]; Mo = LP.mean(0); lip_top = LP[:, 2].max(); lip_bot = LP[:, 2].min()
    ear_front = EP[:, 1].min()
    x, y, z = V[:, 0] - Mo[0], V[:, 1], V[:, 2]; ax = np.abs(x)
    zt = np.interp(ax, [0, .012, .03, .05, .068, .09], [lip_top + B['mous'], lip_top + B['mous'] - .002, lip_top + .004, Mo[2] + .03, EYE_C[2] - .02, EYE_C[2] - .01])
    up = 1 - ss(zt - .006, zt + .003, z); lo = ss(lip_bot - B['neck'], lip_bot - B['neck'] + .02, z)
    fb = 1 - ss(ear_front, ear_front + .012, y); head = (z > lip_bot - .14).astype(float)
    Jaw = centroid('joint-jaw'); under = 1 - ss(Jaw[1] + B['throat'], Jaw[1] + B['throat'] + .015, y)
    neckcut = np.where(z < Jaw[2] + .01, under, 1.0)
    BW = up * lo * fb * head * neckcut
    lc_, lh_ = LP.mean(0), (LP.max(0) - LP.min(0)) / 2
    LPi = LP[(np.abs(LP[:, 0] - lc_[0]) < .8 * lh_[0]) & (np.abs(LP[:, 2] - lc_[2]) < .62 * lh_[2])]
    cand = np.nonzero(BW > 0)[0]
    d = np.sqrt(((V[cand][:, None, :] - LPi[None, :, :]) ** 2).sum(-1)).min(1); BW[cand] *= ss(.0006, .0028, d)
    BW *= (ew <= 0)
    for p in body.data.polygons:
        vs = list(p.vertices)
        if not bodyw[vs].all(): continue
        uv = [tuple(uvl[li].uv) for li in p.loop_indices]; c = V[vs].mean(0)
        polys.append(uv)
        face.append(hw[vs].mean() > .5 and c[1] < EAR_BOX[0][1] - .005 and EYE_C[2] - .11 < c[2] < EYE_C[2] + .045)
        bw.append(BW[vs].mean()); lipf.append(any(np.linalg.norm(LPi - c, axis=1) < .004)); bodyreg.append(hw[vs].max() < .05 and c[2] > .9)      # torso skin: no painted hair
    face = np.array(face, int)
    reg = T.raster_masks(polys, face, 2048, pad=0)[1] > .5
    breg = T.raster_masks(polys, np.array(bodyreg, int), 2048, pad=0)[1] > .5
    lreg = T.blur((T.raster_masks(polys, np.array(lipf, int), 2048, pad=2)[1] > .5).astype(np.float32), 4) > .2
    from PIL import ImageDraw
    im = Image.new('L', (2048, 2048), 0); dr = ImageDraw.Draw(im)
    for uv, f in zip(polys, bw):
        if f > .01: dr.polygon([(u * 2048, (1 - v) * 2048) for u, v in uv], fill=int(f * 255))
    _SKINREF.update(face=reg, body=breg, lips=lreg, beard=T.blur(np.asarray(im).astype(np.float32) / 255, 3.5))
    return _SKINREF


def make_skin(r):
    base, src, variant = r['base'], r['src'], r.get('variant')
    R = skin_ref()
    mh = f'{DATA}/skins/{src}/{src}.mhmat'
    a = T.load(tex_of(mh), 2048)
    a = T.smooth_detail(a, 3, .45)
    lin = T.to_lin(a[..., :3])
    # normalise by the per-channel MEDIAN of the face texels (the mean is dragged by lips, sockets and painted stubble, which
    # left 35-40 % of the face clipped at 1 and the tinted skin pale); highlights above 0.85 are compressed, not clipped
    m = np.median(lin[R['face']], 0)
    lin = lin * (K.SKIN_MEAN / m)[None, None, :]
    lin = np.where(lin > .85, .85 + .15 * np.tanh((lin - .85) / .15), lin)
    if '_male' in src or src.endswith('male') and not src.endswith('female'):
        # old / middle-age male sources paint grey stubble into the beard zone; x skin tint it read as orange freckles: smooth it away
        Mz = np.clip(T.blur(R['beard'], 12) * 1.8, 0, 1)[..., None] * .9
        lin = lin * (1 - Mz) + T.blur(lin, 8) * Mz
    # painted make-up (eyeshadow on the female sources) is amplified by the tint: limit chroma away from the lips
    Y = T.lum(lin)[..., None]; c = lin / np.maximum(Y, 1e-4) - 1; mag = np.linalg.norm(c, axis=-1, keepdims=True)
    lim = np.where(R['lips'][..., None], 9.0, .22)
    lin = Y * (1 + c * np.minimum(1, lim / np.maximum(mag, 1e-6)))
    nrm = None
    if variant:
        rng = np.random.default_rng(7); M = R['beard']
        n1 = T.blur(rng.random((2048, 2048)).astype(np.float32), 1.2); n1 = (n1 - n1.mean()) / (n1.std() + 1e-6)
        core = np.clip(M * 1.4, 0, 1) * (1.0 if variant == 'beard' else 0.0)
        dens = np.clip(core + (core < .999) * .2 * n1 * core, 0, 1)
        stub = np.clip(T.blur(M, 18) * 1.6, 0, 1) * (.4 if variant == 'beard' else .5)
        if variant == 'stubble': stub = np.clip(T.blur(M, 22) * 1.7, 0, 1) * .7
        dens = np.maximum(dens, stub * np.clip(1 + .3 * n1, 0, 2)) if variant == 'beard' else stub     # stubble: smooth shadow, grain only in colour
        n0 = rng.standard_normal((2048, 2048)).astype(np.float32)
        var = (np.clip(1 + .55 * n0 + .12 * n1, .25, 2.2) if variant == 'beard' else np.clip(1 + .3 * n0 + .1 * n1, .5, 1.5))[..., None]
        bc = np.array(r.get('beard_lin') or [.05, .05, .05], np.float32)            # neutral dark: x skin tint gives a dark brown beard
        cw = core[..., None]
        if variant == 'stubble':
            # five o'clock shadow: smooth, darker, slightly cool (the bronze sources are pale and pink around the mouth)
            g = T.blur(n0, .7); var = np.clip(1 + .12 * g / (g.std() + 1e-6), .75, 1.25)[..., None]
            shade = np.median(lin[R['face']], 0) * np.array([.36, .38, .44], np.float32)
            col = shade[None, None, :] * var
        else:
            col = (bc[None, None, :] * var) * cw + (lin * .38 * var) * (1 - cw)
        lin = lin * (1 - dens[..., None]) + col * dens[..., None]
        Hh = T.blur(n0, 1.0) * .5; gy, gx = np.gradient(Hh); k = (2.5 if variant == 'beard' else .6) * dens
        nx, ny, nz = -gx * k, gy * k, np.ones_like(Hh); ln = np.sqrt(nx * nx + ny * ny + nz * nz)
        nrm = np.dstack([nx / ln * .5 + .5, 1 - (ny / ln * .5 + .5), nz / ln * .5 + .5])      # DirectX green
    out = np.dstack([T.to_srgb(lin), np.ones(lin.shape[:2], np.float32)])
    K.save_png(out[..., :3], f'{K.TEX}/{base}_BaseColor.png', 'RGB')
    K.flat_orm(base, .55)
    if nrm is not None:
        Image.fromarray((np.clip(nrm, 0, 1) * 255 + .5).astype(np.uint8)).resize((1024, 1024), Image.LANCZOS).save(f'{K.TEX}/{base}_Normal_DX.png', optimize=True)
    else: K.flat_normal(base)
    return dict(kind='skin', src=src, variant=variant, mean=[K.SKIN_MEAN] * 3, size=2048)


# ---------------------------------------------------------------- eyes / brows / hair
def make_eyes(r):
    base, iris = r['base'], r['iris']
    a = T.load(tex_of(f'{DATA}/eyes/materials/brown.mhmat'))
    h, s, v = T.hsv(a); m = ((s > .25) & (v < .85)).astype(np.float32)
    a = T.recolor(a, m, iris, detail=.9); a = T.enlarge_iris(a, 1.15)
    a = np.asarray(Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8), 'RGBA').resize((512, 512), Image.LANCZOS)).astype(np.float32) / 255
    K.save_png(a, f'{K.TEX}/{base}_BaseColor.png', 'RGBA')       # alpha = cornea (used to drop the cornea shell; opaque in Unreal)
    K.flat_orm(base, .22); K.flat_normal(base)
    return dict(kind='eyes', iris=iris, mean=[1, 1, 1], size=512)


def make_browlash(r):
    base, brow, lash = r['base'], r['brow'], r['lash']
    bt = tex_of(mhclo_material(f'{DATA}/eyebrows/{brow}/{brow}.mhclo')); lt = tex_of(mhclo_material(f'{DATA}/eyelashes/{lash}/{lash}.mhclo'))
    ab = T.load(bt, 1024); al = T.load(lt, 1024)
    # MakeHuman brow/lash cards carry their shape in alpha only (RGB ~black), so colour is flat: brows neutral, lashes dark
    ab_ = ab.copy(); ab_[..., :3] = T.hexrgb(K.NEUTRAL)[None, None]
    al_ = al.copy(); al_[..., :3] = T.hexrgb('1A1514')[None, None]
    atlas = np.zeros((2048, 1024, 4), np.float32); atlas[:1024] = ab_; atlas[1024:] = al_
    atlas[..., 3] = np.clip(atlas[..., 3] * 2.2, 0, 1)                    # densified for the ~0.33 mask clip (as tex.py)
    op = atlas[:1024, :, 3] > .5
    mean = T.to_lin(atlas[:1024][op][:, :3]).mean(0).tolist() if op.any() else [.8] * 3
    atlas = K.dilate_rgb(atlas)
    im = Image.fromarray((np.clip(atlas, 0, 1) * 255 + .5).astype(np.uint8), 'RGBA')
    im.save(f'{K.TEX}/{base}_BaseColor.png', optimize=True)
    K.flat_orm(base, .8); K.flat_normal(base)
    return dict(kind='browlash', brow=brow, lash=lash, mean=mean, size=[1024, 2048])


def make_hair(r):
    base, asset = r['base'], r['asset']
    mm = mhclo_material(f'{DATA}/hair/{asset}/{asset}.mhclo')
    a = T.load(tex_of(mm), 2048)
    mask = (a[..., 3] > .02).astype(np.float32)
    a = T.recolor(a, mask, K.NEUTRAL, detail=r.get('detail', .7), maxr=1.6)
    op = a[..., 3] > .5
    mean = T.to_lin(a[op][:, :3]).mean(0).tolist()
    # scalp-cap texel: a fully opaque, darker (root/under-layer) patch; the cap mesh UVs collapse onto it
    L = T.lum(T.to_lin(a[..., :3])); ab = K.box(a[..., 3], 10); Lb = K.box(L, 10)
    ok = ab > .995
    if ok.any():
        lo_, hi_ = np.percentile(Lb[ok], [35, 50]); cand = np.argwhere(ok & (Lb >= lo_) & (Lb <= hi_))
        y, x = cand[len(cand) // 2]; cap_uv = [(x + .5) / 2048, 1 - (y + .5) / 2048]; cap_l = float(Lb[y, x])
    else: cap_uv, cap_l = None, None
    nsrc = normal_of(mm)
    orm, gen_n = K.hair_maps(a, 1024, have_normal=bool(nsrc))
    a = K.dilate_rgb(a)
    K.save_png(a, f'{K.TEX}/{base}_BaseColor.png', 'RGBA')
    K.save_png(orm, f'{K.TEX}/{base}_ORM.png', 'RGB')
    if nsrc: K.normal_from_gl(base, nsrc, 1024)
    else:
        n = gen_n.copy(); n[..., 1] = 1 - n[..., 1]; K.save_png(n, f'{K.TEX}/{base}_Normal_DX.png', 'RGB')
    return dict(kind='hair', asset=asset, mean=mean, cap_uv=cap_uv, cap_lum=cap_l, size=2048, normal=('source' if nsrc else 'generated'))


# ---------------------------------------------------------------- garments (face labels from a reference fit)
def bone_z(obj, name):
    arm = obj.parent
    return arm.data.bones[name].head_local.z if arm and name in arm.data.bones else 1.0


def vote(obj, lab, isl=None):
    isl = T.islands(obj) if isl is None else isl; lab = lab.copy()
    for i in np.unique(isl):
        m = isl == i; vals, cnt = np.unique(lab[m], return_counts=True); lab[m] = vals[np.argmax(cnt)]
    return lab


def face_geo(obj):
    co = np.array([v.co[:] for v in obj.data.vertices])
    cen = np.array([co[list(p.vertices)].mean(0) for p in obj.data.polygons]); return cen, co


def rule_labels(rule, obj, a):
    polys = T.face_uv_data(obj); cen, co = face_geo(obj)
    if rule == 'whole': return np.zeros(len(polys), int)
    if rule in ('zsplit', 'zsplit_island'):
        return vote(obj, (cen[:, 2] < bone_z(obj, 'pelvis') + .05).astype(int))
    if rule == 'june':
        lab = np.array([1 if (np.mean(uv, 0)[1] < .58 and np.mean(uv, 0)[0] < .72) else 0 for uv in polys]); return vote(obj, lab)
    cols = T.sample_faces(polys, a); h, s, v = T.hsv(cols); isl = T.islands(obj)
    if rule == 'suit05':
        lab = np.zeros(len(polys), int)
        lab[(h > 180) & (h < 250) & (s > .2)] = 2; lab[((h > 300) | (h < 30)) & (s > .15)] = 1
        return vote(obj, lab, isl)
    if rule == 'suit_tie':
        lab = np.zeros(len(polys), int); lab[(s < .12) & (v > .75)] = 1; lab[s > .3] = 2; lab = vote(obj, lab, isl)
        for i in np.unique(isl):
            m = isl == i
            if lab[m][0] == 0:
                vs = np.unique(np.concatenate([list(obj.data.polygons[j].vertices) for j in np.nonzero(m)[0]]))
                if co[vs][:, 2].min() < .3: lab[m] = 3
        return lab
    if rule == 'waistcoat':                                    # suit_tie, but the sleeves count as shirt: jacket reads as a waistcoat
        lab = rule_labels('suit_tie', obj, a); names = {g.index: g.name for g in obj.vertex_groups}
        arm = np.array([sum(e.weight for e in v.groups if names[e.group].startswith(('upperarm', 'lowerarm', 'hand'))) for v in obj.data.vertices])
        fa = np.array([arm[list(p.vertices)].mean() for p in obj.data.polygons])
        for i in np.unique(isl):
            m = isl == i
            print('  island', i, 'faces', int(m.sum()), 'label', int(lab[m][0]), 'arm weight %.2f' % fa[m].mean())
            if lab[m][0] == 0 and fa[m].mean() > .5: lab[m] = 1
        return lab
    if rule == 'worksuit':
        lab = np.zeros(len(polys), int); lab[(s < .15) & (v > .75)] = 1; return vote(obj, lab, isl)
    if rule == 'white_shirt':
        lab = np.zeros(len(polys), int); lab[(s < .12) & (v > .75)] = 1; return vote(obj, lab, isl)
    raise ValueError(rule)


def debug_overlay(name, a, M):
    im = (np.clip(a[..., :3], 0, 1) * 255).astype(np.uint8).copy()
    cols = [(255, 0, 0), (0, 255, 0), (0, 0, 255), (255, 255, 0)]
    for k, (L, m) in enumerate(sorted(M.items())):
        sel = m > .5; im[sel] = (im[sel] * .5 + np.array(cols[k % 4]) * .5).astype(np.uint8)
    Image.fromarray(im).resize((512, 512)).save(f'{DEBUG}/labels_{name}.png')


def make_garment(r):
    base, asset = r['base'], r['asset']; G = P.GARMENTS[asset]
    gender = 0.0 if asset.startswith(('female', 'toigo_female', 'toigo_shift', 'toigo_halter', 'toigo_camisole')) else 1.0
    body = ref_human(gender, [G['mhclo']])
    obj = find(os.path.basename(G['mhclo']).replace('.mhclo', ''))
    mm = mhclo_material(f'{DATA}/clothes/{G["mhclo"]}')
    src = tex_of(mm); n = normal_of(mm)
    size = r.get('size', 1024)
    a0 = T.load(src, 2048)
    lab = rule_labels(G['rule'], obj, a0)
    polys = T.face_uv_data(obj)
    a = T.load(src, size)
    M = T.raster_masks(polys, lab, size, pad=4)
    debug_overlay(base, a, M)
    means = {}
    for L, prm in G['parts'].items():
        if L not in M: continue
        a = T.recolor(a, M[L], K.NEUTRAL, **prm)
    for L in G['parts']:
        if L in M: means[str(L)] = T.to_lin(a[..., :3][M[L] > .5]).mean(0).tolist()
    K.save_png(a, f'{K.TEX}/{base}_BaseColor.png', 'RGB')
    K.flat_orm(base, r.get('rough', .85))
    if n: K.normal_from_gl(base, n, size)
    else: K.flat_normal(base)
    counts = {str(L): int((lab == L).sum()) for L in np.unique(lab)}
    print(base, 'labels', counts)
    return dict(kind='garment', asset=asset, mhclo=G['mhclo'], rule=G['rule'], labels=lab.tolist(), n_faces=len(lab), counts=counts,
                mean=means, size=size, normal=os.path.basename(n) if n else 'flat')


def make_whole(r):
    """shoes / hat: whole texture neutral (sole/upper and felt/band keep their relative lightness)"""
    base, mhclo = r['base'], r['mhclo']
    mm = mhclo_material(f'{DATA}/clothes/{mhclo}')
    if mm is None:                                              # asset without a material (newsboy cap): plain neutral cloth
        Image.new('RGB', (64, 64), tuple(int(K.NEUTRAL[i:i + 2], 16) for i in (0, 2, 4))).save(f'{K.TEX}/{base}_BaseColor.png')
        K.flat_orm(base, r.get('rough', .8)); nm = glob.glob(f'{DATA}/clothes/{os.path.dirname(mhclo)}/*_normals.png')
        K.normal_from_gl(base, nm[0], 512) if nm else K.flat_normal(base)
        return dict(kind=r['kind'], mhclo=mhclo, mean=T.to_lin(T.hexrgb(K.NEUTRAL)).tolist(), size=64, normal='flat')
    src = tex_of(mm); n = normal_of(mm)
    size = r.get('size', 512)
    a = T.load(src, size); m = (a[..., 3] > .05).astype(np.float32)
    if base == 'gen_hat_trucker_cap':                          # plain cap: cover the front lettering with cloth from higher up the crown
        y0, y1, x0, x1 = [int(size * k) for k in (.875, .96, .38, .625)]; h = y1 - y0
        a[y0:y1, x0:x1] = a[y0 - 2 * h:y1 - 2 * h, x0:x1]; m = (a[..., 0] - a[..., 1] > .15).astype(np.float32)
    prm = dict(detail=.55, lowfreq=.6, lf_radius=8, maxr=1.3) if r['kind'] == 'hat' else dict(detail=1.0, maxr=2.2)
    a = T.recolor(a, m, K.NEUTRAL, **prm)
    mean = T.to_lin(a[..., :3][m > .5]).mean(0).tolist()
    K.save_png(a, f'{K.TEX}/{base}_BaseColor.png', 'RGB')
    K.flat_orm(base, r.get('rough', .6))
    if n: K.normal_from_gl(base, n, size)
    else: K.flat_normal(base)
    if n and r['kind'] == 'hat':                                # fedora01: black (invalid) normals outside the UV islands bled onto the brim edge
        p = f'{K.TEX}/{base}_Normal_DX.png'; nm = np.asarray(Image.open(p).convert('RGB')).copy(); nm[nm[..., 2] < 153] = (128, 128, 255); Image.fromarray(nm).save(p, optimize=True)
    return dict(kind=r['kind'], mhclo=mhclo, mean=mean, size=size, normal=os.path.basename(n) if n else 'flat')


def copy_lib(r):
    for s in ('BaseColor', 'ORM', 'Normal_DX'):
        shutil.copy(f'{K.P1}/{r["base"]}_{s}.png', f'{K.TEX}/{r["base"]}_{s}.png')
    return None


MAKERS = dict(skin=make_skin, eyes=make_eyes, browlash=make_browlash, hair=make_hair, garment=make_garment, shoes=make_whole, hat=make_whole, lib=copy_lib)
order = sorted(REQ, key=lambda r: ['lib', 'eyes', 'browlash', 'hair', 'shoes', 'hat', 'skin', 'garment'].index(r['kind']))
for r in order:
    if K.have(r['base']) and not r.get('force'):
        continue
    print('MAKE', r['kind'], r['base'], flush=True)
    m = MAKERS[r['kind']](r)
    if m is not None:
        json.dump(m, open(f'{K.META}/{r["base"]}.json', 'w'))
print('SHARED DONE')
