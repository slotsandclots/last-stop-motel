"""Fix 2: face-orientation checker for the exported characters (Unreal culls back faces; Cycles does not).

    python -I facing_check.py [Name ...] [--dir DIR] [--json OUT] [--parts] [--list N]

Default: imports characters/<Name>/SK_<Name>.fbx (all 7 if no names) and reports, per character and per material slot:
  * INVERTED faces (primary metric): for every triangle, 16 cosine-weighted rays are cast into the hemisphere in front
    of it and 16 behind it (BVHTree over the whole character, from 0.05 mm off the face). 'open' = fraction of rays
    that escape. A face is inverted when its BACK sees open space and its FRONT does not
    (open_back >= 0.4 and open_back - open_front >= 0.35): exactly the faces Unreal drops while the camera sees
    the empty space behind them. A polygon counts when its inverted triangles cover > 50 % of its area. Faces
    enclosed on both sides (hidden) are not counted.
  * winding flips: manifold edges whose two faces walk the edge in the same direction (inconsistent winding inside
    one connected surface; 0 for a correctly built mesh).
  * inward %: for shell materials (hair, fabric_twill = coat/jacket/smock/sleeves, fabric_cotton = apron/collars)
    the share of faces whose normal points towards the nearest skeleton bone axis. Diagnostic only: the undersides
    of lens-section hair locks, the inner sides of thick bands etc. legitimately face inwards.
  * non-manifold edges (> 2 faces), exact duplicate faces and coincident overlapping faces (z-fighting:
    another face within 0.1 mm, parallel, on the face's own plane).
--parts: builds the character's parts in-process (no skinning/export) and reports the same per generator part name
(debug aid to find which generator produced the inverted faces).
"""
import sys, os, json, math, time
sys.path.insert(0, '/home/claude/art/scripts'); sys.path.insert(0, '/home/claude/art/scripts/chars')
import numpy as np
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

CH = '/home/claude/art/phase1/characters'
CAST = ['June', 'Ben', 'Maya', 'Ria', 'Cal', 'Sam', 'Dot']
SHELL = ('hair', 'fabric_twill', 'fabric_cotton')
K_RAYS = 16
EPS = .00005
INV_OPEN_BACK, INV_MARGIN = .4, .35


def hemi_dirs(k=K_RAYS, seed=7):
    """Fixed cosine-weighted unit directions around +Z (deterministic)."""
    rng = np.random.default_rng(seed)
    u1 = (np.arange(k) + rng.uniform(0, 1, k)) / k; u2 = rng.uniform(0, 1, k)
    r = np.sqrt(u1); ph = 2 * np.pi * u2
    return np.stack([r * np.cos(ph), r * np.sin(ph), np.sqrt(np.maximum(1 - u1, 0))], 1)


HD = hemi_dirs()


def basis(n):
    a = np.array([1., 0, 0]) if abs(n[0]) < .9 else np.array([0., 1, 0])
    x = np.cross(n, a); x /= np.linalg.norm(x); y = np.cross(n, x)
    return np.stack([x, y, n])          # rows


def bone_segments():
    import charkit as C
    return [(np.array(h, float), np.array(t, float)) for n, p, h, t in C.SKELETON if n not in ('root', 'prop_r')]


def nearest_axis(P, segs):
    best = np.full(len(P), 1e9); Q = np.zeros_like(P)
    for a, b in segs:
        ab = b - a; t = np.clip(((P - a) @ ab) / (ab @ ab), 0, 1); q = a + t[:, None] * ab
        d = np.linalg.norm(P - q, axis=1); m = d < best; best[m] = d[m]; Q[m] = q[m]
    return Q


