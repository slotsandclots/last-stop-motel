"""A_Clean (Dot tidying a room): 90-frame (3 s) loop, readable from a doorway at 4 m (review items 15-17).
She leans in 20 deg over a surface at front-left (top 0.875 m) and the left hand wipes it with three big
back-and-forth strokes per loop (one per second, 38 cm wide, slightly arced about the shoulder), driven from the
shoulder and elbow. The torso yaws +/-8 deg after the hand, the pelvis shifts its weight with the strokes and the head
follows the hand. The right hand holds the caddy plumb, out from the right calf.
Every curve is periodic in 90 frames, frame 90 == frame 0."""
import math
import numpy as np
from core import *
from walk import frac_rot
from idle import spine_to, head_to, plant_leg, breath

N = 90
W = 2 * math.pi / N
CENTER = np.array([.39, .17, .955])         # wrist path centre; palm 8-9 mm above a 0.875 m surface (room for the rag)
HALF_W = .19                                # stroke half-width: 38 cm side to side
LAG = 4.                                    # frames the torso and head trail the hand
P = dict(pyaw=3., pshift=.014, bob=.003, lean=21., hinge=11., drop=-.025, fwdx=.03, add_r=-3., add_k=3.5, fwd_r=12.)


def wipe(f):
    """wrist target: 3 back-and-forth strokes per loop. Returns position and the stroke phase a (y ~ sin a)."""
    a = 3 * W * f
    s = math.sin(a)
    p = CENTER.copy()
    p[1] += HALF_W * s
    p[0] += -.05 * s * s + .025 * math.sin(W * f + .5)   # arcs about the shoulder; works out and back over the loop
    return p, a


def clean_pose(f, p=P):
    ps = Pose()
    hand, a = wipe(f)
    al = a - 3 * W * LAG                                 # stroke phase as followed by the body
    st = math.sin(al)                                    # +1 = body turned toward the hand's left end
    sh = math.sin(W * (f - 10))                          # slow weight shift once per loop
    b = breath(f, N / 2, 5)
    # pelvis: hinged forward, turned toward the work, weight shifts side to side with the strokes, light bob
    Rp = Rz(5. + p['pyaw'] * st) @ Rx(-2. * st) @ Ry(p['hinge'] + 1.5 * sh)
    ps.local('pelvis', Rp, offset=np.array([p['fwdx'] + .01 * sh, .03 + p['pshift'] * st, p['drop'] + p['bob'] * math.cos(2 * al)]))
    # chest: ~20 deg lean, yaws about +/-8 deg (spine_03 in world) after the hand, leans into the reach
    C = Rz(3. + 10. * st) @ lean(fwd=p['lean'] + 2. * sh - 1.0 * b + 1.5 * math.cos(2 * al), side=3. + 2.5 * st)
    spine_to(ps, C, (.25, .35, .40))
    # left arm: shoulder protracts and follows the stroke, IK to the wiping target, elbow out/back
    ps.local('clavicle_l', Rz(7. + 5. * math.sin(a)) @ Rx(-3. - 2. * math.cos(2 * a)))
    pole = unit(np.array([-.5, .9, -.5]))
    clean_pose.reach = ps.two_bone('upperarm_l', 'lowerarm_l', 'hand_l', hand, pole, min_bend=10.)
    # hand flat on the surface (palm down), fingers forward-left, leading the stroke direction a little
    yaw = 28. + 14. * math.sin(a) + 10. * math.cos(a)
    fingers = Rz(yaw) @ unit(np.array([1., 0, -.18]))
    palm_n = np.array([0, 0, -1.])
    Rt = frame(fingers, palm_n)
    d0 = unit(TAIL['hand_l'] - HEAD['hand_l']); n0 = np.array([0, -1., 0])
    Rh = Rt @ frame(d0, n0).T
    # share the pronation with the forearm (no twist bones in this skeleton)
    Rl = ps.Rw['lowerarm_l']; dl = Rl @ unit(TAIL['lowerarm_l'] - HEAD['lowerarm_l'])
    rel = Rl.T @ Rh
    q = mat_to_quat(Rl @ rel @ Rl.T)
    ang = 2 * math.degrees(math.acos(min(1, abs(q[0])))); ax = q[1:] * (1 if q[0] >= 0 else -1)
    tw = ang * (unit(ax) @ dl) if ang > 1e-6 else 0.
    ps.set('lowerarm_l', rot(dl, .55 * tw) @ Rl)
    ps.set('hand_l', Rh)
    # right arm: the caddy hangs plumb in world space, held out from the right calf and a little forward
    d = TAIL['upperarm_r'] - HEAD['upperarm_r']
    ps.local('clavicle_r', Rz(-3.) @ Rx(2.5))
    A = swing(d, (0, 1, 0), p['add_r'] - p['add_k'] * st); d2 = A @ d   # cancels the torso turn
    ps.set('upperarm_r', swing(d2, (1, 0, 0), p['fwd_r'] + 1.5 * math.sin(al - .8)) @ A)
    ps.local('lowerarm_r', swing(TAIL['lowerarm_r'] - HEAD['lowerarm_r'], (1, 0, 0), 6.))
    ps.local('hand_r', I3)
    ps.set('prop_r', Ry(1.5 * math.sin(al - 1.2)) @ Rx(.8 * math.sin(al)))
    # head: looks at the hand (with lag), turns 70% of the way (the eyes do the rest), tilted toward the work
    hp, _ = wipe(f - LAG)
    eye = ps.pt('spine_03', HEAD['head'] + np.array([.08, 0, .12]))
    look = unit(.7 * hp + .3 * CENTER + np.array([0, 0, -.06]) - eye)
    Hd = frame(look, np.array([0, 0, 1.])) @ frame(np.array([1., 0, 0]), np.array([0, 0, 1.])).T
    Hd = frac_rot(Hd, .7) @ Rx(-6. + 3. * st)
    head_to(ps, Hd, neck=.45)
    # legs: split stance, left foot forward toward the work
    plant_leg(ps, 'l', (.17, .17), 18.)
    plant_leg(ps, 'r', (-.10, -.16), -14.)
    return ps


if __name__ == '__main__':
    for f in range(0, N, 5):
        ps = clean_pose(float(f))
        r, bend = clean_pose.reach
        print(f, 'reach', bool(r), 'elbow %.0f' % bend, 'knees %.0f %.0f' % (ps.knee_flex('l'), ps.knee_flex('r')),
              'grip', np.round(ps.H['prop_r'], 3), 'calf_r', np.round(ps.H['calf_r'], 3), 'hand', np.round(ps.H['hand_l'], 3))
