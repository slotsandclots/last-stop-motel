"""Generated guests QA extra (also runs on the hand-made cast for a baseline): inverted visible shells.
Per mesh, rest pose: a face is 'inward' when its normal points toward the nearest bone segment (normal . radial < -0.25);
reports the inward area fraction. Cards (hair, brows, lashes) are two-sided and skipped.
python -I genqa.py <Name>  -> work/genqa.json"""
import bpy, sys, json, numpy as np
sys.path.insert(0, '/home/claude/art/scripts/phase2')
import p2ctx as X
NAME = sys.argv[-1]
bpy.ops.wm.open_mainfile(filepath=f'{X.out_dir(NAME)}/{NAME}.blend')
arm = bpy.data.objects['Armature']
segs = [(np.array(b.head_local), np.array(b.tail_local)) for b in arm.data.bones if b.name != 'Root' and b.use_deform]
A = np.array([s[0] for s in segs]); B = np.array([s[1] for s in segs]); AB = B - A; L2 = np.maximum((AB * AB).sum(1), 1e-9)
res = {}
for o in bpy.data.objects:
    if o.type != 'MESH' or o.parent != arm: continue
    role = o.name.split('_', 1)[-1]
    if role in ('hair', 'eyebrows', 'eyelashes', 'Bag', 'eyes'): continue
    me = o.data; n = len(me.polygons)
    if not n: continue
    C = np.empty(n * 3); me.polygons.foreach_get('center', C); C = C.reshape(-1, 3)
    N = np.empty(n * 3); me.polygons.foreach_get('normal', N); N = N.reshape(-1, 3)
    S = np.empty(n); me.polygons.foreach_get('area', S)
    inward = np.zeros(n, bool)
    for i0 in range(0, n, 4000):
        c = C[i0:i0 + 4000]
        t = np.clip(((c[:, None, :] - A[None]) * AB[None]).sum(-1) / L2[None], 0, 1)
        P = A[None] + t[..., None] * AB[None]
        d = ((c[:, None, :] - P) ** 2).sum(-1); k = d.argmin(1)
        rad = c - P[np.arange(len(c)), k]; rad /= np.maximum(np.linalg.norm(rad, axis=1, keepdims=True), 1e-9)
        inward[i0:i0 + 4000] = (N[i0:i0 + 4000] * rad).sum(1) < -.25
    res[role] = round(float(S[inward].sum() / max(S.sum(), 1e-12)), 4)
json.dump(dict(inward_area_fraction=res), open(f'{X.work_dir(NAME)}/genqa.json', 'w'), indent=1)
print('GENQA', NAME, json.dumps(res))
