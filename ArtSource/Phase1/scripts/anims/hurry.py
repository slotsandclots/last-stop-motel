"""A_Hurry: guests hurrying with luggage (a light "late check-in" jog), in place.
One cycle = N frames = two steps = 2.80 m (1.40 m per step). Left heel strike at frame 0, right at frame N/2.
While a foot is on the ground its contact point (heel -> ball joint -> shoe tip) slides -X at exactly 2.80 m per
cycle, so the game can drive playback with frac(distance / 2.80 m) * length.

Differences from A_Walk (walk.py):
- short stance (fD of the 11-frame step) with a flight phase between toe-off and the other heel strike;
- the toe pivot is the real shoe tip (front of the rounded shoe toe, ball tail + 2.5 cm forward, 1.9 cm down), so the
  shoe never dips under the floor at push-off (review item 20, applied here from the start);
- running pelvis: lowest at mid-stance, highest in flight; whole-body forward lean;
- the free (left) arm pumps with a bent elbow; the bag arm stays steady with a slightly bent elbow, held a little
  away from the leg; the bag swings with a lag; the head is stabilised.
"""
import math
import numpy as np
from core import *
from walk import frac_rot, pitch_of, _solve_angle, dmax, ease_in

N = 22                                          # 22 frames @ 30 fps = 0.733 s -> authored speed 3.82 m/s
STRIDE = 2.80
V = STRIDE / N                                  # 0.12727 m per frame
HALF = N / 2
BALL_OFS = HEAD['ball_l'] - HEAD['foot_l']      # ankle -> ball joint (.12, 0, -.065)
TIP_OFS = np.array([.105, 0., -.019])           # ball joint -> shoe tip (rest x .215, z .006: front of the rounded toe)

P = dict(
    Xh=.20,          # heel ground x at heel strike
    y=.085,          # foot lateral offset from the centre line (narrower track than the walk)
    toe_out=5.,
    th0=9.,          # heel-strike dorsiflexion (toes up); a jog lands flatter than a walk
    fA=1.6, fB=3.0, fC=5.6, fD=7.0,    # foot flat, heel off, shoe-tip pivot, toe off (local frames)
    psi1=26.,        # minimum heel rise reached at fC
    chi1=26.,        # extra shoe-tip pitch at toe off
    leg_bend=10.,    # stance knee bend (deg) below which the heel is forced to rise
    # swing: ankle path = hermite(toe-off -> strike) + heel kick (back and up) + clearance
    kick_x=.06, kick_z=.14, kick_b=.65, kick_bx=1.0, m0=.35, m1=.2,
    dz0=-.055, bob=.0225, bob_peak=9.2,          # pelvis height offset: mean, +/- amplitude, frame of the top
    pelvis_yaw=6., pelvis_roll=4., pelvis_sway=.012, pelvis_tilt=8.,
    chest_yaw=7., lean=9., bag_lean=3.,
    arm_l=27., elbow_l=62., arm_r=5., bag=8., bag_lag=3.,
)


def pelvis_motion(f, p=P):
    w = 2 * math.pi / N
    yaw = -p['pelvis_yaw'] * math.cos(w * (f - .5))              # left hip forward at the left heel strike
    roll = p['pelvis_roll'] * math.sin(w * (f + 1.5))             # swing-side hip drops during loading
    sway = p['pelvis_sway'] * math.sin(w * (f - 2.))              # over the stance foot
    tilt = p['pelvis_tilt'] + 1.2 * math.cos(2 * w * (f - 3.5))   # tips forward a little more at mid-stance
    dz = p['dz0'] + p['bob'] * math.cos(2 * w * (f - p['bob_peak']))   # low at mid-stance, high in flight
    R = Rz(yaw) @ Rx(roll) @ Ry(tilt)
    return R, np.array([0., sway, dz])


def hip_pos(fg, s, p=P):
    R, off = pelvis_motion(fg, p)
    return HEAD['pelvis'] + off + R @ (HEAD[f'thigh_{s}'] - HEAD['pelvis'])


