"""Skinning: voxel proxy + bone-heat weights, numpy k-nearest weight transfer, per-tag rules, export."""
import numpy as np, math, bpy
from ckit import *

DEFORM = [b for b in C.BONES if b != 'root']
HAIR_BONES = {'head', 'neck', 'spine_03', 'spine_02'}
RANGES = {}
DI = {b: i for i, b in enumerate(DEFORM)}


# ---------------------------------------------------------------- review fixes: weight rules per part
def hem_rule(V, W, pel=.6, z0=1.02, z1=.94, even=False):
    """Coat / jacket / apron skirts below the waist: pelvis-dominant, thighs blended smoothly across the centre
    line (0.2/0.2 at y=0), so the two halves can't tear apart at the centre back/front when walking.
    even=True: both thighs get (1-pel)/2 everywhere (apron skirt)."""
    V = A(V); W = W.copy()
    b = sstep(z0, z1, V[:, 2])
    if not (b > 0).any(): return W
    s = sstep(-.06, .06, V[:, 1])
    R = np.zeros_like(W)
    if not even:   # sides follow the legs a little more (fewer thigh poke-throughs at the side-front of the hem)
        pel = pel - .15 * sstep(.03, .09, np.abs(V[:, 1]))
    R[:, DI['pelvis']] = pel
    if even:
        R[:, DI['thigh_l']] = (1 - pel) / 2; R[:, DI['thigh_r']] = (1 - pel) / 2
    else:
        R[:, DI['thigh_l']] = (1 - pel) * s; R[:, DI['thigh_r']] = (1 - pel) * (1 - s)
    # keep the spine share that the vertex already had above the blend zone
    return W * (1 - b[:, None]) + R * b[:, None]


def hair_low_rule(V, W, z0=1.50, z1=1.42):
    """Lower part of long hair: 60% spine_03 / 40% neck, so it follows the back during the idle head turn."""
    V = A(V); W = W.copy(); b = sstep(z0, z1, V[:, 2])
    lo = sstep(z1, z1 - .07, V[:, 2])          # further down the back: 90% spine_03 (stays on the coat)
    R = np.zeros_like(W); R[:, DI['spine_03']] = .6 + .3 * lo; R[:, DI['neck']] = .4 - .3 * lo
    return W * (1 - b[:, None]) + R * b[:, None]


def bary_transfer(Pt, src_V, src_F, src_W):
    """Nearest-face interpolated weights (like a Data Transfer modifier, 'nearest face interpolated')."""
    from mathutils.bvhtree import BVHTree
    from mathutils import Vector
    tris = []
    for f in src_F:
        for k in range(1, len(f) - 1): tris.append((f[0], f[k], f[k + 1]))
    tris = np.array(tris)
    bvh = BVHTree.FromPolygons([tuple(v) for v in src_V], [tuple(int(i) for i in t) for t in tris])
    out = np.zeros((len(Pt), src_W.shape[1]))
    for i, p in enumerate(Pt):
        loc, n, idx, d = bvh.find_nearest(Vector(p))
        a, b, c = (src_V[j] for j in tris[idx]); q = A(loc)
        v0, v1, v2 = b - a, c - a, q - a
        d00, d01, d11 = v0 @ v0, v0 @ v1, v1 @ v1; d20, d21 = v2 @ v0, v2 @ v1
        den = max(d00 * d11 - d01 * d01, 1e-18)
        wb = (d11 * d20 - d01 * d21) / den; wc = (d00 * d21 - d01 * d20) / den
        wb, wc = np.clip(wb, 0, 1), np.clip(wc, 0, 1); wa = max(1 - wb - wc, 0)
        out[i] = wa * src_W[tris[idx][0]] + wb * src_W[tris[idx][1]] + wc * src_W[tris[idx][2]]
    return out


def leg_gate(V, W):
    """left/right leg gating (inner thighs touch in the proxy)."""
    y = A(V)[:, 1]
    for side, sgn in (('r', 1), ('l', -1)):
        cols = [DI[f'{b}_{side}'] for b in ('thigh', 'calf', 'foot', 'ball')]
        m = (y * sgn) > .02
        W[np.ix_(m, cols)] = 0
    return W


def source_weights(src, Ps, Ws):
    W = knn_transfer(src.V, Ps, Ws)
    W = leg_gate(src.V, W)
    if getattr(src, 'hem', None): W = hem_rule(src.V, W, **src.hem)
    return W


def build_objects(name, groups):
    """groups: {'Body': [parts], 'Prop': [parts]} -> objects + per-object vertex rule arrays."""
    out = {}
    for gname, parts in groups.items():
        if not parts: continue
        for p in parts:
            if p.uv is None: box_uv_world(p)
        jp = join_parts(f'{name}_{gname}', parts)
        o = to_object(jp)
        rules = []; ranges = []; n0 = 0
        for p in parts:
            rules += [(p.tag, p.bone)] * len(p.V)
            ranges.append((p, n0, n0 + len(p.V))); n0 += len(p.V)
        o['_ranges'] = 0
        RANGES[o.name] = ranges
        out[gname] = (o, rules, parts)
    return out


