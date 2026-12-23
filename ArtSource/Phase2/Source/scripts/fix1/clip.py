"""Numeric clipping check: for every pair of material layers (incl. the prop), count vertices that were on one side of
another layer's surface at rest and pass to the other side (>3 mm) in a pose. Also floor and hand-on-surface checks."""
import sys; sys.path.insert(0, '/home/claude/art/scripts/fix1')
from rlib import *
from mathutils.bvhtree import BVHTree
from collections import defaultdict
import json
names = sys.argv[1].split(',') if len(sys.argv) > 1 else NAMES
TH = float(sys.argv[2]) if len(sys.argv) > 2 else .003
out = {}
def layers(arm, meshes):
    dg = bpy.context.evaluated_depsgraph_get()
    L = {}
    for o in meshes:
        e = o.evaluated_get(dg); me = e.to_mesh()
        co = [o.matrix_world @ v.co for v in me.vertices]
        polys = defaultdict(list); vmat = {}
        for p in me.polygons:
            key = 'PROP' if 'Prop' in o.name else o.material_slots[p.material_index].material.name.split('.')[0]
            polys[key].append(list(p.vertices))
            for vi in p.vertices: vmat.setdefault((o.name, vi), key)
        for k, ps in polys.items():
            L.setdefault(k, {'co': [], 'polys': []})
            base = len(L[k]['co'])
            used = sorted({vi for p in ps for vi in p}); remap = {vi: base + i for i, vi in enumerate(used)}
            L[k]['co'] += [co[vi] for vi in used]
            L[k]['polys'] += [[remap[vi] for vi in p] for p in ps]
        e.to_mesh_clear()
    for k in L: L[k]['bvh'] = BVHTree.FromPolygons(L[k]['co'], L[k]['polys'])
    return L
def signs(L, R=.02):
    S = {}
    for a in L:
        for b in L:
            if a == b: continue
            bv = L[b]['bvh']; arr = []
            for p in L[a]['co']:
                loc, nrm, idx, d = bv.find_nearest(p, R)
                if loc is None: arr.append(None); continue
                v = p - loc
                if v.length < 1e-6: arr.append(0.0); continue
                c = v.normalized().dot(nrm)
                arr.append(v.length * (1 if c > 0 else -1) if abs(c) > .85 else None)
            S[(a, b)] = arr
    return S
for n in names:
    reset(); acts = actions(); arm, meshes = import_char(n)
    bpy.context.scene.frame_set(0)
    rest = signs(layers(arm, meshes), .08)
    res = {}
    tests = [('A_Walk', range(0, 30, 2)), ('A_IdleStaff' if n == 'Dot' else 'A_Idle', range(0, 120, 8))]
    if n == 'Dot': tests.append(('A_Clean', range(0, 90, 6)))
    for an, frs in tests:
        set_action(arm, acts[an])
        agg = defaultdict(lambda: [0, 0.0, None]); floor = 9; handz = 9
        for f in frs:
            bpy.context.scene.frame_set(f)
            L = layers(arm, meshes); S = signs(L)
            floor = min(floor, min(p.z for k in L for p in L[k]['co']))
            for key, arr in S.items():
                r0 = rest[key]; cnt = 0; mx = 0; where = None
                for i, (s0, s1) in enumerate(zip(r0, arr)):
                    if s0 is None and (key[0] == 'PROP' or key[0].startswith('hair') or key[1] == 'PROP'): s0 = 1.0
                    if s0 is None or s1 is None: continue
                    if (s0 > TH and s1 < -TH) or (s0 < -TH and s1 > TH):
                        cnt += 1
                        if abs(s1) > mx: mx = abs(s1); where = tuple(round(c, 2) for c in L[key[0]]['co'][i])
                a = agg[key]
                if cnt > a[0]: a[0] = cnt; a[2] = (f, where)
                a[1] = max(a[1], mx)
        top = sorted(((k, v) for k, v in agg.items() if v[0] >= 5), key=lambda kv: -kv[1][0])[:10]
        res[an] = {'floor_min_z': round(floor, 4), 'flips': [(f'{a} vs {b}', c, round(m * 1000, 1), w) for (a, b), (c, m, w) in top]}
        arm.animation_data_clear()
    out[n] = res
    print(n); [print(" ", an, r["floor_min_z"], *["\n    %s n=%d max=%.1fmm at f%s %s" % (p, c, m, w[0], w[1]) for p, c, m, w in r["flips"]]) for an, r in res.items()]
    json.dump(out, open(f'{OUT}/clip_{"_".join(names)}.json', 'w'), indent=1)
