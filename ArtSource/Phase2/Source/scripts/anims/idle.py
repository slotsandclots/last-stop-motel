"""A_Idle (guest at the counter, bag in the right hand) and A_IdleStaff (Dot in the lobby, caddy in the right hand).
Both 120-frame (4 s) loops; every curve is periodic in 120 frames, frame 120 == frame 0."""
import math
import numpy as np
from core import *
from walk import frac_rot

N = 120


def S(keys):
    return periodic_spline(keys, N)


def plant_leg(ps, s, ankle, toe_out, pitch=0., pivot='flat'):
    """foot on the floor at ankle (x, y) with yaw toe_out. pitch>0 lifts the toes, rotating about the heel."""
    Rt = Rz(toe_out)
    a = np.array([ankle[0], ankle[1], HEAD['foot_l'][2]])
    if pitch:
        heel = a + Rt @ HEEL_OFS; Rf = Rt @ Ry(-pitch); a = heel - Rf @ HEEL_OFS
    else:
        Rf = Rt
    pole = Rt @ np.array([1., .12 * (1 if s == 'l' else -1), 0])
    return ps.leg(s, a, Rf, Rf, pole=pole, min_bend=3.)


def spine_to(ps, C, weights=(.3, .35, .35)):
    rel = ps.Rw['pelvis'].T @ C
    for n, k in zip(('spine_01', 'spine_02', 'spine_03'), weights):
        ps.local(n, frac_rot(rel, k))


def head_to(ps, Hd, neck=.4):
    relh = ps.Rw['spine_03'].T @ Hd
    ps.local('neck', frac_rot(relh, neck)); ps.local('head', ps.Rw['neck'].T @ Hd)


def hang_arm(ps, s, add, fwd, elbow, hand_curl=6., world=False, clav=I3):
    """arm hanging: adducted 'add' deg from the A-pose rest, swung forward 'fwd', elbow bent 'elbow'.
    world=True: the upper arm's orientation is given in world axes (ignores torso lean, e.g. a heavy caddy)."""
    sg = 1 if s == 'l' else -1
    ps.local(f'clavicle_{s}', clav)
    d = TAIL[f'upperarm_{s}'] - HEAD[f'upperarm_{s}']
    A = swing(d, (0, -sg, 0), add); d2 = A @ d
    D = swing(d2, (1, 0, 0), fwd) @ A
    if world: ps.set(f'upperarm_{s}', D)
    else: ps.local(f'upperarm_{s}', D)
    dlo = TAIL[f'lowerarm_{s}'] - HEAD[f'lowerarm_{s}']
    ps.local(f'lowerarm_{s}', swing(dlo, (1, 0, 0), elbow))
    dh = TAIL[f'hand_{s}'] - HEAD[f'hand_{s}']
    ps.local(f'hand_{s}', swing(dh, (1, 0, 0), hand_curl) @ swing(dh, (0, -sg, 0), 5))


def breath(f, period=N, phase=0.):
    """0..1 breathing curve: quicker inhale, slower exhale."""
    t = ((f - phase) % period) / period
    return smooth(t / .42) if t < .42 else 1 - smooth((t - .42) / .58)


# ------------------------------------------------------------------ guest idle
G_SWAY = S([(0, .010), (18, .019), (34, .016), (52, -.012), (68, -.020), (88, -.017), (106, .002)])
G_YAW = S([(0, 1.5), (30, 2.5), (60, -1.), (90, -2.), (110, 0.)])
G_HEAD = S([(0, (0, 0, 0)), (26, (0, 0, 0)), (34, (11, 1, 2)), (40, (15, 2, 3)), (60, (17, 1.5, 3)),
            (70, (4, -.5, 1)), (76, (-1.5, -.5, 0)), (90, (0, 0, 0))])   # yaw (look left), pitch up, tilt


