"""A_Walk: in-place brisk walk, one cycle = 30 frames = two steps = 1.92 m (0.96 m per step).
Left heel strike at frame 0, right heel strike at frame 15 (right = left shifted half a cycle, mirrored).
While a foot is on the ground, its contact point (heel -> ball joint -> toe tip) slides -X at exactly 1.92 m / 30 frames.
"""
import math
import numpy as np
from core import *

N = 30
STRIDE = 1.92
V = STRIDE / N                                  # m per frame the ground (and every planted point) moves backward
BALL_OFS = HEAD['ball_l'] - HEAD['foot_l']      # ankle -> ball joint (.12, 0, -.065)
TOE_OFS = TAIL['ball_l'] - HEAD['ball_l']       # ball joint -> toe tip (.08, 0, 0)
L1 = np.linalg.norm(HEAD['calf_l'] - HEAD['thigh_l']); L2 = np.linalg.norm(HEAD['foot_l'] - HEAD['calf_l'])

P = dict(
    Xh=.29,          # heel ground x at heel strike (frame 0 for the left foot)
    y=.092,          # foot lateral offset from centre
    toe_out=6.,      # deg
    th0=20.,         # heel strike dorsiflexion (toes up)
    fA=4., fB=9., fC=13., fD=15.,   # foot flat, heel off, toe pivot, toe off (local frames)
    psi1=30.,        # minimum heel rise reached at fC (more if the leg needs it to reach)
    chi1=24.,        # toe tilt at toe off
    leg_bend=4.5,    # knee bend (deg) at which the heel is forced to rise
    clear=.048, m0=0., m1=.85,       # swing clearance bump (ankle z)
    # pelvis height offset (m) keys, period = one step (15 frames): low at heel strike, high at mid-stance
    dz_keys=((0., -.0445), (1., -.0278), (2.5, -.0211), (5., -.0128), (7.5, -.0134), (10., -.019), (12.5, -.035)),
    pelvis_yaw=8., pelvis_roll=3., pelvis_sway=.016, pelvis_tilt=5.,
    chest_yaw=5., lean=5., bag_lean=2.,
    arm_l=20., arm_r=6.,
)


def ease_in(t, k=2.): t = min(max(t, 0.), 1.); return t ** k


def pelvis_motion(f, p=P):
    w = 2 * math.pi / N
    yaw = -p['pelvis_yaw'] * math.cos(w * (f - .5))                 # left hip forward at left heel strike
    roll = p['pelvis_roll'] * math.sin(w * (f + 1.5))                # right hip drops in left loading (peak f~6)
    sway = p['pelvis_sway'] * math.sin(w * (f - 2.5))                # over the stance foot (late)
    tilt = p['pelvis_tilt'] + 1.0 * math.cos(2 * w * (f - 2))
    dz = float(_dz_spline(p)(f))
    R = Rz(yaw) @ Rx(roll) @ Ry(tilt)
    return R, np.array([0., sway, dz])


_dzs = {}
def _dz_spline(p):
    k = tuple(p['dz_keys'])
    if k not in _dzs: _dzs[k] = periodic_spline(list(k), N / 2)
    return _dzs[k]


def hip_pos(fg, s, p=P):
    R, off = pelvis_motion(fg, p)
    return HEAD['pelvis'] + off + R @ (HEAD[f'thigh_{s}'] - HEAD['pelvis'])


def dmax(bend):
    return math.sqrt(L1 * L1 + L2 * L2 + 2 * L1 * L2 * math.cos(math.radians(bend)))


def _solve_angle(fn, hip, lo, hi, reach):
    """smallest angle in [lo,hi] with |hip - fn(angle)| <= reach (fn ankle moves closer as angle grows)."""
    if np.linalg.norm(hip - fn(lo)) <= reach: return lo
    if np.linalg.norm(hip - fn(hi)) > reach: return hi
    for _ in range(40):
        m = (lo + hi) / 2
        if np.linalg.norm(hip - fn(m)) <= reach: hi = m
        else: lo = m
    return hi


