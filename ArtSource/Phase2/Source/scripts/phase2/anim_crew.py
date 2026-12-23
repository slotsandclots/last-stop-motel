"""Clips for the handyman and the stock runner (called through anim_clerk.make, which supplies the hand helpers).
All walks are designed for 2.1 m/s like the housekeeper's; the game plays them by distance.
Handy:  A_IdleStaff and A_Walk with the wrench in the right fist, A_Fix (turning it at chest height).
Runner: A_IdleStaff, A_Walk (empty hands), A_Carry / A_Hold (both hands on the box the game holds 45 cm in front, 1.08 m up,
        34 x 40 x 28 cm), A_Stock (filling a shelf), A_Cheer (arms up, walking), A_Phone."""
import math
from mathutils import Vector as V, Quaternion
tau = 2 * math.pi
BOX = dict(x=.45, y=.20, z=1.08)


def stride(n):
    k = n / 20
    return dict(N=n, CYCLE=2.1 * n / 30, duty=.55, land=.41 * k, foot_y=.09, bob=.016, lift=.085, lean=3.5, toeoff=50, toeoff_t0=.45, toeoff_pow=1.35, max_reach=.997, head_tilt=1.0, pelvis_drop=.022, bob_sign=1, heel=16)


def handy(N, base, turn, below, hand, fingers):
    N['ual_clip']('A_IdleStaff', 'Idle_Loop', feet=N['IDLE_FEET']); N['walk_that_fits']('A_Walk', stride, 20, .34)
    n = 48; fr = base(n); ex = []
    for i, f in enumerate(fr):
        a = tau * i / n; turn(f, below('spine_01'), Quaternion(V((0, 1, 0)), math.radians(7 + 1.2 * math.sin(a)))); turn(f, below('neck_01'), Quaternion(V((0, 1, 0)), math.radians(10)))
        s = math.sin(a) if math.sin(a) > 0 else .8 * math.sin(a)                       # a firm pull, then back for another bite
        ex.append(hand(f, 'r', V((.36 + .02 * math.cos(a), -.10 - .05 * s, 1.13 - .055 * s)), 25, 5, 25 - 22 * s, (66, 78, 45)))
        ex.append(hand(f, 'l', V((.37, .15, 1.10 + .004 * math.sin(2 * a))), 26, 0, 30, (30, 34, 20)))
    print('A_Fix extension', min(ex), max(ex)); N['ground_feet']('A_Fix', fr); N['info']['A_Fix'] = dict(src='UAL1 Idle_Loop + arm IK', frames=n)


def runner(N, base, turn, below, hand, fingers):
    R = N['R']; L = N['L_UA'] + N['L_FA']
    def swing(f, t):                                                     # empty hands: arms swing against the legs
        ex = []
        for s, sg in (('r', 1), ('l', -1)):
            Sp = R.fk(f)[f'upperarm_{s}'].translation; w = sg * math.cos(tau * (t - .10)); an = math.radians(4 + 25 * w); out = -sg * .035
            ex.append(hand(f, s, Sp + V((math.sin(an) * L * .93, out, -math.cos(an) * L * .93)), 0, 74 - 14 * w, 80, (24, 30, 18)))
        return max(ex)
    def hold(f, t=0):
        ex = []
        for s, sg in (('r', 1), ('l', -1)): ex.append(hand(f, s, V((BOX['x'] - .15, -sg * (BOX['y'] + .035), BOX['z'] - .03)), 6, 8, 88, (6, 8, 5)))
        return max(ex)
    def cheer(f, t):
        ex = []
        for s, sg in (('r', 1), ('l', -1)):
            Sp = R.fk(f)[f'upperarm_{s}'].translation; b = math.sin(2 * tau * t); ex.append(hand(f, s, Sp + V((.15 + .02 * b, -sg * .25, L * (.46 + .09 * b))), -8, -70, 40, (66, 80, 48)))
        return max(ex)
    n = 60; fr = base(n)
    N['ground_feet']('A_IdleStaff', fr); N['info']['A_IdleStaff'] = dict(src='UAL1 Idle_Loop (empty hands)', frames=n)
    for name, arms in (('A_Walk', swing), ('A_Carry', hold), ('A_Cheer', cheer)): N['walk_that_fits'](name, lambda n, arms=arms: dict(stride(n), arms=arms), 20, .34)
    def still(name, n, pose, src):
        fr = base(n); ex = [pose(f, tau * i / n) for i, f in enumerate(fr)]; print(name, 'extension', max(ex)); N['ground_feet'](name, fr); N['info'][name] = dict(src=src, frames=n)
    still('A_Hold', 60, lambda f, a: hold(f), 'UAL1 Idle_Loop + arm IK round a 40 cm box')
    def stock(f, a):
        turn(f, below('spine_01'), Quaternion(V((0, 1, 0)), math.radians(4))); r, l = max(0, math.sin(a)), max(0, -math.sin(a))
        return max(hand(f, 'r', V((.32 + .10 * r, -.14, 1.12 + .22 * r)), 12, 0, 60, (34, 40, 24)), hand(f, 'l', V((.32 + .10 * l, .14, 1.12 + .22 * l)), 12, 0, 60, (34, 40, 24)))
    still('A_Stock', 40, stock, 'UAL1 Idle_Loop + arm IK, hands taking turns at a shelf')
    def phone(f, a):
        W = R.fk(f); h = W['head'].translation; return hand(f, 'r', V((h.x + .035, h.y - .150, h.z - .085)), 18, -66, 95, (40, 48, 30))
    still('A_Phone', 60, phone, 'UAL1 Idle_Loop + right hand at the ear')