def analyse(V, F, labels, verbose_list=0):
    """V (n,3) metres, F list of index tuples, labels per face. Returns dict of per-label stats + totals."""
    V = np.asarray(V, float)
    # the ray test runs per triangle (fan split, as the engine renders it): a strongly non-planar quad's centroid
    # is not on its surface, so per-polygon samples would hit the polygon itself
    TR = []; TP = []
    for i, f in enumerate(F):
        for k in range(1, len(f) - 1): TR.append((f[0], f[k], f[k + 1])); TP.append(i)
    TP = np.array(TP)
    bvh = BVHTree.FromPolygons([tuple(v) for v in V], TR, all_triangles=True)
    nT = len(TR)
    C_ = np.array([V[list(t)].mean(0) for t in TR])
    N = np.zeros((nT, 3)); AR = np.zeros(nT)
    for i, t in enumerate(TR):
        P = V[list(t)]; n = np.cross(P[1] - P[0], P[2] - P[0])
        a = np.linalg.norm(n); AR[i] = a / 2; N[i] = n / a if a > 1e-15 else 0
    nF = len(F)
    of = np.zeros(nT); ob = np.zeros(nT)
    for i in range(nT):
        n = N[i]
        if not n.any(): continue
        Bm = basis(n); D = HD @ Bm            # (K,3) world dirs around +n
        c = C_[i]
        for side, out in ((1, of), (-1, ob)):
            o = Vector(c + side * n * EPS); esc = 0
            for d in D:
                d = d * side
                if bvh.ray_cast(o, Vector(d), 3.0)[0] is None: esc += 1
            out[i] = esc / K_RAYS
    inv_t = (ob >= INV_OPEN_BACK) & (ob - of >= INV_MARGIN)
    # a polygon counts as inverted when its inverted triangles cover more than half of it
    inv_area = np.bincount(TP, AR * inv_t, nF); p_area = np.bincount(TP, AR, nF)
    inv = inv_area > .5 * p_area
    # winding consistency / manifoldness
    from collections import defaultdict
    E = defaultdict(list)
    for i, f in enumerate(F):
        for k in range(len(f)):
            a, b = f[k], f[(k + 1) % len(f)]
            E[(min(a, b), max(a, b))].append((i, a < b))
    flip_e = np.zeros(nF, int); nonman = 0; nonman_f = np.zeros(nF, int)
    for e, lst in E.items():
        if len(lst) > 2:
            nonman += 1
            for i, _ in lst: nonman_f[i] = 1
        elif len(lst) == 2 and lst[0][1] == lst[1][1]:
            flip_e[lst[0][0]] += 1; flip_e[lst[1][0]] += 1
    # duplicates (same vertex set) and coincident overlaps
    seen = {}; dup = np.zeros(nF, int)
    for i, f in enumerate(F):
        k = tuple(sorted(f))
        if k in seen: dup[i] = 1; dup[seen[k]] = 1
        else: seen[k] = i
    coin = np.zeros(nF, int)
    for i in range(nT):
        n = N[i]
        if not n.any() or coin[TP[i]]: continue
        for s in (1, -1):
            o = Vector(C_[i] + s * n * .0005)
            loc, hn, idx, dist = bvh.ray_cast(o, Vector(-s * n), .001)
            if idx is not None and TP[idx] != TP[i] and abs(dist - .0005) < .0001 and abs(np.dot(np.array(hn), n)) > .99:
                coin[TP[i]] = 1; break
    # inward-facing share for shell materials (area-weighted per polygon)
    segs = bone_segments(); Q = nearest_axis(C_, segs)
    radial = C_ - Q; rl = np.linalg.norm(radial, axis=1)
    inward_t = ((N * radial).sum(1) < 0) & (rl > .005)
    inward = np.bincount(TP, AR * inward_t, nF) > .5 * p_area
    AR = p_area
    PC = np.array([V[list(f)].mean(0) for f in F])
    PN = np.zeros((nF, 3)); np.add.at(PN, TP, N)
    PN = PN / np.maximum(np.linalg.norm(PN, axis=1, keepdims=True), 1e-12)
    pof = np.bincount(TP, of, nF) / np.maximum(np.bincount(TP, None, nF), 1)
    pob = np.bincount(TP, ob, nF) / np.maximum(np.bincount(TP, None, nF), 1)
    stats = {}
    labs = sorted(set(labels))
    lab_arr = np.array(labels)
    for L in labs + ['ALL']:
        m = np.ones(nF, bool) if L == 'ALL' else lab_arr == L
        s = dict(faces=int(m.sum()), inverted=int((inv & m).sum()), inverted_area_cm2=round(float(AR[inv & m].sum() * 1e4), 1),
                 winding_flip_faces=int(((flip_e > 0) & m).sum()), nonmanifold_faces=int((nonman_f.astype(bool) & m).sum()),
                 duplicate_faces=int((dup.astype(bool) & m).sum()), coincident_faces=int((coin.astype(bool) & m).sum()))
        if L == 'ALL' or any(L.startswith(x) for x in SHELL):
            s['inward_pct'] = round(100 * float((inward & m).sum()) / max(int(m.sum()), 1), 1)
        stats[L] = s
    stats['ALL']['nonmanifold_edges'] = nonman
    stats['_inv_idx'] = np.nonzero(inv)[0].tolist()
    if verbose_list:
        idx = np.nonzero(inv)[0]
        order = idx[np.argsort(-AR[idx])][:verbose_list]
        stats['_worst'] = [dict(label=labels[i], c=[round(float(x), 3) for x in PC[i]], n=[round(float(x), 2) for x in PN[i]],
                                open_front=round(float(pof[i]), 2), open_back=round(float(pob[i]), 2)) for i in order]
    return stats