def stance(fl, s, fg, p=P):
    """fl: local frame in [0, fD] (0 = heel strike), fg: global frame (for the hip). Returns ankle, Rfoot, Rball,
    phase name, planted point."""
    sg = 1 if s == 'l' else -1
    Rt = Rz(sg * p['toe_out'])
    Hg = np.array([p['Xh'] - V * fl, sg * p['y'], 0.])      # heel ground point (moves with the ground)
    if fl <= p['fA']:
        th = p['th0'] * (1 - smooth(fl / p['fA']))
        Rf = Rt @ Ry(-th); return Hg - Rf @ HEEL_OFS, Rf, Rf, 'heel', Hg
    flat_ankle = Hg - Rt @ HEEL_OFS
    Bg = flat_ankle + Rt @ BALL_OFS                          # ball joint ground point
    hip = hip_pos(fg, s, p); reach = dmax(p['leg_bend'])
    ballfn = lambda a: Bg - Rt @ Ry(a) @ BALL_OFS
    if fl <= p['fC']:
        base = p['psi1'] * ease_in((fl - p['fB']) / (p['fC'] - p['fB']), 1.5) if fl > p['fB'] else 0.
        psi = max(base, _solve_angle(ballfn, hip, 0., 75., reach))
        Rf = Rt @ Ry(psi)
        return ballfn(psi), Rf, Rt, ('flat' if psi < 1e-6 else 'ball'), Bg
    psiC = psi_at_fC(s, fg - (fl - p['fC']), p)
    Tg = Bg + Rt @ TOE_OFS                                   # toe tip ground point
    toefn = lambda c: Tg - Rt @ Ry(c) @ TOE_OFS - Rt @ Ry(psiC + c) @ BALL_OFS
    base = p['chi1'] * ((fl - p['fC']) / (p['fD'] - p['fC']))
    chi = max(base, _solve_angle(toefn, hip, 0., 60., reach))
    Rb = Rt @ Ry(chi); Rf = Rt @ Ry(psiC + chi)
    return toefn(chi), Rf, Rb, 'toe', Tg


_psiC = {}
def psi_at_fC(s, fgC, p=P):
    key = (s, round(fgC % N, 6), id(p))
    if key not in _psiC:
        _psiC[key] = pitch_of(stance(p['fC'], s, fgC, p)[1], Rz((1 if s == 'l' else -1) * p['toe_out']))
    return _psiC[key]


def pitch_of(R, Rt):
    """foot pitch (deg, + = heel up) of R = Rt @ Ry(pitch)"""
    M = Rt.T @ R; return math.degrees(math.atan2(M[0, 2], M[0, 0]))


PHASE = {'l': 0., 'r': N / 2}


def foot_state(fg, s, p=P):
    """global frame fg. Returns ankle, Rfoot, Rball, phase, contact point."""
    fl = (fg - PHASE[s]) % N
    if fl <= p['fD']:
        return stance(fl, s, fg, p)
    sg = 1 if s == 'l' else -1; Rt = Rz(sg * p['toe_out'])
    fD = p['fD']; T = N - fD; t = (fl - fD) / T; e = 1e-3
    g0 = fg - (fl - fD); g1 = g0 + T                       # global frames of toe-off and next heel strike
    a0, R0, Rb0, *_ = stance(fD, s, g0, p); a0m = stance(fD - e, s, g0 - e, p)[0]
    a1, R1, *_ = stance(0., s, g1, p); a1p = stance(e, s, g1 + e, p)[0]
    m0 = (a0 - a0m) / e * T; m1 = (a1p - a1) / e * T
    ank = hermite(a0, a1, m0 * p['m0'], m1 * p['m1'], t)
    ank[2] += p['clear'] * math.sin(math.pi * t ** .65) ** 2
    p0 = pitch_of(R0, Rt); p1 = pitch_of(R1, Rt)
    # foot pitch: quick recovery from push-off so the toes clear, neutral by mid swing, toes up for the heel strike
    pk = [(0., p0), (.3, 12.), (.55, -2.), (1., p1)]
    i = 0 if t < pk[1][0] else (1 if t < pk[2][0] else 2)
    (ta, va), (tb, vb) = pk[i], pk[i + 1]
    pitch = va + (vb - va) * smooth((t - ta) / (tb - ta))
    Rf = Rt @ Ry(pitch)
    toe_rel = pitch_of(Rb0, Rt) - p0                          # toes bent up relative to the foot at toe off
    Rb = Rf @ Ry(toe_rel * (1 - smooth(t / .45)))
    return ank, Rf, Rb, 'swing', None


