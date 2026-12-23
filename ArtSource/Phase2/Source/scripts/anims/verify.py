"""Verification: (1) walk and hurry foot sampling from the baked actions in anims.blend -> review/walk_feet.txt and
review/hurry_feet.txt
(2) FBX round trip: re-import each A_*.fbx into an empty scene, check bones == SKELETON and frame ranges,
and compare the re-imported walk feet with the blend.
Run: python -I verify.py"""
import sys, math, glob, os
sys.path.insert(0, '/home/claude/art/scripts'); sys.path.insert(0, '/home/claude/art/scripts/anims')
import bpy
import numpy as np
from mathutils import Vector

BLEND = '/home/claude/art/phase1/anims/anims.blend'
ANIM = '/home/claude/art/phase1/anims'
REV = '/home/claude/art/phase1/review'
HEEL = Vector((-.075, 0, -.09))     # virtual heel point (shoe sole under/behind the ankle), offset from foot head
TIP = Vector((.105, 0, -.019))      # shoe tip (front of the rounded toe), offset from the ball joint (A_Hurry pivot)
CYCLES = {'A_Walk': dict(N=30, stride=1.92, out=f'{REV}/walk_feet.txt'),
          'A_Hurry': dict(N=22, stride=2.80, out=f'{REV}/hurry_feet.txt')}
N = 30; V = 1.92 / N; STRIDE = 1.92; NAME = 'A_Walk'


def use(name):
    global N, V, STRIDE, NAME
    c = CYCLES[name]; N = c['N']; STRIDE = c['stride']; V = STRIDE / N; NAME = name
    return c['out']


def sample(arm, frames):
    sc = bpy.context.scene; rows = []
    for f in frames:
        sc.frame_set(int(math.floor(f)), subframe=f - math.floor(f))
        r = {}
        for s in 'lr':
            fb = arm.pose.bones[f'foot_{s}']; bb = arm.pose.bones[f'ball_{s}']
            M = arm.matrix_world
            # heel: rigid point of the foot bone; rest offset rotated by the foot's pose rotation
            rest = arm.data.bones[f'foot_{s}'].matrix_local
            heel_rest = rest.translation + HEEL
            heel = M @ (fb.matrix @ rest.inverted() @ heel_rest)
            brest = arm.data.bones[f'ball_{s}'].matrix_local
            tip = M @ (bb.matrix @ brest.inverted() @ (brest.translation + TIP))
            r[s] = dict(ankle=np.array(M @ fb.head), ball=np.array(M @ bb.head), toe=np.array(M @ bb.tail), heel=np.array(heel),
                        tip=np.array(tip))
        r['pelvis'] = np.array(M @ arm.pose.bones['pelvis'].head); r['root'] = np.array(M @ arm.pose.bones['root'].head)
        rows.append((f, r))
    return rows


REST_Z = {'heel': 0.0, 'ball': .025, 'toe': .025, 'tip': .006}


def points():
    return ('heel', 'ball', 'toe') if NAME == 'A_Walk' else ('heel', 'ball', 'tip')


def foot_report(rows, out):
    L = []
    P = lambda *a: L.append(' '.join(str(x) for x in a))
    P(f'{NAME} foot sampling (world space, Blender metres; +X = travel direction). Expected planted-point velocity:')
    P(f'  -{STRIDE:.2f} m per {N}-frame cycle = {-V:.5f} m/frame. A point counts as planted when its Z is within 1 mm of its')
    if NAME == 'A_Walk':
        P('  rest height (heel sole point 0.000, ball joint 0.025, toe tip = ball_* tail 0.025).')
    else:
        P('  rest height (heel sole point 0.000, ball joint 0.025, shoe tip 0.006 = ball joint + (0.105, 0, -0.019), the')
        P('  front of the rounded shoe toe, which is the toe-off pivot in A_Hurry).')
    P('')
    tp = points()[2]
    P(f'frame | L: ankle(x,z) ball(x,z) {tp} z heel z | R: ankle(x,z) ball(x,z) {tp} z heel z | pelvis z')
    for f, r in rows:
        if abs(f - round(f)) > 1e-6: continue
        def g(s): d = r[s]; return f"{d['ankle'][0]:+.3f},{d['ankle'][2]:.3f}  {d['ball'][0]:+.3f},{d['ball'][2]:.3f}  {d[tp][2]:.3f}  {d['heel'][2]:.3f}"
        P(f'{int(f):3d} | {g("l")} | {g("r")} | {r["pelvis"][2]:.4f}')
    P('')
    stats = {}
    for s in 'lr':
        P(f'--- {s.upper()} foot: per-frame X velocity of planted points (m/frame) ---')
        for pt in points():
            v = []
            for (f0, a), (f1, b) in zip(rows[:-1], rows[1:]):
                za, zb = a[s][pt][2], b[s][pt][2]
                if za <= REST_Z[pt] + 1e-3 and zb <= REST_Z[pt] + 1e-3:
                    v.append((f0, f1, (b[s][pt][0] - a[s][pt][0]) / (f1 - f0), max(za, zb)))
            if v:
                frs = sorted(set([x[0] for x in v] + [x[1] for x in v]))
                vel = np.array([x[2] for x in v])
                P(f'  {pt:5s} planted over frames {frs[0]:g}..{frs[-1]:g} ({len(v)} intervals): mean {vel.mean():+.5f}  '
                  f'min {vel.min():+.5f}  max {vel.max():+.5f}  -> {vel.mean() * N:+.4f} m/cycle '
                  f'(error {abs(vel - (-V)).max() * 1000:.3f} mm/frame max, {abs(vel.mean() * N + STRIDE) * 1000:.2f} mm/cycle mean)')
                stats[(s, pt)] = vel
        lo = {k: min(r[s][k][2] for _, r in rows) for k in ('ankle', 'ball', 'toe', 'heel', 'tip')}
        P(f'  lowest Z over the cycle: ankle(foot_{s}) {lo["ankle"]:.4f}  ball_{s} joint {lo["ball"]:.4f}  '
          f'ball_{s} tail {lo["toe"]:.4f}  shoe tip {lo["tip"]:.4f}  heel sole point {lo["heel"]:.4f}')
        stats[(s, 'low')] = lo
    pz = [r['pelvis'][2] for _, r in rows]; px = [r['pelvis'][0] for _, r in rows]; rx = [abs(r['root']).max() for _, r in rows]
    P('')
    P(f'pelvis Z range {min(pz):.4f}..{max(pz):.4f} (bob {100 * (max(pz) - min(pz)):.2f} cm); pelvis X range '
      f'{min(px):+.4f}..{max(px):+.4f} (in place); root max |offset| {max(rx):.6f}')
    allv = np.concatenate([v for k, v in stats.items() if k[1] != 'low'])
    P(f'ALL planted intervals: worst deviation from {-V:.5f} m/frame = {abs(allv + V).max() * 1000:.3f} mm/frame '
      f'(= {abs(allv + V).max() * N * 1000:.2f} mm over a cycle-rate), mean slide rate {allv.mean() * N:+.5f} m/cycle')
    open(out, 'w').write('\n'.join(L) + '\n'); print('\n'.join(L))
    return allv


