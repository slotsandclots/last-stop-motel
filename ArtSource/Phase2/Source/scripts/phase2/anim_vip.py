"""Desk idle and walk of the seven VIPs (called through anim_clerk.make, which supplies the hand helpers).
The right fist carries the luggage as before; the left hand has its own job, at counter height so the player sees it:
Rusty a microphone, Marge a pie, Pip a phone on a grip, Ghost a field meter, Lorenzo a folded paper, Saint a thumb in the
belt, Buck a wave. What the left hand holds is the object <Name>_HeldL, placed in the posed hand by bag.py."""
import math
from mathutils import Vector as V, Quaternion
tau = 2 * math.pi
X, Y, Z = V((1, 0, 0)), V((0, 1, 0)), V((0, 0, 1))
deg = math.radians
RELAX = (16, 22, 14)

# left hand: at = wrist relative to the left shoulder (m, for a 0.51 m arm), yaw/pitch/roll as in anim_clerk.hand, curl
HOLD = {
    'Rusty': dict(at=(.24, -.07, -.20), yaw=30, pitch=-38, roll=72, curl=(62, 74, 42)),
    'Marge': dict(at=(.25, -.03, -.27), yaw=42, pitch=-2, roll=172, curl=(6, 8, 5), thumb=(0, 4, 4)),
    'Pip': dict(at=(.29, .09, -.21), yaw=14, pitch=-30, roll=78, curl=(64, 78, 44)),
    'Ghost': dict(at=(.27, -.05, -.21), yaw=20, pitch=-24, roll=80, curl=(60, 74, 42)),
    'Lorenzo': dict(at=(.26, .00, -.21), yaw=34, pitch=-30, roll=76, curl=(56, 66, 38), thumb=(34, 0, 6)),
}
# trunk: hip shift to the left (m), lean forward, sideways bend, turn; head: nod, tilt, turn (degrees), and how much they move
BODY = {
    'Rusty': dict(hip=.030, lean=-4, bend=-2, turn=4, nod=-1, tilt=5, look=0, bob=1.4),
    'Marge': dict(hip=-.012, lean=4, bend=1, turn=3, nod=1, tilt=-6, look=0, bob=.9),
    'Buck': dict(hip=.0, lean=-1, bend=0, turn=0, nod=0, tilt=6, look=0, bob=2.4),
    'Saint': dict(hip=-.040, lean=-5, bend=4, turn=-5, nod=2, tilt=-5, look=4, bob=.8),
    'Pip': dict(hip=.032, lean=-1, bend=-3, turn=5, nod=0, tilt=7, look=0, bob=1.8),
    'Ghost': dict(hip=-.014, lean=5, bend=0, turn=-3, nod=-2, tilt=2, look=6, bob=.9),
    'Bride': dict(hip=.030, lean=-2, bend=-2, turn=4, nod=0, tilt=6, look=0, bob=1.3),
    'Groom': dict(hip=-.026, lean=-2, bend=2, turn=-4, nod=0, tilt=-4, look=0, bob=1.1),
    'Lorenzo': dict(hip=-.030, lean=-3, bend=3, turn=-8, nod=3, tilt=-3, look=9, bob=.7),
}
# walk: frames per loop to try first, feet apart, bob, lift, lean, duty; hips: sway (m) and roll; lean: positive is backwards; chest: twist against the legs, bend over
# the standing leg, rise (straightens the upper back); head: nod per step, sideways rock, slow look, chin up (degrees)
WALK = {
    'Rusty': dict(n=22, feet=.115, bob=.036, lift=.10, lean=2, sway=.026, roll=3, twist=11, bend=3, rise=10, nod=.8, rock=2, look=0, chin=1, out=.03, toeoff=58, heel=26, duty=.50),
    'Marge': dict(n=19, feet=.060, bob=.024, lift=.06, lean=3, sway=.018, roll=5, twist=4, bend=2, rise=6, nod=.6, rock=1.5, look=0, chin=0, out=.045, toeoff=50, heel=12, duty=.50),
    'Buck': dict(n=21, feet=.140, bob=.040, lift=.17, lean=3, sway=.034, roll=5, twist=5, bend=5, rise=5, nod=2, rock=4, look=0, chin=0, out=.06, toeoff=48, heel=10),
    'Saint': dict(n=23, feet=.085, bob=.034, lift=.055, lean=0, sway=.032, roll=3, twist=8, bend=2, rise=8, nod=2, rock=2, look=0, chin=4, toeoff=52, heel=20),
    'Pip': dict(n=20, feet=.065, bob=.036, lift=.13, lean=1, sway=.010, roll=2, twist=7, bend=1, rise=8, nod=2.5, rock=3, look=0, chin=0, out=.025, toeoff=66, heel=18),
    'Ghost': dict(n=20, feet=.050, bob=.014, lift=.12, lean=-3, sway=.008, roll=1, twist=2, bend=1, rise=2, nod=.4, rock=0, look=4, chin=2, toeoff=46, heel=6),
    'Lorenzo': dict(n=21, feet=.045, bob=.034, lift=.05, lean=4, sway=.006, roll=1, twist=2, bend=0, rise=9, nod=.3, rock=0, look=0, chin=2, toeoff=50, heel=24, duty=.50),
}


