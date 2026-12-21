"""Checks the actions on the real character meshes (SK_<Name>.fbx, read only):
- lowest body vertex Z per action (soles vs the floor),
- prop (bag / caddy) vertices that pass inside the body surface (penetration depth),
- A_Clean: lowest left-hand (palm) vertex vs the 0.875 m surface.
Run: python -I meshcheck.py Name:Action[,Action] ..."""
import sys
sys.path.insert(0, '/home/claude/art/scripts/review_p1')
from rlib import *
from mathutils.bvhtree import BVHTree
import numpy as np


def evaluated(o):
    dg = bpy.context.evaluated_depsgraph_get(); e = o.evaluated_get(dg); me = e.to_mesh()
    co = np.array([tuple(o.matrix_world @ v.co) for v in me.vertices]); polys = [list(p.vertices) for p in me.polygons]
    e.to_mesh_clear(); return co, polys


import os
BLEND = os.environ.get('ANIMS_BLEND', f'{P1}/anims/anims.blend')


def load_actions():
    with bpy.data.libraries.load(BLEND, link=False) as (src, dst):
        dst.actions = list(src.actions)
    return {a.name: a for a in dst.actions}


def check(name, an):
    reset(); acts = load_actions(); arm, meshes = import_char(name); set_action(arm, acts[an])
    body = [o for o in meshes if 'Body' in o.name][0]; prop = [o for o in meshes if 'Prop' in o.name][0]
    gi = {g.index: g.name for g in body.vertex_groups}
    hand = [v.index for v in body.data.vertices if sum(g.weight for g in v.groups if gi[g.group] == 'hand_l') > .5]
    dom = {}
    for v in body.data.vertices:
        if v.groups: dom[v.index] = gi[max(v.groups, key=lambda g: g.weight).group]
    N = int(acts[an].frame_range[1])
    lowinfo = []; peninfo = []; gaps = []
    low = []; pen = []; palm = []
    for f in range(N):
        bpy.context.scene.frame_set(f)
        bc, bp = evaluated(body); pc, _ = evaluated(prop)
        low.append(bc[:, 2].min()); i = int(np.argmin(bc[:, 2])); lowinfo.append((dom.get(i), tuple(np.round(bc[i], 3))))
        bvh = BVHTree.FromPolygons([tuple(c) for c in bc], bp)
        worst = 0.; cnt = 0; gap = 9.
        for c in pc:
            loc, nrm, idx, d = bvh.find_nearest(c, .06)
            if loc is None: continue
            vi0 = body.data.polygons[idx].vertices[0]
            if dom.get(vi0) not in ('prop_r', 'hand_r', 'lowerarm_r'): gap = min(gap, d)
            vi0 = body.data.polygons[idx].vertices[0] if idx < len(body.data.polygons) else None
            if dom.get(vi0) in ('prop_r', 'hand_r'): continue          # the hand gripping the handle
            v = np.array(c) - np.array(loc)
            if v @ np.array(nrm) < 0 and .002 < d < .025:
                cnt += 1
                if d > worst:
                    worst = d; vi = body.data.polygons[idx].vertices[0] if idx < len(body.data.polygons) else None
                    wi = (f, dom.get(vi), tuple(np.round(c, 3)))
        if cnt: peninfo.append(wi)
        pen.append((cnt, worst)); gaps.append(gap)
        if hand: palm.append(bc[hand, 2].min())
    out = [f'{name} {an}: frames 0..{N - 1}']
    out.append(f'  lowest body vertex z: {min(low):+.4f} m (frame {int(np.argmin(low))}, {lowinfo[int(np.argmin(low))]})')
    pc_ = [p[0] for p in pen]
    out.append(f'  prop verts inside the body (2-25 mm deep by the nearest-face normal; deeper hits are open-mesh false positives): max {max(pc_)} verts, deepest {1000 * max(p[1] for p in pen):.1f} mm; '
               f'frames with any: {[f for f, p in enumerate(pen) if p[0]]}')
    out.append(f'  closest prop-to-body distance (excl. the right hand/forearm, within 6 cm): {1000 * min(gaps):.0f} mm' if min(gaps) < 9 else '  prop is more than 6 cm from the body on every frame (excl. the right hand/forearm)')
    if peninfo: out.append('  deepest per frame (frame, body bone, prop vert): ' + '; '.join(map(str, peninfo[::max(1, len(peninfo) // 6)])))
    if an == 'A_Clean':
        out.append(f'  lowest left-hand vertex z: {min(palm):.4f}..{max(palm):.4f} m (surface top 0.875)')
    print('\n'.join(out)); return '\n'.join(out)


if __name__ == '__main__':
    res = []
    for arg in sys.argv[1:]:
        n, an = arg.split(':')
        for a in an.split(','): res.append(check(n, a))
    print('=====\n' + '\n'.join(res))
