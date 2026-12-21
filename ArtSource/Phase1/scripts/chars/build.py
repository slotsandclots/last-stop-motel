"""Build one character: python -I build.py <Name> [--no-render] [--no-export]
Writes characters/<Name>/SK_<Name>.fbx, <Name>.blend, counter.png, full.png, stats.json."""
import sys, json, os, time
sys.path.insert(0, '/home/claude/art/scripts/chars')
from characters import *
from head import *
from body import *
from wear import *
from props import *
from hair import beard
import rig
from PIL import Image

T0 = time.time()
HEAD_SCALE = 1.12
SOURCES = {}       # weight-source surfaces registered by the outfit code (see rig.skin)


def tuck_legs(legs, covers, depth=.007, reach=.08):
    from mathutils.bvhtree import BVHTree
    from mathutils import Vector
    V = []; F = []
    for c in covers:
        o = len(V); V += [tuple(v) for v in c.V]; F += [tuple(i + o for i in f) for f in c.F]
    if not F: return
    bvh = BVHTree.FromPolygons(V, F)
    for lg in legs:
        side = 'l' if lg.V[:, 1].mean() > 0 else 'r'
        h0, t0 = SK[f'thigh_{side}']; t1 = SK[f'calf_{side}'][1]
        P = lg.V; w = np.zeros(len(P))
        for i, v in enumerate(P):
            if not (.55 < v[2] < 1.0): continue
            a, b_ = (h0, t0) if v[2] > t0[2] else (t0, t1)
            d = b_ - a; t = np.clip(np.dot(v - a, d) / np.dot(d, d), 0, 1); c = a + t * d
            n = v - c; n[2] = 0; ln = np.linalg.norm(n)
            if ln < 1e-6: continue
            n /= ln
            hit = bvh.ray_cast(Vector(v + n * .001), Vector(n), reach)
            if hit[0] is not None: w[i] = 1
        if not w.any(): continue
        nb = [set() for _ in range(len(P))]
        for f in lg.F:
            for k in range(len(f)): nb[f[k]].add(f[k - 1]); nb[f[k]].add(f[(k + 1) % len(f)])
        for _ in range(3):   # soften the edge of the tucked zone
            w = np.array([(w[i] + sum(w[j] for j in nb[i])) / (1 + len(nb[i])) for i in range(len(P))])
        for i, v in enumerate(P):
            if w[i] <= 0: continue
            a, b_ = (h0, t0) if v[2] > t0[2] else (t0, t1)
            d = b_ - a; t = np.clip(np.dot(v - a, d) / np.dot(d, d), 0, 1); c = a + t * d
            n = v - c; n[2] = 0; n /= max(np.linalg.norm(n), 1e-6)
            P[i] = v - n * depth * w[i]
        print('tuck', lg.name, int((w > .5).sum()), 'verts')


def head_scale(meshes, sc, pivot=(0.0, 0.0, 1.55)):
    """Review #4: head (+ hair, brows, eyes, glasses, earrings, hat) scaled about the neck/head joint, blended by
    the 'head' weight so the neck stays continuous: v = pivot + (v - pivot) * (1 + (sc - 1) * w_head).
    The skeleton is untouched."""
    from mathutils import Vector
    piv = Vector(pivot)
    for o in meshes:
        g = o.vertex_groups.get('head')
        if not g: continue
        for v in o.data.vertices:
            w = 0.0
            for e in v.groups:
                if e.group == g.index: w = e.weight
            if w > 0: v.co = piv + (v.co - piv) * (1 + (sc - 1) * w)
        o.data.update()


def cleanup_mesh(o):
    """Review #21/#22: delete face-less vertices and dissolve zero-area faces (keeps the vertex weights)."""
    import bmesh
    bm = bmesh.new(); bm.from_mesh(o.data)
    bmesh.ops.dissolve_degenerate(bm, dist=1e-5, edges=bm.edges)
    loose = [v for v in bm.verts if not v.link_faces]
    if loose: bmesh.ops.delete(bm, geom=loose, context='VERTS')
    bm.to_mesh(o.data); bm.free(); o.data.update()