def make(name):
    def vip(N, base, turn, below, hand, fingers):
        R = N['R']; k = (N['L_UA'] + N['L_FA']) / .507; B = BODY[name]; H = HOLD.get(name); two_bone = N['two_bone']; rest, restq = N['rest'], N['restq']

        def shift(fr, dy, dz):
            """moves the hips; the feet stay where they are"""
            W = R.fk(fr); A = {s: W[f'foot_{s}'].translation.copy() for s in 'lr'}; fr['P'] = fr['P'] + V((0, dy, dz)); W = R.fk(fr)
            for s in 'lr':
                hip = W[f'thigh_{s}'].translation; K = W[f'calf_{s}'].translation; a0 = W[f'foot_{s}'].translation
                K2, Ac, _ = two_bone(hip, A[s], N['L_TH'], N['L_CA'], V((1, .14 if s == 'l' else -.14, 0)))
                for b, p0, q0, p1, q1 in ((f'thigh_{s}', hip, K, hip, K2), (f'calf_{s}', K, a0, K2, Ac)): fr['Q'][b] = (q0 - p0).rotation_difference(q1 - p1) @ fr['Q'][b]

        def thumb(f, a1, a2, a3):
            """left thumb: swung across the palm by a1, then its two outer joints bent"""
            q = f['Q']['hand_l'] @ restq['hand_l'].inverted(); d = q @ (restq['hand_l'].to_matrix() @ Y).normalized(); kn = N['head']('pinky_01_l') - N['head']('index_01_l'); kw = q @ kn.normalized()
            for j, (ax, an) in enumerate(((d, a1), (kw, a2), (kw, a3)), 1): b = f'thumb_0{j}_l'; f['Q'][b] = Quaternion(ax, deg(an)) @ f['Q'][R.parent[b]] @ R.rel[b].to_quaternion()

        def left(f, t, amp, walk):
            a = tau * t
            if H:
                S = R.fk(f)['upperarm_l'].translation; bob = V((.004 * math.sin(a), .004 * math.sin(a + 1), .006 * math.sin((2 if walk else 1) * a + .5))) * amp
                e = hand(f, 'l', S + V(H['at']) * k + bob + N.get('CAP_OFF', V((0, 0, 0))), H['yaw'] + 2 * amp * math.sin(a), H['pitch'] + 2 * amp * math.sin(a + 1.3), H['roll'], H['curl']); thumb(f, *H.get('thumb', (58, -18, 6))); return e
            if walk or name in ('Saint', 'Bride', 'Groom'): fingers(f, 'l', (20, 26, 16)); thumb(f, 26, 0, 8); return 0
            S = R.fk(f)['upperarm_l'].translation; e = hand(f, 'l', S + V((.13, .20, .17)) * k, 6, -78, 4, (8, 10, 6))      # Buck waves
            turn(f, below('lowerarm_l'), Quaternion(X, deg(11 * math.sin(3 * a)))); return e

        n = 90; fr = base(n); ex = []
        for i, f in enumerate(fr):
            a = tau * i / n; b = B['bob']
            shift(f, B['hip'] + .004 * b * math.sin(a), -.006 - .002 * b * (1 - math.cos(2 * a)) - abs(B['hip']) * .25)
            turn(f, below('pelvis') if False else ['pelvis'], Quaternion(X, deg(-B['hip'] * 70)))
            turn(f, below('spine_01'), Quaternion(Z, deg(B['turn'])) @ Quaternion(Y, deg(B['lean'] + .5 * b * math.sin(2 * a))) @ Quaternion(X, deg(B['bend'] + .6 * b * math.sin(a))))
            turn(f, below('neck_01'), Quaternion(Z, deg(-B['turn'] * .8)))
            turn(f, below('head'), Quaternion(Z, deg(B['look'] * math.sin(a) * (1 if abs(B['look']) > 5 else .6) + .8 * b * math.sin(a + 2))) @ Quaternion(Y, deg(-B['lean'] * .8 + B['nod'] + .9 * b * math.sin(2 * a + 1))) @ Quaternion(X, deg(B['tilt'] + .5 * b * math.sin(a + .7))))
            N['bag_arm'](f); ex.append(left(f, i / n, 1, False))
        print('A_Idle left arm extension', round(max(ex), 3)); N['ground_feet']('A_Idle', fr); N['info']['A_Idle'] = dict(src='UAL1 Idle_Loop + own stance', frames=n)

        def arms(f, t, out=0):                                                      # out: carries the bag further from the leg, same reach
            o = N['HANG'] if N['HANG'] is not None else N['BAG']['off']; o = V(o); p = o - V((0, out, 0)); e = N['bag_arm'](f, clav_from_spine=True, off=p * (o.length / p.length)); return max(e, left(f, t, 1.5, True))
        N['gait']('A_Hurry', dict(N['HURRY'], arms=arms), 'Jog_Fwd_Loop', 3.0 / 28.0, N['JOG_DAMP'])
        def cap_left(f, t, walk):                                                    # recorded clips (anim_cap.py): what the left hand holds stays held
            if not H: return False
            left(f, t, 1.3, walk); return True
        N['CAP_LEFT'] = cap_left
        w = WALK.get(name, dict(n=20, feet=.09, bob=.018, lift=.09, lean=4, sway=0, roll=0, twist=0, bend=0, rise=0, nod=0, rock=0, look=0, chin=0))

        def hips(f, t):                                                             # left foot carries the weight around t = .25
            s = math.sin(tau * t); f['P'] = f['P'] + V((0, w['sway'] * s, 0)); f['Q']['pelvis'] = Quaternion(X, deg(-w['roll'] * s)) @ f['Q']['pelvis']

        def walk_arms(f, t):
            a = tau * t; s = math.sin(a); c = math.cos(a)                             # t = 0: left foot lands, so the left shoulder is back
            turn(f, below('spine_01'), Quaternion(Z, deg(w['twist'] * .5 * c)) @ Quaternion(X, deg(-w['bend'] * s)))
            turn(f, below('spine_03'), Quaternion(Z, deg(w['twist'] * .5 * c)) @ Quaternion(Y, deg(-w['rise'])))
            turn(f, below('neck_01'), Quaternion(Z, deg(-w['twist'] * .5 * c)) @ Quaternion(X, deg(w['bend'] * .6 * s)))
            turn(f, below('head'), Quaternion(Z, deg(-w['twist'] * .5 * c + w['look'] * s)) @ Quaternion(Y, deg(w['rise'] * .6 - w['chin'] + w['nod'] * math.cos(2 * a - .6))) @ Quaternion(X, deg(w['rock'] * math.sin(a - .5))))
            return arms(f, t, w.get('out', 0))

        def brisk(n):
            q = n / 20
            return dict(N=n, CYCLE=2.3 * n / 30, duty=w.get('duty', .53), land=w.get('land', .44) * q, foot_y=w['feet'], bob=w['bob'], lift=w['lift'], lean=w['lean'], toeoff=w.get('toeoff', 54), toeoff_t0=w.get('t0', .45),
                        toeoff_pow=1.35, max_reach=.997, head_tilt=1.5, pelvis_drop=w.get('drop', .022), bob_sign=1, heel=w.get('heel', 17), arms=walk_arms, hips=hips)
        N['walk_that_fits']('A_Brisk', brisk, w['n'], .34)
    return vip