# ---------------------------------------------------------------- sources
def load_fbx(path):
    for o in list(bpy.data.objects): bpy.data.objects.remove(o, do_unlink=True)
    for coll in (bpy.data.meshes, bpy.data.armatures, bpy.data.materials):
        for x in list(coll): coll.remove(x)
    bpy.ops.import_scene.fbx(filepath=path)
    dg = bpy.context.evaluated_depsgraph_get()
    V = []; F = []; labels = []; off = 0
    for o in bpy.context.scene.objects:
        if o.type != 'MESH': continue
        oe = o.evaluated_get(dg); me = oe.to_mesh()
        M = np.array(o.matrix_world)
        co = np.array([v.co[:] for v in me.vertices]); co = co @ M[:3, :3].T + M[:3, 3]
        V.append(co)
        names = [s.material.name if s.material else '?' for s in o.material_slots]
        for p in me.polygons:
            F.append(tuple(off + i for i in p.vertices)); labels.append(names[p.material_index] if names else '?')
        off += len(co); oe.to_mesh_clear()
    V = np.concatenate(V)
    h = V[:, 2].max() - V[:, 2].min()
    if h > 10: V = V / 100.0                 # centimetre import
    labels = [l.split('.')[0] for l in labels]
    return V, F, labels


def load_parts(name):
    """Debug: run build.py's geometry stage and capture the generator parts (no skinning / export)."""
    import rig, build
    cap = {}
    class Stop(Exception): pass
    def grab(nm, groups):
        cap.update(groups); raise Stop()
    rig.build_objects = grab
    try: build.build(name)
    except Stop: pass
    V = []; F = []; labels = []; off = 0
    for g, parts in cap.items():
        for p in parts:
            V.append(p.V); F += [tuple(i + off for i in f) for f in p.F]; off += len(p.V)
            m = p.mat if isinstance(p.mat, str) else None
            labels += [f'{g}:{p.name}'] * len(p.F)
    return np.concatenate(V), F, labels


def fmt(name, st, only_bad=False):
    lines = [f'== {name}']
    for L, s in st.items():
        if L.startswith('_'): continue
        if only_bad and L != 'ALL' and not (s['inverted'] or s['winding_flip_faces'] or s['coincident_faces'] or s['duplicate_faces'] or s['nonmanifold_faces']):
            continue
        extra = f" inward={s['inward_pct']}%" if 'inward_pct' in s else ''
        lines.append(f"  {L:34s} faces={s['faces']:6d} INVERTED={s['inverted']:5d} ({s['inverted_area_cm2']} cm2)"
                     f" flips={s['winding_flip_faces']} nonman={s['nonmanifold_faces']} dup={s['duplicate_faces']}"
                     f" coincident={s['coincident_faces']}{extra}")
    for w in st.get('_worst', []): lines.append(f'    worst: {w}')
    return '\n'.join(lines)


if __name__ == '__main__':
    args = sys.argv[1:]
    def opt(k, d=None):
        if k in args:
            i = args.index(k); v = args[i + 1]; del args[i:i + 2]; return v
        return d
    d = opt('--dir', CH); out = opt('--json'); nlist = int(opt('--list', 0))
    parts_mode = '--parts' in args
    if parts_mode: args.remove('--parts')
    names = args or CAST
    res = {}
    for n in names:
        t0 = time.time()
        V, F, labels = load_parts(n) if parts_mode else load_fbx(f'{d}/{n}/SK_{n}.fbx')
        st = analyse(V, F, labels, nlist)
        res[n] = st
        print(fmt(n, st, only_bad=parts_mode), f'  [{time.time() - t0:.0f}s]', flush=True)
    print('\nSUMMARY (inverted faces / area cm2 / winding-flip faces / coincident faces / non-manifold edges)')
    for n, st in res.items():
        a = st['ALL']
        print(f"  {n:5s} inverted={a['inverted']:5d} area={a['inverted_area_cm2']:8.1f}cm2 flips={a['winding_flip_faces']:4d} "
              f"coincident={a['coincident_faces']:4d} dup={a['duplicate_faces']} nonmanifold_edges={a['nonmanifold_edges']}")
    if out: json.dump(res, open(out, 'w'), indent=1)
