"""Quick look at the raw retargeted UAL gaits on Ben: length, pelvis drift, foot stance speed."""
import bpy, sys, numpy as np
sys.path.insert(0, '/home/claude/art/scripts/mpfb_ingame')
import rig as RG
bpy.ops.wm.open_mainfile(filepath='/home/claude/art/mpfb_ingame/work/prep.blend')
arm = bpy.data.objects['Armature']
R = RG.Rig(arm)
src, _ = RG.import_ual()
rt = RG.Retarget(R, src)
for clip in sys.argv[1:]:
    act = rt.use(clip)
    L = act.frame_range[1]
    n = int(round(L))
    print('==', clip, 'range', tuple(act.frame_range))
    rows = []
    for f in range(n + 1):
        fr = rt.sample(f)
        W = R.fk(fr)
        rows.append([*fr['P'], *W['ball_l'].translation, *W['ball_r'].translation, *(W['ball_l'] @ Vector_t).translation] if False else
                    [*fr['P'], *W['ball_l'].translation, *W['ball_r'].translation, *W['head'].translation])
    a = np.array(rows)
    print('pelvis x range', a[:, 0].min().round(3), a[:, 0].max().round(3), 'first/last', a[0, :3].round(3), a[-1, :3].round(3))
    print('pelvis z range', a[:, 2].min().round(3), a[:, 2].max().round(3))
    for side, c in (('l', 3), ('r', 6)):
        x, z = a[:, c], a[:, c + 2]
        st = z < z.min() + .02
        v = np.gradient(x) * RG.FPS
        print(side, 'ball z min', z.min().round(3), 'stance frames', np.nonzero(st)[0].tolist())
        print('   stance vx', v[st].round(2).tolist())
    print('head z', a[:, 11].min().round(3), a[:, 11].max().round(3))
