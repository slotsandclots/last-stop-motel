"""Grid-search thumb angles so the thumb tip closes over the index finger (rest hand frame)."""
import bpy, sys, math, json, itertools
from mathutils import Vector, Quaternion
sys.path.insert(0, '/home/claude/art/scripts/mpfb_ingame')
import rig as RG
bpy.ops.wm.open_mainfile(filepath='/home/claude/art/mpfb_ingame/work/prep.blend')
R = RG.Rig(bpy.data.objects['Armature']); restq = R.restq; Y = Vector((0, 1, 0))
def head(n): return R.rest[n].translation.copy()
d0 = (restq['hand_r'].to_matrix() @ Y).normalized()
k0 = (head('pinky_01_r') - head('index_01_r')); k0 = (k0 - d0 * k0.dot(d0)).normalized()
n0 = d0.cross(k0)    # palm normal
def pose(a1, a2, a3, ax1):
    fr = R.rest_frame()
    for f in ['index', 'middle', 'ring', 'pinky']:
        for j, ang in ((1, -78), (2, -95), (3, -55)):
            b = f'{f}_0{j}_r'; p = R.parent[b]
            fr['Q'][b] = Quaternion(k0, math.radians(ang)) @ fr['Q'][p] @ R.rel[b].to_quaternion()
    axes = {'d': d0, 'k': k0, 'n': n0}
    for j, ang in ((1, a1), (2, a2), (3, a3)):
        b = f'thumb_0{j}_r'; p = R.parent[b]
        ax = axes[ax1] if j == 1 else k0
        fr['Q'][b] = Quaternion(ax, math.radians(ang)) @ fr['Q'][p] @ R.rel[b].to_quaternion()
    W = R.fk(fr)
    tip = W['thumb_03_r'].translation + W['thumb_03_r'].to_3x3() @ Vector((0, .025, 0))
    return W, tip
# target: thumb tip resting on the middle phalanx of the index/middle finger, on the outside of the curl (back of fingers)
W0, _ = pose(0, 0, 0, 'd')
tgt = (W0['index_02_r'].translation + W0['middle_02_r'].translation) / 2 + n0 * .014
best = None
for ax1 in 'dkn':
    for a1, a2, a3 in itertools.product(range(-100, 61, 10), range(-90, 61, 10), range(-90, 61, 10)):
        W, tip = pose(a1, a2, a3, ax1)
        # keep the thumb out of the palm: thumb_02 head should stay on the palm side but not inside the fingers
        e = (tip - tgt).length + .002 * (abs(a2) + abs(a3)) / 10
        if best is None or e < best[0]: best = (e, ax1, a1, a2, a3, tuple(round(x, 3) for x in tip))
print('target', tuple(round(x, 3) for x in tgt), 'best', best)
