"""Clips for a clerk behind the counter (called by anim.py when the config says clips='clerk'; N = anim.py's namespace).
A_IdleStaff: UAL Idle_Loop with empty relaxed hands. A_Serve: same stance, both forearms over a counter (top 1.05 m), hands
writing / shuffling. A_Nap: standing, chest and head slumped forward, slow breathing."""
import math
from mathutils import Vector, Quaternion, Matrix

COUNTER = 1.05


def make(N, crew=None):
    R, rest, restq = N['R'], N['rest'], N['restq']; head, two_bone, set_chain = N['head'], N['two_bone'], N['set_chain']
    basis3, resample_src, FINGERS, info = N['basis3'], N['resample_src'], N['FINGERS'], N['info']
    Yax = Vector((0, 1, 0)); Zax = Vector((0, 0, 1)); tau = 2 * math.pi
    act = N['rt'].use('Idle_Loop'); L = act.frame_range[1]
    ARM = {}
    for s in 'lr':
        ua = head(f'lowerarm_{s}') - head(f'upperarm_{s}'); fa = head(f'hand_{s}') - head(f'lowerarm_{s}')
        d = (restq[f'hand_{s}'].to_matrix() @ Yax).normalized(); k = head(f'pinky_01_{s}') - head(f'index_01_{s}'); k = (k - d * k.dot(d)).normalized()
        ARM[s] = dict(n=ua.cross(fa).normalized(), d=d, k=k)

    def base(n):
        fr = resample_src('Idle_Loop', [i * L / n for i in range(n + 1)]); N['lock_root'](fr); N['move_feet'](fr, N['IDLE_FEET']); N['stand_tall'](fr, arm_l=9, arm_r=0); return fr

    def turn(fr, bones, q):
        for b in bones: fr['Q'][b] = q @ fr['Q'][b]

    def below(b0):
        out = []
        for b in R.order:
            p = b
            while p and p != b0: p = R.parent[p]
            if p: out.append(b)
        return out

    def fingers(fr, s, curl):
        q = fr['Q'][f'hand_{s}'] @ restq[f'hand_{s}'].inverted(); kw = q @ ARM[s]['k']; sg = -1 if s == 'r' else 1
        for f in FINGERS + ['thumb']:
            for j in (1, 2, 3):
                b = f'{f}_0{j}_{s}'; b0 = fr['Q'][R.parent[b]] @ R.rel[b].to_quaternion()
                a = curl[j - 1] if f != 'thumb' else (0, 8, 8)[j - 1]
                fr['Q'][b] = Quaternion(kw, math.radians(sg * a)) @ b0

    def hand(fr, s, W, yaw, pitch, roll, curl):
        """wrist to W, palm down; yaw = fingers toward the midline, pitch = fingers down, roll = thumb side up (degrees)"""
        sg = 1 if s == 'r' else -1
        Sp = R.fk(fr)[f'upperarm_{s}'].translation
        E, Wc, ext = two_bone(Sp, W, N['L_UA'], N['L_FA'], Vector((-.45, -.55 * sg, -1)))
        set_chain(fr, f'upperarm_{s}', f'lowerarm_{s}', Sp, E, Wc, ARM[s]['n'], ARM[s]['n'])
        y, p = math.radians(yaw) * sg, math.radians(pitch)
        d = Vector((math.cos(y) * math.cos(p), math.sin(y) * math.cos(p), -math.sin(p)))
        k = Quaternion(d, math.radians(roll) * sg) @ Vector((0, -sg, 0)); k = (k - d * k.dot(d)).normalized()
        fr['Q'][f'hand_{s}'] = (basis3(d, k) @ basis3(ARM[s]['d'], ARM[s]['k']).inverted()).to_quaternion() @ restq[f'hand_{s}']
        fingers(fr, s, curl); return ext

    if crew: return crew(N, base, turn, below, hand, fingers)

    n = int(round(L)); fr = base(n); N['ground_feet']('A_IdleStaff', fr)
    info['A_IdleStaff'] = dict(src='UAL1 Idle_Loop (empty hands)', frames=n)

    n = 72; fr = base(n); exts = []
    for i, f in enumerate(fr):
        a = tau * i / n
        lean = Quaternion(Yax, math.radians(5 + .8 * math.sin(a)))
        turn(f, below('spine_01'), lean)
        turn(f, below('neck_01'), Quaternion(Yax, math.radians(9 + 2 * math.sin(a + .6))) )
        turn(f, below('head'), Quaternion(Zax, math.radians(4 * math.sin(a))) @ Quaternion(Yax, math.radians(6)))
        # right hand writes / stamps in small strokes, left hand slides papers toward it
        zr = COUNTER + .062 + .018 * max(0, math.sin(2 * a)) ** 2
        exts.append(hand(f, 'r', Vector((.33 + .018 * math.sin(4 * a), -.15 + .035 * math.sin(a), zr)), 28, 14, 12, (32, 38, 22)))
        zl = COUNTER + .055 + .012 * max(0, math.sin(a)) ** 2
        exts.append(hand(f, 'l', Vector((.32 + .035 * math.sin(a + 1.2), .17 + .03 * math.cos(a), zl)), 24, 8, 4, (14, 16, 10)))
    print('A_Serve arm extension', round(min(exts), 3), round(max(exts), 3))
    N['ground_feet']('A_Serve', fr); info['A_Serve'] = dict(src='UAL1 Idle_Loop + arm IK over a 1.05 m counter', frames=n, counter_top_m=COUNTER)

    n = 150; fr = base(n); ref = {k: v.copy() for k, v in fr[0]['Q'].items()}; P0 = fr[0]['P'].copy()
    for i in range(n + 1):
        a = tau * i / n; br = math.sin(2 * a)                                # two slow breaths in 5 s
        f = {'P': P0.copy(), 'Q': {k: v.copy() for k, v in ref.items()}}
        for b, deg in (('spine_01', 7 - .5 * br), ('spine_02', 8 - .8 * br), ('spine_03', 9 - 1.2 * br), ('neck_01', 18 + .6 * br), ('head', 17 + 1.0 * br)):
            turn(f, below(b), Quaternion(Yax, math.radians(deg)))
        turn(f, below('head'), Quaternion(Vector((1, 0, 0)), math.radians(6 + .8 * math.sin(a))))
        for s in 'lr':                                                       # arms hang straight down from the slumped shoulders
            turn(f, below(f'upperarm_{s}'), Quaternion(Yax, math.radians(-21 + 2.0 * br)))
        fr[i] = f
    N['ground_feet']('A_Nap', fr); info['A_Nap'] = dict(src='UAL1 Idle_Loop frame 0 + procedural slump and breathing', frames=n)