def stance(fl, s, fg, p=P):
    """fl: local frame in [0, fD] (0 = heel strike), fg: global frame. Returns ankle, Rfoot, Rball, phase, point."""
    sg = 1 if s == 'l' else -1
    Rt = Rz(sg * p['toe_out'])
    Hg = np.array([p['Xh'] - V * fl, sg * p['y'], 0.])       # heel ground point (moves with the ground)
    if fl <= p['fA']:
        th = p['th0'] * (1 - smooth(fl / p['fA']))
        Rf = Rt @ Ry(-th); return Hg - Rf @ HEEL_OFS, Rf, Rf, 'heel', Hg
    flat_ankle = Hg - Rt @ HEEL_OFS
    Bg = flat_ankle + Rt @ BALL_OFS                           # ball joint ground point
    hip = hip_pos(fg, s, p); reach = dmax(p['leg_bend'])
    ballfn = lambda a: Bg - Rt @ Ry(a) @ BALL_OFS
    if fl <= p['fC']:
        base = p['psi1'] * ease_in((fl - p['fB']) / (p['fC'] - p['fB']), 1.5) if fl > p['fB'] else 0.
        psi = max(base, _solve_angle(ballfn, hip, 0., 75., reach))
        Rf = Rt @ Ry(psi)
        return ballfn(psi), Rf, Rt, ('flat' if psi < 1e-6 else 'ball'), Bg
    psiC = psi_at_fC(s, fg - (fl - p['fC']), p)
    Tg = Bg + Rt @ TIP_OFS                                    # shoe tip ground point
    tipfn = lambda c: Tg - Rt @ Ry(c) @ TIP_OFS - Rt @ Ry(psiC + c) @ BALL_OFS
    base = p['chi1'] * ((fl - p['fC']) / (p['fD'] - p['fC']))
    chi = max(base, _solve_angle(tipfn, hip, 0., 70., reach))
    Rb = Rt @ Ry(chi); Rf = Rt @ Ry(psiC + chi)
    return tipfn(chi), Rf, Rb, 'toe', Tg


_psiC = {}
def psi_at_fC(s, fgC, p=P):
    key = (s, round(fgC % N, 6), id(p), tuple(sorted((k, v) for k, v in p.items() if not isinstance(v, tuple))))
    if key not in _psiC:
        _psiC[key] = pitch_of(stance(p['fC'], s, fgC, p)[1], Rz((1 if s == 'l' else -1) * p['toe_out']))
    return _psiC[key]


PHASE = {'l': 0., 'r': HALF}


def foot_state(fg, s, p=P):
    fl = (fg - PHASE[s]) % N
    if fl <= p['fD']:
        return stance(fl, s, fg, p)
    sg = 1 if s == 'l' else -1; Rt = Rz(sg * p['toe_out'])
    fD = p['fD']; T = N - fD; t = (fl - fD) / T; e = 1e-3
    g0 = fg - (fl - fD); g1 = g0 + T
    a0, R0, Rb0, *_ = stance(fD, s, g0, p); a0m = stance(fD - e, s, g0 - e, p)[0]
    a1, R1, *_ = stance(0., s, g1, p); a1p = stance(e, s, g1 + e, p)[0]
    m0 = (a0 - a0m) / e * T; m1 = (a1p - a1) / e * T
    ank = hermite(a0, a1, m0 * p['m0'], m1 * p['m1'], t)
    kz = math.sin(math.pi * t ** p['kick_b']) ** 2           # heel kick: the heel comes up early in the swing...
    kx = math.sin(math.pi * t ** p['kick_bx']) ** 2          # ...and back a little later, before the knee drives
    ank[0] -= p['kick_x'] * kx
    ank[2] += p['kick_z'] * kz
    p0 = pitch_of(R0, Rt); p1 = pitch_of(R1, Rt)
    # foot pitch: stays pointed during the kick, comes level as the knee drives forward, toes up for the strike
    pk = [(0., p0), (.35, 40.), (.75, 2.), (1., p1)]
    i = 0 if t < pk[1][0] else (1 if t < pk[2][0] else 2)
    (ta, va), (tb, vb) = pk[i], pk[i + 1]
    pitch = va + (vb - va) * smooth((t - ta) / (tb - ta))
    Rf = Rt @ Ry(pitch)
    toe_rel = pitch_of(Rb0, Rt) - p0
    Rb = Rf @ Ry(toe_rel * (1 - smooth(t / .4)))
    return ank, Rf, Rb, 'swing', None