def build(name):
    cfg = CAST[name]
    clear_scene()
    arm = C.build_armature()
    h = dict(HEAD); h.update(cfg['head'])
    b = dict(BODY); b.update(cfg['body']); b['shoe_style'] = cfg.get('shoe_style', 'leather')
    b['neck_open'] = h['neck_r'] + .013          # review #8: jacket neck hole closer to the neck
    hair_mat = f"hair__{cfg['hair_hex']}"; skin_mat = f"skin__{cfg['skin']}"
    parts = []
    head_parts, fh = build_head(h, hair_mat)
    parts += head_parts
    head_part = head_parts[0]
    torso, ftor = jacket_torso(b)
    sleeves = []; fsl = []
    for sd in 'lr':
        sp, sf = sleeve(b, sd, f_torso=ftor); sleeves.append(sp); fsl.append(sf)
    pelvis, legs, (fpel, fll, flr) = trousers(b)
    deform = [head_part, torso] + sleeves + [pelvis] + legs
    parts += [torso] + sleeves + [pelvis] + legs
    for sd in 'lr':
        hp_ = hand(sd, grip=(sd == 'r'), size=1.0 if h['fem'] < .5 else .94)
        parts += hp_; deform += hp_
        sh = shoe(b, sd, sw_upper=cfg['shoes'][0], sw_sole=cfg['shoes'][1]); parts.append(sh); deform.append(sh)
    if cfg.get('rag'): parts.append(rag('l', mat=cfg['rag'], size=.94 if h['fem'] >= .5 else 1.0))
    SOURCES.clear()
    parts += outfit(b, cfg['outfit'], torso, ftor, sleeves, legs, pelvis, None, fh=fh, sources=SOURCES)
    # the closed jacket top inside the neck, and the neck below the jacket top, are hidden: delete them
    # (also stops the two volumes intersecting)
    keep = [k for k, f_ in enumerate(torso.F) if not all(fh(torso.V[list(f_)]) < -.0015)]
    torso.F = [torso.F[k] for k in keep]; torso.uv = [torso.uv[k] for k in keep]
    if not isinstance(torso.mat, str): torso.mat = [torso.mat[k] for k in keep]
    keep = [k for k, f_ in enumerate(head_part.F) if not all(head_part.V[list(f_)][:, 2] < 1.44)]
    head_part.F = [head_part.F[k] for k in keep]; head_part.uv = [head_part.uv[k] for k in keep]
    fbody = lambda P: np.minimum(np.minimum(ftor(P), fsl[0](P)), fsl[1](P)) - .004
    parts += cfg['hair'](fh, fbody, head_part)
    if cfg.get('beard'):
        parts += beard('beard', head_part, fh, h=h, **cfg['beard'])
    rigid_bones = set()
    for a in cfg.get('acc', []):
        k = a[0]
        if k == 'glasses': parts += glasses(h, sw=a[2], shape=a[1])
        elif k == 'earrings': parts += earrings(h, a[1], a[2])
        elif k == 'hat': parts += hat_fedora(h, fh)
        elif k == 'headscarf': parts += headscarf(h, fh)
        elif k == 'camera': parts += camera_rig(ftor)
        elif k == 'tie': parts += tie(ftor, a[1])
        elif k == 'apron':
            ap = apron(ftor, b); parts += ap
            # review #2: delete the smock faces covered by the bib (8 mm inside its outline) and skirt (1.6 cm inside)
            zt, bw = ap[0].bib
            AV = ap[0].V; zb_ = np.linspace(.5, zt, 40)
            yext = np.array([np.abs(AV[np.abs(AV[:, 2] - z_) < .03, 1]).max(initial=0) for z_ in zb_])  # rows are 5.5 cm apart
            def covered(v):
                return v[0] > .02 and v[2] < zt - .012 and abs(v[1]) < np.interp(v[2], zb_, yext) - (.008 if v[2] > 1.0 else .016)
            for q in [torso] + [p_ for p_ in parts if p_.name == 'hem']:     # smock and its hem band
                had_uv = q.uv is not None
                q.F, q.uv, q.mat = map(list, zip(*[(f_, u_, m_) for f_, u_, m_ in zip(
                    q.F, q.uv if had_uv else [None] * len(q.F), q.mat if not isinstance(q.mat, str) else [q.mat] * len(q.F))
                    if not all(covered(q.V[i]) for i in f_)]))
                if not had_uv: q.uv = None
    # review #9 residual: tuck the trouser legs 7 mm in wherever a coat skirt / smock / apron covers them at rest
    # (hidden there anyway), so the stepping thigh does not poke through the pelvis-weighted hem
    tuck_legs(legs, [torso] + [p for p in parts if p.name.startswith('apron')])
    kind, bm = cfg['bag']
    bag = {'duffel': bag_duffel, 'toolcase': bag_toolcase, 'weekender': bag_weekender, 'tote': bag_tote,
           'camera': bag_camera, 'suitcase': bag_suitcase}.get(kind)
    prop = bag(bm) if bag else caddy()
    # resolve generic material names
    def res(m):
        return {'skin': skin_mat, 'hair': hair_mat}.get(m, m)
    for p in parts + prop:
        p.mat = res(p.mat) if isinstance(p.mat, str) else [res(m) for m in p.mat]
        if p.uv is None: box_uv_world(p)
    slots = sorted({m for p in parts + prop for m in ([p.mat] if isinstance(p.mat, str) else p.mat)})
    print(name, 'slots', len(slots), slots)
    assert len(slots) <= 6, slots
    for p in parts + prop:
        if p.bone: rigid_bones.add((p.name, p.bone))
    tris = sum(p.tris() for p in parts + prop)
    print(name, 'tris', tris)
    # tri breakdown
    br = {}
    for p in parts + prop:
        k = ''.join(ch for ch in p.name if not ch.isdigit()).rstrip('_lr-1')
        br[k] = br.get(k, 0) + p.tris()
    print(sorted(br.items(), key=lambda x: -x[1]))
    def fhands(P):
        d = np.full(len(P), 1e9)
        for sd in 'lr':
            W_, t_ = SK[f'hand_{sd}']; dax = nrm(t_ - W_)
            d = np.minimum(d, S.capsule(P, W_ - dax * .03, W_ + dax * .13, .032))
            d = np.minimum(d, S.ellipsoid(P, W_ + dax * .05, (.03, .03, .05)))
        return d
    def fshoes(P):
        return np.minimum(S.rbox(P, (.065, .1, .05), (.145, .05, .05), .03), S.rbox(P, (.065, -.1, .05), (.145, .05, .05), .03))
    def f_union(P):
        d = S.smin(fh(P), ftor(P), .02)
        for g in (fsl[0], fsl[1]): d = S.smin(d, g(P), .02)
        d = np.minimum(d, fpel(P))
        d = S.smin(d, fll(P), .01); d = S.smin(d, flr(P), .01)
        d = S.smin(d, fhands(P), .01); d = S.smin(d, fshoes(P), .01)
        return d
    objs = rig.build_objects(name, {'Body': parts, 'Prop': prop})
    probs = rig.skin(arm, objs, f_union, sources=SOURCES)
    meshes = [o for o, r, p in objs.values()]
    head_scale(meshes, cfg.get('head_scale', HEAD_SCALE))
    for o in meshes: cleanup_mesh(o)
    probs = C.check_rig(meshes, arm)
    info = dict(name=name, tris=tris, tris_body=sum(p.tris() for p in parts), tris_prop=sum(p.tris() for p in prop),
                slots=slots, rigid=sorted({b_ for n_, b_ in rigid_bones}),
                rigid_parts=sorted({f'{n_}->{b_}' for n_, b_ in rigid_bones}), check_rig=probs or 'OK',
                verts=sum(len(o.data.vertices) for o in meshes))
    return arm, meshes, info