def proxy_weights(arm, f_union, voxel=.012):
    """Watertight proxy of the whole body from its SDF (surface nets) -> automatic (bone heat) weights.
    Returns (proxy vertex coords (N,3), weights (N, nb))."""
    V, F = S.surface_nets(f_union, (-.3, -.7, -.02), (.4, .7, 1.95), voxel)
    me = bpy.data.meshes.new('proxy'); me.from_pydata([tuple(v) for v in V], [], [tuple(int(i) for i in f) for f in F])
    me.validate()
    px = bpy.data.objects.new('proxy', me); bpy.context.scene.collection.objects.link(px)
    bpy.ops.object.select_all(action='DESELECT')
    px.select_set(True); arm.select_set(True); bpy.context.view_layer.objects.active = arm
    bpy.ops.object.parent_set(type='ARMATURE_AUTO')
    names = {g.index: g.name for g in px.vertex_groups}
    nv = len(me.vertices); W = np.zeros((nv, len(DEFORM)))
    for v in me.vertices:
        for g in v.groups:
            n = names[g.group]
            if n in DEFORM: W[v.index, DEFORM.index(n)] = g.weight
    co = np.array([v.co[:] for v in me.vertices])
    bad = (W.sum(1) < 1e-6).sum()
    print(f'proxy: {nv} verts, {bad} unweighted')
    bpy.data.objects.remove(px, do_unlink=True)
    return co, W


def knn_transfer(Pt, Ps, Ws, k=6, chunk=2000):
    out = np.zeros((len(Pt), Ws.shape[1]))
    ok = Ws.sum(1) > 1e-6; Ps = Ps[ok]; Ws = Ws[ok]
    for i in range(0, len(Pt), chunk):
        Q = Pt[i:i + chunk]
        d2 = ((Q[:, None, :] - Ps[None, :, :]) ** 2).sum(-1)
        idx = np.argpartition(d2, k, axis=1)[:, :k]
        dd = np.take_along_axis(d2, idx, 1)
        w = 1 / (np.sqrt(dd) + 1e-4) ** 2
        w /= w.sum(1, keepdims=True)
        out[i:i + chunk] = (Ws[idx] * w[..., None]).sum(1)
    return out


def apply_rules(o, rules, W):
    """Per-vertex rules: rigid bone -> 100%; hair -> restricted bones; else as transferred."""
    hb = [DEFORM.index(b) for b in HAIR_BONES]
    for i, (tag, bone) in enumerate(rules):
        if bone:
            W[i] = 0; W[i, DEFORM.index(bone)] = 1
        elif tag == 'hair':
            w = np.zeros_like(W[i]); w[hb] = W[i, hb]
            if w.sum() < 1e-4: w[DEFORM.index('head')] = 1
            W[i] = w
        elif tag == 'headgear':
            W[i] = 0; W[i, DEFORM.index('head')] = 1
    co = np.array([v.co[:] for v in o.data.vertices])
    W = leg_gate(co, W)
    # per-part review-fix rules
    for p, a, b in RANGES.get(o.name, []):
        if p.bone: continue
        if getattr(p, 'follow', None) is not None:
            sv, sf, sw = p.follow
            W[a:b] = bary_transfer(co[a:b], sv, sf, sw)
        if getattr(p, 'hem', None): W[a:b] = hem_rule(co[a:b], W[a:b], **p.hem)
        if getattr(p, 'hair_low', False): W[a:b] = hair_low_rule(co[a:b], W[a:b])
        if getattr(p, 'fixed_w', None):
            W[a:b] = 0
            for bn, x in p.fixed_w.items(): W[a:b, DI[bn]] = x
        if getattr(p, 'blend_w', None) is not None:
            fn = p.blend_w; W[a:b] = fn(co[a:b], W[a:b])
    s0 = W.sum(1) < 1e-6
    W[s0, DEFORM.index('pelvis')] = 1e-3
    # top-4, normalise
    idx = np.argsort(-W, 1)[:, 4:]
    np.put_along_axis(W, idx, 0, 1)
    W[W < .01] = 0
    s = W.sum(1, keepdims=True); W /= np.where(s > 0, s, 1)
    return W


def write_weights(o, W):
    for g in list(o.vertex_groups): o.vertex_groups.remove(g)
    for j, b in enumerate(DEFORM):
        idx = np.nonzero(W[:, j] > 0)[0]
        if len(idx) == 0: continue
        g = o.vertex_groups.new(name=b)
        for i in idx: g.add([int(i)], float(W[i, j]), 'REPLACE')


def skin(arm, objs, f_union, smooth_tags=None, sources=None):
    """sources: {key: Part} weight-source surfaces (e.g. the jacket torso before its front is cut open). Parts
    with .follow_key = key get nearest-face interpolated weights from them (all layers then deform identically)."""
    Ps, Ws = proxy_weights(arm, f_union)
    SRC = {}
    for key, sp in (sources or {}).items():
        SRC[key] = (sp.V, sp.F, source_weights(sp, Ps, Ws))
    for gname, (o, rules, parts) in objs.items():
        for p in parts:
            k = getattr(p, 'follow_key', None)
            if k is not None and k in SRC: p.follow = SRC[k]
    for gname, (o, rules, parts) in objs.items():
        co = np.array([v.co[:] for v in o.data.vertices])
        need = [i for i, (t, b) in enumerate(rules) if not b]
        W = np.zeros((len(co), len(DEFORM)))
        if need:
            W[need] = knn_transfer(co[need], Ps, Ws)
        W = apply_rules(o, rules, W)
        write_weights(o, W)
        o.parent = arm
        m = o.modifiers.new('Armature', 'ARMATURE'); m.object = arm
        C.limit_weights(o)
    probs = C.check_rig([o for o, r, p in objs.values()], arm)
    return probs


def pose(arm, rots):
    """rots: {bone: (x, y, z) degrees, local euler}"""
    for pb in arm.pose.bones:
        pb.rotation_mode = 'XYZ'; pb.rotation_euler = (0, 0, 0)
    for b, r in rots.items():
        pb = arm.pose.bones[b]; pb.rotation_mode = 'XYZ'
        pb.rotation_euler = [math.radians(x) for x in r]
    bpy.context.view_layer.update()