def guest_idle(f):
    ps = Pose()
    sway = float(G_SWAY(f)); u = sway / .02
    b = breath(f, N, 8)
    roll = 3.2 * u                                   # weight on the left (sway +): right hip drops
    dz = -.010 - .006 * (1 - min(1, u * u)) + .002 * b
    Rp = Rz(float(G_YAW(f))) @ Rx(roll) @ Ry(3.)
    ps.local('pelvis', Rp, offset=np.array([0., sway, dz]))
    C = Rz(-.4 * float(G_YAW(f))) @ lean(fwd=1.5 - 1.3 * b, side=.45 * roll)
    spine_to(ps, C)
    yaw, pit, tilt = G_HEAD(f)
    Hd = Rz(yaw) @ lean(fwd=-pit + .5 * b, side=tilt - .25 * roll)
    head_to(ps, Hd)
    clav = lambda s: Rx((1 if s == 'l' else -1) * 2.0 * b)   # shoulders rise on the inhale
    lag = float(G_SWAY(f - 6)) / .02
    hang_arm(ps, 'l', 15. + 1.5 * lag, 3. + 1. * b, 14., clav=clav('l'))
    hang_arm(ps, 'r', 10., 2., 4., hand_curl=0., clav=clav('r'))
    ps.set('prop_r', I3)                             # bag hangs still and vertical
    plant_leg(ps, 'l', (.025, .115), 7.)
    plant_leg(ps, 'r', (-.025, -.115), -10.)
    return ps


# ------------------------------------------------------------------ Dot: lobby idle
D_SWAY = S([(0, -.026), (30, -.031), (60, -.027), (90, -.022)])
D_HEAD = S([(0, (0, 0, 2)), (18, (0, 0, 2)), (30, (-14, 1, 4)), (46, (-19, 2, 5)), (58, (-17, 1, 4)),
            (68, (-6, -1, 3)), (76, (2, -3, 6)), (92, (2, -2, 6)), (104, (0, -.5, 3))])
D_SIGH = S([(0, 0), (60, 0), (70, .4), (78, 1), (86, .3), (96, 0)])
D_TAP = S([(0, 0), (40, 0), (44, 14), (47, 1), (50, 13), (53, 0), (110, 0)])    # left toes tap (deg)


def staff_idle(f):
    ps = Pose()
    sway = float(D_SWAY(f)); b = breath(f, N, 4); sigh = float(D_SIGH(f))
    roll = -5.5 + 1.2 * math.sin(2 * math.pi * f / N)          # weight on the right leg: left hip drops
    dz = -.0195 + .002 * b + .004 * sigh
    Rp = Rz(6. + 1.5 * math.sin(2 * math.pi * (f - 20) / N)) @ Rx(roll) @ Ry(2.)
    ps.local('pelvis', Rp, offset=np.array([.0, sway, dz]))
    C = Rz(-4.) @ lean(fwd=.5 - 1.4 * b - 2.5 * sigh, side=.75 * roll + .5)
    spine_to(ps, C)
    yaw, pit, tilt = D_HEAD(f)
    Hd = Rz(yaw) @ lean(fwd=-pit + .6 * b + 3 * sigh, side=tilt)
    head_to(ps, Hd)
    clav_l = Rx(2.0 * b + 7 * sigh); clav_r = Rx(-(2.0 * b + 7 * sigh))
    # left hand on the hip (target rides with the pelvis), elbow out and a little back
    ps.local('clavicle_l', clav_l)
    tgt = ps.pt('pelvis', np.array([.0, .245, 1.025]))
    pole = ps.Rw['pelvis'] @ unit(np.array([-.55, 1., -.1]))
    ps.two_bone('upperarm_l', 'lowerarm_l', 'hand_l', tgt, pole, min_bend=10.)
    # hand: knuckles on the hip, pointing back-down, palm facing out/back
    dfw = ps.Rw['pelvis'] @ unit(np.array([-.55, .05, -.8]))
    cur = ps.Rw['lowerarm_l']
    dh = cur @ (TAIL['hand_l'] - HEAD['hand_l'])
    ps.set('hand_l', swing(dh, dfw, math.degrees(math.acos(np.clip(unit(dh) @ dfw, -1, 1)))) @ cur)
    hang_arm(ps, 'r', 13., 3. - 2 * sigh, 5., hand_curl=0., clav=clav_r, world=True)   # caddy hangs plumb
    ps.set('prop_r', Ry(.8 * math.sin(2 * math.pi * (f - 30) / N)))
    plant_leg(ps, 'r', (-.01, -.10), -8.)
    plant_leg(ps, 'l', (.10, .175), 20., pitch=max(0., float(D_TAP(f))))   # the spline undershoots: never toes-down
    return ps