# ---------------------------------------------------------------- renders
def env_lobby(counter=True):
    coll = bpy.context.scene.collection
    def box(nm, lo, hi, mat):
        bpy.ops.mesh.primitive_cube_add(size=1)
        o = bpy.context.object; o.name = nm
        o.scale = [(h_ - l_) for l_, h_ in zip(lo, hi)]; o.location = [(h_ + l_) / 2 for l_, h_ in zip(lo, hi)]
        o.data.materials.append(mat); return o
    box('floor', (-3, -3, -.02), (3, 3, 0), lk_mat('lk_floor', '7A5A44', .7))
    box('wall', (-1.6, -3, 0), (-1.55, 3, 3), lk_mat('lk_wall', 'D8A98A', .9))
    box('wall2', (-3, 2.2, 0), (3, 2.25, 3), lk_mat('lk_wall2', 'C99476', .9))
    wb = box('wall_back', (2.0, -3, 0), (2.05, 3, 3), lk_mat('lk_wall', 'D8A98A', .9)); wb.hide_render = True
    if counter:
        box('counter', (.38, -1.4, 0), (.78, 1.4, 1.035), lk_mat('lk_counterbody', '2F7F86', .6))
        box('countertop', (.34, -1.45, 1.035), (.80, 1.45, 1.075), lk_mat('lk_countertop', '3FA08A', .35))
    lobby_lights((0, 0, 1.4))


def render_char(name, out_dir):
    env_lobby(True)
    render_setup((640, 800), 40)
    cam = camera('cam_counter', (1.6, 0, 1.65), (0, 0, 1.42), 48)
    render(f'{out_dir}/counter.png')
    for o in [bpy.data.objects[n] for n in ('counter', 'countertop')]: o.hide_render = True
    render_setup((480, 800), 32)
    imgs = []
    for i, (loc, tg) in enumerate([((3.0, 1.75, 1.05), (0, 0, .9)), ((-1.5, -.85, 1.05), (0, 0, .9))]):
        bpy.data.objects['wall_back'].hide_render = i == 0
        bpy.data.objects['wall'].hide_render = i == 1
        camera(f'cf{i}', loc, tg, 45 if i == 0 else 22); render(f'/tmp/_f{i}_{name}.png'); imgs.append(Image.open(f'/tmp/_f{i}_{name}.png'))
    im = Image.new('RGB', (sum(i.width for i in imgs), imgs[0].height)); x = 0
    for i in imgs: im.paste(i, (x, 0)); x += i.width
    im.save(f'{out_dir}/full.png')


if __name__ == '__main__':
    name = sys.argv[1]
    arm, meshes, info = build(name)
    d = f'{C.CH}/{name}'; os.makedirs(d, exist_ok=True)
    if '--no-export' not in sys.argv:
        C.export_character(name, meshes, arm)
    json.dump(info, open(f'{d}/stats.json', 'w'), indent=1)
    print(json.dumps(info))
    if '--no-render' not in sys.argv:
        render_char(name, d)
    print('done', name, f'{time.time() - T0:.0f}s')