def hurry_pose(fg, p=P):
    w = 2 * math.pi / N
    ps = Pose()
    Rp, off = pelvis_motion(fg, p)
    ps.local('pelvis', Rp, offset=off)
    # ---- spine: counter-rotates against the pelvis (arm pump), leans a little more forward, away from the bag
    chest_yaw = p['chest_yaw'] * math.cos(w * (fg - 1.))
    C = Rz(chest_yaw) @ lean(fwd=p['pelvis_tilt'] + p['lean'] + .8 * math.cos(2 * w * (fg - 4.5)), side=p['bag_lean'])
    rel = Rp.T @ C
    for n, k in (('spine_01', .3), ('spine_02', .35), ('spine_03', .35)):
        ps.local(n, frac_rot(rel, k))
    # ---- head: stabilised, level, looks ahead (counter-nods against the bob, cancels most of the chest yaw)
    Hd = Rz(.15 * chest_yaw) @ lean(fwd=4. + 1.2 * math.cos(2 * w * (fg - 2.5)), side=.3)
    relh = ps.Rw['spine_03'].T @ Hd
    ps.local('neck', frac_rot(relh, .5)); ps.local('head', ps.Rw['neck'].T @ Hd)
    # ---- left arm (free): pumps, elbow 70-92 deg, a bit across the body on the forward swing
    al = -5 + p['arm_l'] * math.cos(w * (fg - 12.))          # + = forward; forward with the right leg, more swing back
    fw = .5 + .5 * math.cos(w * (fg - 12.))                  # 1 at the forward extreme
    ps.local('clavicle_l', Rz(.15 * al) @ Rx(.8 * math.cos(2 * w * (fg - 4.))))
    d = TAIL['upperarm_l'] - HEAD['upperarm_l']
    A = swing(d, (0, -1, 0), 20. + 4 * fw); d2 = A @ d
    ps.local('upperarm_l', swing(d2, (1, 0, 0), al) @ A)
    dlo = TAIL['lowerarm_l'] - HEAD['lowerarm_l']
    elb = p['elbow_l'] + 22 * fw          # local 62-84 deg (+ the 8 deg rest bend = 70-92 deg): hand up at the chest
    ps.local('lowerarm_l', swing(dlo, (1, -.25, 0), elb))
    dh = TAIL['hand_l'] - HEAD['hand_l']
    ps.local('hand_l', swing(dh, (1, 0, 0), 8 + 6 * math.cos(w * (fg - 15.))) @ swing(dh, (0, -1, 0), 6))
    # ---- right arm (bag): steady, elbow ~20 deg, held slightly out so the bag clears the driving knee
    ar = 1. + p['arm_r'] * math.cos(w * (fg - 1.))
    ps.local('clavicle_r', Rz(-.1 * ar) @ Rx(-(2. + .8 * math.cos(2 * w * (fg - 4.)))))   # shoulder braced up a touch
    d = TAIL['upperarm_r'] - HEAD['upperarm_r']
    A = swing(d, (0, 1, 0), 8.); d2 = A @ d
    ps.local('upperarm_r', swing(d2, (1, 0, 0), ar - 6.) @ A)  # upper arm slightly back, forearm forward
    dlo = TAIL['lowerarm_r'] - HEAD['lowerarm_r']
    ps.local('lowerarm_r', swing(dlo, (1, 0, 0), 13. + 2. * math.cos(w * (fg - 2.))))   # + 8 deg rest bend = ~21 deg
    dh = TAIL['hand_r'] - HEAD['hand_r']
    ps.local('hand_r', swing(dh, (0, 1, 0), 4) @ swing(dh, (-1, 0, 0), 6))
    # bag: hangs plumb in world space and swings +/-bag deg, lagging the arm by bag_lag frames; small side bounce
    ps.set('prop_r', Ry(-p['bag'] * math.cos(w * (fg - 1. - p['bag_lag']))) @
           Rx(1.5 * math.sin(2 * w * (fg - 5.))))
    # ---- legs
    info = {}
    for s in 'lr':
        ank, Rf, Rb, ph, cp = foot_state(fg, s, p)
        pole = Rf @ np.array([1., 0, 0]); pole[2] = 0; pole = unit(pole) + np.array([0, .04 * (1 if s == 'l' else -1), 0])
        reached, bend = ps.leg(s, ank, Rf, Rb, pole=pole, min_bend=3.)
        info[s] = (ph, reached, bend)
    return ps, info


if __name__ == '__main__':
    for f in np.arange(0, N, 1.):
        ps, info = hurry_pose(f)
        print(int(f), {s: (v[0], v[1], round(ps.knee_flex(s), 1)) for s, v in info.items()},
              'pelvis z %.3f' % ps.H['pelvis'][2], 'ankL', np.round(ps.H['foot_l'], 3))