def fbx_roundtrip():
    sys.path.insert(0, '/home/claude/art/scripts')
    import core
    want = [b[0] for b in core.SKELETON]
    res = []
    for path in sorted(glob.glob(f'{ANIM}/A_*.fbx')):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=path, use_anim=True, anim_offset=0.0, ignore_leaf_bones=False,
                                 automatic_bone_orientation=False)
        arms = [o for o in bpy.data.objects if o.type == 'ARMATURE']
        others = [o.name for o in bpy.data.objects if o.type != 'ARMATURE']
        a = arms[0]; names = [b.name for b in a.data.bones]
        act = a.animation_data.action if a.animation_data else None
        rng = tuple(act.frame_range) if act else None
        # hierarchy matches the skeleton? (an animation-only FBX has no bind pose, so the importer's 'rest' is the
        # exported current-frame pose; Unreal uses the Skeleton's reference pose + these curves)
        rest_err = [n for n, p, h, t in core.SKELETON if (a.data.bones[n].parent.name if a.data.bones[n].parent else None) != p]
        ok = sorted(names) == sorted(want) and len(arms) == 1
        res.append((os.path.basename(path), ok, len(names), rng, [n for n in names if n not in want],
                    [n for n in want if n not in names], others, rest_err, a.name))
        nm = os.path.basename(path)[:-4]
        if nm in CYCLES:
            use(nm); rows = sample(a, [float(f) for f in range(N + 1)])
            res[-1] = res[-1] + (rows,)
    return res


def subframe_check(arm):
    sub = sample(arm, [f / 4 for f in range(4 * N + 1)])
    sv = []
    for s in 'lr':
        for pt in points():
            for (f0, a), (f1, b) in zip(sub[:-1], sub[1:]):
                if a[s][pt][2] <= REST_Z[pt] + 1e-3 and b[s][pt][2] <= REST_Z[pt] + 1e-3:
                    sv.append((b[s][pt][0] - a[s][pt][0]) / (f1 - f0))
    sv = np.array(sv)
    return ['', 'Quarter-frame sampling (Blender key interpolation between baked keys; Unreal interpolates per-bone '
                'rotations similarly):',
            f'  planted intervals {len(sv)}: mean {sv.mean() * N:+.4f} m/cycle, worst per-interval deviation '
            f'{abs(sv + V).max() * 1000:.2f} mm/frame; lowest ball/{points()[2]}/heel z at subframes: '
            f"{min(r[s]['ball'][2] for _, r in sub for s in 'lr'):.4f} / "
            f"{min(r[s][points()[2]][2] for _, r in sub for s in 'lr'):.4f} / "
            f"{min(r[s]['heel'][2] for _, r in sub for s in 'lr'):.4f}"]


if __name__ == '__main__':
    bpy.ops.wm.open_mainfile(filepath=BLEND)
    arm = bpy.data.objects['Armature']
    base = {}
    for name in CYCLES:
        out = use(name)
        arm.animation_data.action = bpy.data.actions[name]
        rows = sample(arm, [float(f) for f in range(N + 1)])
        foot_report(rows, out)
        base[name] = rows
        L = subframe_check(arm)
        open(out, 'a').write('\n'.join(L) + '\n'); print('\n'.join(L))
    rt = fbx_roundtrip()
    L = ['', 'FBX round trip (re-import each A_*.fbx into an empty scene):']
    for r in rt:
        L.append(f'  {r[0]}: bones {r[2]} match SKELETON={r[1]} extra={r[4]} missing={r[5]} non-armature objects={r[6]} '
                 f'action frame range={r[3]} parent mismatches={r[7]} (armature object "{r[8]}")')
        nm = r[0][:-4]
        if len(r) > 9:
            fr = r[9]; rows = base[nm]
            d = max(np.abs(fr[i][1][s][k] - rows[i][1][s][k]).max() for i in range(len(rows)) for s in 'lr'
                    for k in ('ankle', 'ball'))
            L.append(f'    re-imported {nm} vs blend: max ankle/ball joint position difference {d * 1000:.3f} mm over frames 0..{len(rows) - 1}')
    for name, c in CYCLES.items():
        open(c['out'], 'a').write('\n'.join(L) + '\n')
    print('\n'.join(L))
