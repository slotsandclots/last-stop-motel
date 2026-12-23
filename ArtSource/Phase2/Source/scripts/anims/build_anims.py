"""Builds the five shared character animations on the charkit skeleton, saves anims.blend, exports A_*.fbx.
Run: /home/claude/bvenv/bin/python -I /home/claude/art/scripts/anims/build_anims.py [names...]"""
import sys, os, math
sys.path.insert(0, '/home/claude/art/scripts'); sys.path.insert(0, '/home/claude/art/scripts/anims')
import bpy
import numpy as np
import charkit as C
import core
from core import mat_to_quat

assert [(n, p, tuple(map(float, h)), tuple(map(float, t))) for n, p, h, t in C.SKELETON] == \
       [(n, p, tuple(map(float, h)), tuple(map(float, t))) for n, p, h, t in core.SKELETON], 'skeleton copy out of date'

import walk, hurry, idle, clean, mannequin

ANIMS = {   # name: (pose function f -> Pose, last frame N; frames 0..N with N == 0 pose)
    'Walk': (lambda f: walk.walk_pose(f)[0], walk.N),
    'Hurry': (lambda f: hurry.hurry_pose(f)[0], hurry.N),
    'Idle': (idle.guest_idle, idle.N),
    'IdleStaff': (idle.staff_idle, idle.N),
    'Clean': (clean.clean_pose, clean.N),
}


def fresh_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.fps = 30; sc.render.fps_base = 1
    # linear keys: between the baked frames Blender then interpolates like Unreal (per-key, no overshoot)
    bpy.context.preferences.edit.keyframe_new_interpolation_type = 'LINEAR'
    return sc


def bake(arm, name, fn, N):
    Rr = {b.name: np.array(b.matrix_local.to_3x3()) for b in arm.data.bones}
    act = bpy.data.actions.new('A_' + name); act.use_fake_user = True
    arm.animation_data_create(); arm.animation_data.action = act
    for pb in arm.pose.bones: pb.rotation_mode = 'QUATERNION'
    prev = {}
    poses = [fn(float(f)) for f in range(N)]
    poses.append(poses[0])                                   # frame N == frame 0 pose (seamless loop)
    for f, ps in enumerate(poses):
        for pb in arm.pose.bones:
            n = pb.name
            q = mat_to_quat(ps.basis(n, Rr)) if n != 'root' else np.array([1., 0, 0, 0])
            if n in prev and q @ prev[n] < 0: q = -q
            if f == N: q = first[n] if first[n] @ prev[n] >= 0 else -first[n]
            prev[n] = q
            pb.rotation_quaternion = q
            pb.keyframe_insert('rotation_quaternion', frame=f, group=n)
            if n in ('root', 'pelvis'):
                loc = Rr[n].T @ ps.pelvis_offset if n == 'pelvis' else np.zeros(3)
                pb.location = loc; pb.keyframe_insert('location', frame=f, group=n)
            pb.scale = (1, 1, 1)
        if f == 0: first = dict(prev)
    for layer in act.layers:
        for strip in layer.strips:
            for cb in strip.channelbags:
                for fc in cb.fcurves:
                    for k in fc.keyframe_points: k.interpolation = 'LINEAR'
    return act, poses


def verify_fk(arm, poses, frames):
    sc = bpy.context.scene; err = 0
    for f in frames:
        sc.frame_set(f)
        for pb in arm.pose.bones:
            e = np.linalg.norm(np.array(pb.head) - poses[f].H[pb.name]); err = max(err, e)
            e = np.linalg.norm(np.array(pb.tail) - poses[f].tail(pb.name)); err = max(err, e)
    return err


def main(names):
    assert set(names) == set(ANIMS), 'build all actions together: anims.blend is rebuilt from scratch'
    sc = fresh_scene()
    arm = C.build_armature()
    results = {}
    for name in names:
        fn, N = ANIMS[name]
        act, poses = bake(arm, name, fn, N)
        err = verify_fk(arm, poses, range(0, N + 1, max(1, N // 10)))
        print(f'[{name}] frames 0..{N}  action range {tuple(act.frame_range)}  max FK mismatch {err * 1000:.3f} mm')
        results[name] = act
    # export each action
    for name, act in results.items():
        C.export_anim(arm, act, name)
        print('exported', f'{C.ANIM}/A_{name}.fbx')
    # mannequin + floor for the review blend
    arm.animation_data.action = results.get('Walk', next(iter(results.values())))
    mannequin.build(arm, 'bag'); mannequin.floor()
    for ob in mannequin.build(arm, 'caddy'):          # Dot's caddy stand-in (hidden; swap with MQ_bag for her anims)
        if ob.name.startswith(('MQ_caddy', 'MQ_spray')): ob.hide_viewport = ob.hide_render = True
        else: bpy.data.objects.remove(ob)
    sc.frame_start, sc.frame_end = 0, int(arm.animation_data.action.frame_range[1])
    bpy.ops.wm.save_as_mainfile(filepath=f'{C.ANIM}/anims.blend')
    print('saved', f'{C.ANIM}/anims.blend')


if __name__ == '__main__':
    args = [a for a in sys.argv[1:] if a in ANIMS]
    main(args or list(ANIMS))