def frac_rot(R, t):
    q = mat_to_quat(R); ang = 2 * math.acos(min(1, abs(q[0])))
    if ang < 1e-9: return I3
    ax = q[1:] * (1 if q[0] >= 0 else -1)
    return rot(ax, math.degrees(ang) * t)


def walk_pose(fg, p=P):
    w = 2 * math.pi / N
    ps = Pose()
    Rp, off = pelvis_motion(fg, p)
    ps.local('pelvis', Rp, offset=off)
    # ---- spine: chest counter-rotates, leans forward and slightly away from the bag
    chest_yaw = p['chest_yaw'] * math.cos(w * (fg - 1.5))
    C = Rz(chest_yaw) @ lean(fwd=p['lean'] + .8 * math.cos(2 * w * (fg - 3)), side=p['bag_lean'])
    rel = Rp.T @ C
    for n, k in (('spine_01', .3), ('spine_02', .35), ('spine_03', .35)):
        ps.local(n, frac_rot(rel, k))
    # ---- head: stabilised, looks ahead (tiny counter-nod to the bob)
    Hd = Rz(.25 * chest_yaw) @ lean(fwd=-1.5 + .8 * math.cos(2 * w * (fg - 1)), side=.2)
    relh = ps.Rw['spine_03'].T @ Hd
    ps.local('neck', frac_rot(relh, .45)); ps.local('head', ps.Rw['neck'].T @ Hd)
    # ---- arms
    al = 3 + p['arm_l'] * math.cos(w * (fg - 16.5))            # + = forward; left arm forward with the right leg
    ar = 2 + p['arm_r'] * math.cos(w * (fg - 1.5))
    for s, a, add, elb, sg in (('l', al, 13., 12 + 6 * (1 + math.cos(w * (fg - 18))), 1),
                               ('r', ar, 10., 3 + 1.5 * math.cos(w * (fg - 3)), -1)):
        ps.local(f'clavicle_{s}', Rz(sg * .12 * a) @ Rx(sg * (.6 * math.cos(2 * w * (fg - 3)))))
        d = TAIL[f'upperarm_{s}'] - HEAD[f'upperarm_{s}']
        A = swing(d, (0, -sg, 0), add); d2 = A @ d
        ps.local(f'upperarm_{s}', swing(d2, (1, 0, 0), a) @ A)
        # elbow: hinge so the forearm comes forward (in the parent's frame)
        dlo = TAIL[f'lowerarm_{s}'] - HEAD[f'lowerarm_{s}']
        ps.local(f'lowerarm_{s}', swing(dlo, (1, 0, 0), elb))
        dh = TAIL[f'hand_{s}'] - HEAD[f'hand_{s}']
        if s == 'l':
            ps.local('hand_l', swing(dh, (1, 0, 0), 6 + 6 * math.cos(w * (fg - 20))) @ swing(dh, (0, -1, 0), 8))
        else:
            ps.local('hand_r', swing(dh, (0, 1, 0), 4))
    # bag: hangs, small pendulum lag behind the arm
    ps.set('prop_r', Ry(2.5 * math.cos(w * (fg - 5))) @ Rx(-.8 * math.sin(w * (fg - 4))))
    # ---- legs
    info = {}
    for s in 'lr':
        ank, Rf, Rb, ph, cp = foot_state(fg, s, p)
        pole = Rf @ np.array([1., 0, 0]); pole[2] = 0; pole = unit(pole) + np.array([0, .04 * (1 if s == 'l' else -1), 0])
        reached, bend = ps.leg(s, ank, Rf, Rb, pole=pole, min_bend=3.)
        info[s] = (ph, reached, bend)
    return ps, info


if __name__ == '__main__':
    for f in np.arange(0, 30, 1.):
        ps, info = walk_pose(f)
        print(int(f), {s: (v[0], v[1], round(v[2], 1)) for s, v in info.items()},
              'pelvis z %.3f' % ps.H['pelvis'][2], 'ballL', np.round(ps.H['ball_l'], 3), 'toeL', np.round(ps.tail('ball_l'), 3))
