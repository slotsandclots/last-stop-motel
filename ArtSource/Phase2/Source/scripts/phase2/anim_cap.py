"""Standing, talking and walking from recorded people (CMU motion capture, read by mocap.py), fitted to a Phase 2 character.
Called by anim.py (N = its namespace). The recording gives hips, trunk, head, arms and the way the feet travel; what a guest
carries stays in the hands it was made for, feet are held still or slide back at exactly the clip's speed, and every clip loops.
The data used in this project was obtained from mocap.cs.cmu.edu. The database was created with funding from NSF EIA-0196217."""
import math, numpy as np
from mathutils import Vector as V, Quaternion, Matrix
import mocap
from cap_cast import CAST
X, Y, Z = V((1, 0, 0)), V((0, 1, 0)), V((0, 0, 1)); deg = math.radians
NM = {'pelvis': 'Hips', 'spine_01': 'LowerBack', 'spine_02': 'Spine', 'spine_03': 'Spine1', 'neck_01': 'Neck', 'head': 'Head'}
for s, S in (('l', 'Left'), ('r', 'Right')):
    NM.update({f'clavicle_{s}': S + 'Shoulder', f'upperarm_{s}': S + 'Arm', f'lowerarm_{s}': S + 'ForeArm', f'hand_{s}': S + 'Hand', f'thigh_{s}': S + 'UpLeg', f'calf_{s}': S + 'Leg', f'foot_{s}': S + 'Foot', f'ball_{s}': S + 'ToeBase'})
NEXT = {'upperarm': ('ForeArm', 'lowerarm'), 'lowerarm': ('Hand', 'hand'), 'thigh': ('Leg', 'calf'), 'calf': ('Foot', 'foot')}
smooth = lambda x: x * x * (3 - 2 * x)


def make(N, who):
    R, rest, rq, hd = N['R'], N['rest'], N['restq'], N['head']; two_bone, set_chain, info, FPS = N['two_bone'], N['set_chain'], N['info'], 30
    LTH, LCA = N['L_TH'], N['L_CA']; LEG = LTH + LCA; ANK = hd('foot_l').z; PZ = rest['pelvis'].translation.z
    kids = {b: [c for c in R.order if R.parent[c] == b] for b in R.order}
    def below(b): return [b] + [x for c in kids[b] for x in below(c)]
    SUB = {b: below(b) for b in R.order}
    def turn(f, b, q):
        for x in SUB[b]: f['Q'][x] = q @ f['Q'][x]
    def quat(M): return Matrix([list(map(float, r)) for r in M]).to_quaternion()
    def mix(a, b, t):
        return {'P': a['P'].lerp(b['P'], t), 'Q': {n: q.slerp(b['Q'][n] if q.dot(b['Q'][n]) >= 0 else -b['Q'][n], t) for n, q in a['Q'].items()}}

    def mirrored(f):
        sw = lambda n: n[:-2] + ('_r' if n.endswith('_l') else '_l') if n.endswith(('_l', '_r')) else n
        o = {'P': V((f['P'].x, -f['P'].y, f['P'].z)), 'Q': {}}
        for n in R.order:
            q = f['Q'][sw(n)]; r = q @ rq[sw(n)].inverted(); o['Q'][n] = Quaternion((r.w, -r.x, r.y, -r.z)) @ rq[n]
        return o

    def take(name, t0, t1, flip=False, rate=1.):
        """seconds t0..t1 of a recording as poses, in the recording's own space (x forward at its start)"""
        m = mocap.load(name); ix = m['ix']; R0, P0 = m['R'][0], m['P'][0]; k = LEG / .88; sw = {}; F = len(m['R']) - 1
        for t, (nx, nb) in NEXT.items():
            for s, S in (('l', 'Left'), ('r', 'Right')):
                ds = V(P0[ix[S + nx]] - P0[ix[NM[f'{t}_{s}']]]).normalized(); sw[f'{t}_{s}'] = ds.rotation_difference((hd(f'{nb}_{s}') - hd(f'{t}_{s}')).normalized()).inverted()
        for s in 'lr': sw[f'hand_{s}'] = sw[f'lowerarm_{s}']
        top = np.percentile(m['P'][1:, ix['Hips'], 2], 90); out = []
        for i in range(int(round((t1 - t0) * FPS / rate)) + 1):
            f = min(max(int(round(t0 * FPS + i * rate)), 0), F - 1) + 1; Q = {}
            for n in R.order:
                b = NM.get(n)
                if b is None: Q[n] = Q[R.parent[n]] @ R.rel[n].to_quaternion() if R.parent[n] else rq[n].copy(); continue
                Q[n] = quat(m['R'][f, ix[b]] @ R0[ix[b]].T) @ sw.get(n, Quaternion()) @ rq[n]
            p = m['P'][f, ix['Hips']]; out.append({'P': V((p[0] * k, p[1] * k, PZ + (p[2] - top) * k)), 'Q': Q})
        return [mirrored(f) for f in out] if flip else out

    def fwd(f, b='pelvis'): d = f['Q'][b] @ rq[b].inverted() @ X; return math.atan2(d.y, d.x)
    def spin(fr, a, about=V((0, 0, 0))):
        q = Quaternion(Z, a)
        for f in fr: f['P'] = q @ (f['P'] - about); f['Q'] = {n: q @ x if n != 'Root' else x for n, x in f['Q'].items()}
    def mean_angle(a): return math.atan2(np.mean(np.sin(a)), np.mean(np.cos(a)))

    def leg(f, s, A, pole=None):
        """thigh and calf to the ankle A, knee kept on the side the recording had it"""
        W = R.fk(f); H, K, A0 = (W[f'{b}_{s}'].translation for b in ('thigh', 'calf', 'foot')); u = (A0 - H).normalized(); b = (K - H) - u * (K - H).dot(u)
        toe = f['Q'][f'foot_{s}'] @ rq[f'foot_{s}'].inverted() @ X; p = b.normalized() * .35 * min(1., b.length / .08) + V((toe.x, toe.y, 0)).normalized() * .9      # a straight leg has no side of its own
        K2, Ac, ext = two_bone(H, A, LTH, LCA, pole or p); set_chain(f, f'thigh_{s}', f'calf_{s}', H, K2, Ac, *N['hinge'][s]); return ext

    hinge_n = {}
    for s in 'lr':
        d = (rq[f'hand_{s}'].to_matrix() @ Y).normalized(); k = hd(f'pinky_01_{s}') - hd(f'index_01_{s}'); hinge_n[s] = (d, (k - d * k.dot(d)).normalized())
    def fingers(f, s, curl, thumb=(16, 4, 8)):
        q = f['Q'][f'hand_{s}'] @ rq[f'hand_{s}'].inverted(); d, kw = q @ hinge_n[s][0], q @ hinge_n[s][1]; g = -1 if s == 'r' else 1
        for i, n in enumerate(N['FINGERS'] + ['thumb']):
            for j in (1, 2, 3):
                b = f'{n}_0{j}_{s}'; ax, a = (kw, curl[j - 1] * (1 + .14 * i)) if n != 'thumb' else ((d, thumb[0]) if j == 1 else (kw, thumb[j - 1]))
                f['Q'][b] = Quaternion(ax, deg(g * a)) @ f['Q'][R.parent[b]] @ R.rel[b].to_quaternion()

    # how far out the clothes reach on the left, by height: a thin actor's hand must not end up inside a wide guest
    import bpy
    cl = []
    for o in bpy.data.objects:
        if o.name.split('_', 1)[-1] not in ('body', 'outfit', 'jacket', 'vest', 'vestIn', 'apron0'): continue
        gn = {g.index: g.name for g in o.vertex_groups}
        for v in o.data.vertices:
            if v.co.y > 0 and v.groups and gn[max(v.groups, key=lambda q: q.weight).group] in ('pelvis', 'thigh_l', 'spine_01', 'spine_02', 'spine_03'): cl.append((v.co.x, v.co.y, v.co.z))
    cl = np.array(cl)
    # recorded hands hang about 3 cm off the thigh of someone 17 cm wide there
    def wide(z): a = cl[np.abs(cl[:, 2] - z) < .05]; return float(a[:, 1].max()) if len(a) else .1
    def deep(z, y): a = cl[(np.abs(cl[:, 2] - z) < .05) & (np.abs(cl[:, 1] - y) < .06)]; return float(a[:, 0].max()) if len(a) else -.3

    def clear_arm(f, s='l', gap=.045):
        """opens the arm from the shoulder until elbow, wrist and knuckles are outside the clothes"""
        g = 1 if s == 'l' else -1; pq = f['Q']['pelvis'] @ rq['pelvis'].inverted(); yaw = fwd(f); inv = Quaternion(Z, -yaw)
        def need():
            W = R.fk(f); P = W['pelvis'].translation; n = 0.
            for b, m in ((f'lowerarm_{s}', .035), (f'hand_{s}', gap), (f'middle_01_{s}', gap), (f'middle_03_{s}', gap)):
                p = inv @ (W[b].translation - P); y, z = p.y * g, p.z + PZ
                if z > PZ + .35 or p.x > deep(z, max(0., y)) + .03: continue                     # in front of the body: free
                n = max(n, wide(z) + m - y)
            return n
        S = R.fk(f)[f'upperarm_{s}'].translation; tot = 0.
        for _ in range(3):
            n = need()
            if n <= .002: break
            a = min(.35, n / .5); tot += a; turn(f, f'upperarm_{s}', Quaternion(Quaternion(Z, yaw) @ X, g * a))
        return tot

    def loop(fr, k):
        """fr has k lead-in poses before the loop's own start; the last k poses melt into them"""
        out = [{'P': f['P'].copy(), 'Q': dict(f['Q'])} for f in fr[k:]]; n = len(out)
        for i in range(k):
            w = smooth((i + 1) / k); j = n - k + i; out[j] = mix(out[j], fr[i], w)
        out.append(mix(out[0], out[0], 0)); return out

    def relax(f, amount=1.):
        fingers(f, 'l', (15, 20, 13))

    held = N.get('CAP_LEFT')                                   # VIPs: puts what the left hand holds where it belongs
    def carry(f, i, n, walk):
        if N.get('NO_BAG'):
            clear_arm(f, 'r'); fingers(f, 'r', (15, 20, 13))
        else: N['bag_arm'](f)
        if held and held(f, i / n, walk): return
        clear_arm(f); relax(f)

    ARM = {}
    for s in 'lr':
        u_, f_ = hd(f'lowerarm_{s}') - hd(f'upperarm_{s}'), hd(f'hand_{s}') - hd(f'lowerarm_{s}'); ARM[s] = (u_.length, f_.length, u_.cross(f_).normalized(), rq[f'lowerarm_{s}'].inverted() @ rq[f'hand_{s}'])
    c_palm = N.get('PALM', -70)
    def soft(x, lo, hi, m=.06):
        """x kept between lo and hi, easing into the limit over the last m metres"""
        if x > hi - m: x = hi - m + m * math.tanh((x - hi + m) / m)
        if x < lo + m: x = lo + m - m * math.tanh((lo + m - x) / m)
        return x
    def desk_arm(fr, s, talk, big=1.):
        """a free arm for the desk: hangs at rest with the actor's small drift, and gestures between belt and chest, in front of
        its own side of the body, at a pace the eye can follow. The recorded arms reach out sideways and over the head."""
        g = 1 if s == 'l' else -1; La, Lf, nh, rel0 = ARM[s]; L = La + Lf; n = len(fr) - 1; Rr, Hq = [], []
        for f in fr[:n]:
            W = R.fk(f); iv = Quaternion(Z, -fwd(f)); q = iv @ (W[f'hand_{s}'].translation - W[f'upperarm_{s}'].translation); Rr.append((q.x / L, q.y * g / L, q.z / L)); Hq.append(f['Q'][f'lowerarm_{s}'].inverted() @ f['Q'][f'hand_{s}'])
        r = np.array(Rr); ker = lambda a, sg: sum(np.roll(a, d, 0) * math.exp(-.5 * (d / sg) ** 2) for d in range(-12, 13)) / sum(math.exp(-.5 * (d / sg) ** 2) for d in range(-12, 13))
        hang = np.array([.10, .16, -.955]); m = np.median(r, 0)
        if not talk: tgt = hang + np.clip(ker(r - m, 5) * .12, -.035, .035); lift = np.zeros(n)
        else:
            lift = np.array([smooth(min(1., max(0., (z + .90) / .30))) for z in ker(r, 3)[:, 2]])      # 0 hanging .. 1 gesturing
            G = np.array([[soft(x, .46, .68), soft(y - .06, -.14, .20), soft(z * .62 * big - .22, -.66, -.30)] for x, y, z in r]); lift = ker(lift, 4); tgt = ker(hang + (G - hang) * lift[:, None], 3.2)
            for _ in range(150):                                          # slows what is still too quick
                v = np.linalg.norm(np.roll(tgt, -1, 0) - tgt, axis=1) * L * FPS
                if v.max() <= 1.2: break
                w = np.clip((ker(v, 3) - .7) / .5, 0, 1)[:, None]; tgt = tgt * (1 - w) + ker(tgt, 3) * w
        qs = []
        for i in range(n):
            q = Hq[i] if Hq[i].dot(rel0) >= 0 else -Hq[i]; ang = rel0.rotation_difference(q).angle; qs.append(rel0.slerp(q, (.3 if talk else .1) * min(1., .9 / max(ang, 1e-3))))
        for _ in range(16): qs = [qs[i - 1].slerp(qs[(i + 1) % n], .5).slerp(qs[i], .4) for i in range(n)]
        for i, f in enumerate(fr):
            j = i % n; Sp = R.fk(f)[f'upperarm_{s}'].translation; yw = Quaternion(Z, fwd(f)); t = tgt[j] * L; Wp = Sp + yw @ V((t[0], t[1] * g, t[2]))
            E, Wc, _ = two_bone(Sp, Wp, La, Lf, yw @ V((-.55, g * (.42 - .30 * lift[j]), -.35 - .5 * lift[j]))); set_chain(f, f'upperarm_{s}', f'lowerarm_{s}', Sp, E, Wc, nh, nh); f['Q'][f'hand_{s}'] = f['Q'][f'lowerarm_{s}'] @ qs[j]
            if lift[j] > 0:                                       # an open hand: the palm turns in and up as it rises
                ax = (Wc - E).normalized(); tw = deg(g * c_palm * lift[j]); f['Q'][f'lowerarm_{s}'] = Quaternion(ax, tw * .5) @ f['Q'][f'lowerarm_{s}']; f['Q'][f'hand_{s}'] = Quaternion(ax, tw) @ f['Q'][f'hand_{s}']
        return lift
    def still(name, c):
        """A_Idle / A_Talk: feet stay put, everything above them is the recording"""
        tk, t0, t1 = c['take'], c['t'][0], c['t'][1]; k = c.get('melt', 20); r_ = c.get('rate', 1.); fr = take(tk, t0 - k / FPS * r_, t1, c.get('flip'), r_); fr = loop(fr, k); n = len(fr) - 1
        a = mean_angle([fwd(f) for f in fr]); spin(fr, -a); feet = N['IDLE_FEET']; mid = V(((feet['l'][0] + feet['r'][0]) / 2, 0, 0))
        c0 = V((np.mean([f['P'].x for f in fr]), np.mean([f['P'].y for f in fr]), 0)); sway = c.get('sway', .8)
        for f in fr: d = f['P'] - c0; f['P'] = V((mid.x + rest['pelvis'].translation.x + d.x * sway, d.y * sway, f['P'].z))
        # a guest at a desk doesn't bow over it with every phrase: most of the actor's leaning comes out of the lower back
        tilt = [(f['Q']['spine_03'] @ rq['spine_03'].inverted() @ Z) for f in fr]; tm = sum(tilt, V()) / len(tilt); lean = c.get('lean', .35 if name == 'A_Talk' else .8)
        for f, t in zip(fr, tilt): q = t.rotation_difference(tm); turn(f, 'spine_01', Quaternion().slerp(q, 1 - lean))
        # the head: less wandering than the actor's, so the guest keeps facing the desk
        ya = [math.remainder(fwd(f, 'head') - fwd(f), math.tau) + fwd(f) for f in fr]; m = float(np.mean(ya)); keep = c.get('look', .6)
        for f, y in zip(fr, ya): turn(f, 'neck_01', Quaternion(Z, (m * 0 + (y - m) * keep - y) * .5)); y2 = fwd(f, 'head'); turn(f, 'head', Quaternion(Z, (y - m) * keep - y2))
        pit = [math.asin(max(-1, min(1, -(f['Q']['head'] @ rq['head'].inverted() @ X).z))) for f in fr]; pm = float(np.mean(pit))
        if 'upright' in c:                                     # straightens a stooped actor: degrees shared over the back
            for f in fr:
                ax = Quaternion(Z, fwd(f)) @ Y
                for b in ('spine_01', 'spine_02', 'spine_03'): turn(f, b, Quaternion(ax, deg(-c['upright'] / 3)))
                turn(f, 'neck_01', Quaternion(ax, deg(c['upright'])))
        for f, p in zip(fr, pit):                              # chin level on average, half the actor's nodding and tilting
            q = Quaternion(Z, fwd(f, 'head')); turn(f, 'head', Quaternion(q @ Y, deg(c.get('chin', 2)) + (p - pm) * c.get('nod', .55) - p))
            sd = f['Q']['head'] @ rq['head'].inverted() @ Y; turn(f, 'head', Quaternion(q @ X, -math.asin(max(-1, min(1, sd.z))) * .55))
        ql = {s: Quaternion(Z, deg(12 if s == 'l' else -12)) @ rq[f'foot_{s}'] for s in 'lr'}; A = {s: V((feet[s][0], feet[s][1], ANK)) for s in 'lr'}
        # hips as high as both legs allow, with the straighter leg nearly straight
        up = 1e9
        for f in fr:
            W = R.fk(f)
            for s in 'lr': h = W[f'thigh_{s}'].translation; r = (h.xy - A[s].xy).length; up = min(up, ANK + math.sqrt((LEG * .993) ** 2 - r * r) - h.z)
        talk = name == 'A_Talk'; lift = None
        for s in 'lr' if N.get('NO_BAG') else 'l': lift = desk_arm(fr, s, talk, c.get('big', 1.)) if not held or s == 'r' or c.get('free') else None
        if talk:                                               # a line lasts two or three seconds, so the clip starts just before a gesture
            if lift is None: W_ = [R.fk(f)['hand_l'].translation for f in fr[:n]]; v = np.array([(W_[(i + 3) % n] - W_[i]).length for i in range(n)]); hot = v > np.percentile(v, 75)
            else: hot = lift > .35
            # the start with the most gesturing in the two and a half seconds after it, itself at rest
            score = [np.mean([hot[(i + d) % n] for d in range(8, 75)]) - .8 * np.mean([hot[(i + d) % n] for d in range(-3, 4)]) for i in range(n)]; st = int(np.argmax(score)); fr = fr[st:n] + fr[:st]; fr.append(mix(fr[0], fr[0], 0))
        # a hand that holds something still talks along: a third of the recorded hand's travel
        Ws = [R.fk(f) for f in fr]; rel = [W['hand_l'].translation - W['upperarm_l'].translation for W in Ws]; m = sum(rel, V()) / len(rel); off = [(r - m) * .32 for r in rel]
        off = [o * min(1., .075 / max(o.length, 1e-6)) for o in off]; off = [sum((off[(i + j) % n] for j in range(-3, 4)), V()) / 7 for i in range(n + 1)]
        for i, f in enumerate(fr):
            f['P'].z += up
            N['CAP_OFF'] = off[i]
            for s in 'lr': f['Q'][f'foot_{s}'] = ql[s].copy(); f['Q'][f'ball_{s}'] = Quaternion(Z, deg(12 if s == 'l' else -12)) @ rq[f'ball_{s}']; leg(f, s, A[s])
            carry(f, i, n, False)
        N['ground_feet'](name, fr); info[name] = dict(src=f'CMU {tk} {t0}-{t1} s', frames=n)

    HEEL, BALL = V((-.075, 0, -ANK)), V((hd('ball_l').x - hd('foot_l').x, 0, -ANK))

    def walk(name, c, speed=2.3):
        """A_Brisk: one recorded stride, its feet stretched to the clip's speed and held to the ground on the way back"""
        tk = c['take']; m = mocap.load(tk); T = (len(m['R']) - 2) / FPS; fr = take(tk, 0, T, c.get('flip')); F = len(fr)
        W = [R.fk(f) for f in fr]; px = np.array([f['P'][:] for f in fr]); ank = {s: np.array([w[f'foot_{s}'].translation[:] for w in W]) for s in 'lr'}
        # strides: from one furthest-forward left foot to the next, over a straight steady stretch
        v = np.gradient(px[:, :2], axis=0); v = np.array([v[max(0, i - 8):i + 9].mean(0) for i in range(F)]); u = v / (np.linalg.norm(v, axis=1, keepdims=True) + 1e-9)
        sep = ((ank['l'] - ank['r'])[:, :2] * u).sum(1); pk = [i for i in range(3, F - 3) if sep[i] == sep[i - 3:i + 4].max() and sep[i] > .5 * sep.max()]
        best = None
        for a, b in zip(pk, pk[1:]):
            if not 20 <= b - a <= 50 or a < 4: continue
            # how well the stride's end matches its start, and how straight it goes
            e = sum(2 * math.acos(min(1, abs(fr[a]['Q'][n].dot(fr[b]['Q'][n])))) for n in NM if not n.startswith(('hand', 'ball'))); w = abs(math.remainder(math.atan2(*v[b][::-1]) - math.atan2(*v[a][::-1]), math.tau))
            sp = np.linalg.norm(px[b, :2] - px[a, :2]) / (b - a) * FPS; sc = e + 6 * w - 1.5 * sp
            if a >= c.get('from', 0) * FPS and (best is None or sc < best[0]): best = (sc, a, b, sp)
        _, a, b, sp = best; L = b - a; dirn = math.atan2(*(px[b, :2] - px[a, :2])[::-1]); n = c['n']; CYC = speed * n / FPS
        k = min(6, a); st = [{'P': f['P'].copy(), 'Q': dict(f['Q'])} for f in fr[a - k:b + 1]]; spin(st, -dirn, V((px[a, 0], px[a, 1], 0)))
        P0, P1 = st[k]['P'].copy(), st[-1]['P'].copy(); src = P1.x - P0.x
        for i, f in enumerate(st): t = (i - k) / L; f['P'] = f['P'] - (P1 - P0) * t - V((P0.x, P0.y, 0)) if False else V((f['P'].x - P0.x - src * t, f['P'].y - P0.y - (P1.y - P0.y) * t, f['P'].z - (P1.z - P0.z) * t))
        cy = np.mean([f['P'].y for f in st[k:]])
        def at(t):                                                      # the closed stride at phase t: its last poses melt into those before its start
            t %= 1.; x = t * L; i = min(int(x), L - 1); f = mix(st[k + i], st[k + i + 1], x - i); w = (x - (L - k)) / k
            if w > 0: y = x - L + k; j = min(int(y), k - 1); f = mix(f, mix(st[j], st[j + 1], y - j), smooth(min(1, w)))
            return f
        raw = [at(i / n) for i in range(n)]; stretch = CYC / src
        # ankle paths against the hips' steady travel, with the foot's own roll
        A, Qf = {}, {}
        for s in 'lr':
            w = [R.fk(f)[f'foot_{s}'].translation for f in raw]; A[s] = np.array([[p.x * stretch, p.y - cy, p.z] for p in w]); Qf[s] = [f['Q'][f'foot_{s}'] @ rq[f'foot_{s}'].inverted() for f in raw]
        base = np.percentile(np.concatenate([[min((V(p) + q @ HEEL).z, (V(p) + q @ BALL).z) for p, q in zip(A[s], Qf[s])] for s in 'lr']), 12)
        w_ = c.get('feet', 1.); frames = [{'P': V((rest['pelvis'].translation.x + f['P'].x, (f['P'].y - cy) * c.get('sway', 1.), f['P'].z)), 'Q': dict(f['Q'])} for f in raw]; step = CYC / n
        plan = {}; ahead = []
        for s in 'lr':
            g = 1 if s == 'l' else -1; ps = [V((rest['pelvis'].translation.x + p[0], p[1] * w_ + g * c.get('apart', .012), p[2] - base)) for p in A[s]]; q = list(Qf[s])
            low = [min((p + r @ HEEL).z, (p + r @ BALL).z) for p, r in zip(ps, q)]
            # on the ground: from the furthest-forward heel for about the recorded share of the stride
            land = max(range(n), key=lambda i: ps[i].x); dn = 0
            while dn < n * .62 and low[(land + dn + 1) % n] < .035 + .02 * (dn < 3): dn += 1
            dn = max(int(n * .46), min(dn, int(n * .56))); mid = (land + dn // 2) % n
            yaw = [math.atan2(*(r @ X).yx) for r in q]; ym = mean_angle([yaw[(land + i) % n] for i in range(dn)]); ym = max(-.21, min(.21, ym)); ym = max(.03, ym * g) * g
            y0 = np.mean([(ps[(land + i) % n] + q[(land + i) % n] @ BALL).y for i in range(2, dn)]); bx = (ps[mid] + q[mid] @ BALL).x + (dn // 2) * step      # ball's x when it lands
            # the ball lands no further ahead than a standing-height leg reaches; the rest of the step is behind, over the toes
            want = rest['pelvis'].translation.x + c.get('land', .44) * n / 20 * LEG / .854; off = want - bx; ahead.append(round(-off, 3)); bx = want; ps = [p + V((off, 0, 0)) for p in ps]
            pitch = [math.asin(max(-1, min(1, -(r @ X).z))) for r in q]
            for i in range(-4, dn + 5):
                j = (land + i) % n; wgt = 1. if 0 <= i <= dn else smooth(max(0., 1 - (-i if i < 0 else i - dn) / 5)); p = pitch[j]
                if 0 <= i <= dn:
                    p = p if i < 3 else 0. if i < dn * .55 else max(0., p)                      # heel strike, flat, then up on the ball
                    if i < 3: p = min(0., max(-.42, p))
                r = Quaternion(Z, ym) @ Quaternion(Y, p); ball = V((bx - i * step, y0, 0))
                if p < 0: h = V((ball.x - (BALL.x - HEEL.x), y0, 0)) + Quaternion(Z, 0) @ V((0, 0, 0)); a_ = h - r @ HEEL
                else: a_ = ball - r @ BALL
                a_.z = max(a_.z, 0); ps[j] = ps[j].lerp(a_, wgt); q[j] = q[j].slerp(r if q[j].dot(r) >= 0 else -r, wgt)
            for j in range(n):
                z = min((ps[j] + q[j] @ HEEL).z, (ps[j] + q[j] @ BALL).z)
                if z < 0: ps[j].z -= z
            plan[s] = (ps, q, land, dn)
        # hips as high as the recording has them; a foot that trails out of reach rolls further over its toes first, and
        # only what is still missing after that lowers the hips
        lift = {}; HIP = c.get('drop', -.02) - np.mean([f['P'].z for f in frames]) + PZ
        def reach(i, s, up, W):
            p, q = plan[s][0][i] + V((0, 0, lift.get((i, s), 0))), plan[s][1][i]; h = W[f'thigh_{s}'].translation + V((0, 0, up)); lim = LEG * .996
            if (p - h).length <= lim or p.x > h.x: return p, q, max(0., p.z + math.sqrt(max(1e-4, lim ** 2 - (h.xy - p.xy).length_squared)) - h.z if (p - h).length > lim else 0.)
            ball = p + q @ BALL; a = 0.
            while a < deg(40) and (p - h).length > lim: a += deg(1); q2 = q @ Quaternion(Y, a); p = ball - q2 @ BALL
            return p, q @ Quaternion(Y, a), 0.
        N['CAP_OFF'] = V((0, 0, 0))
        def build():
            out = [{'P': f0['P'].copy(), 'Q': dict(f0['Q'])} for f0 in frames]
            Ws = [R.fk(f) for f in out]; ups = []
            # each moment lowers the hips only as far as its own legs need: low with the feet apart, tall as one passes the other
            for i in range(n):
                u = HIP
                for _ in range(40):
                    if max((Ws[i][f'thigh_{s}'].translation + V((0, 0, u)) - reach(i, s, u, Ws[i])[0]).length for s in 'lr') <= LEG * .9975: break
                    u -= .003
                ups.append(u)
            low = [min(ups[(i + d) % n] for d in (-1, 0, 1)) for i in range(n)]; g = [math.exp(-.5 * (d / 1.4) ** 2) for d in range(-4, 5)]
            ups = [min(sum(g[d + 4] * low[(i + d) % n] for d in range(-4, 5)) / sum(g), ups[i]) for i in range(n)]; up = min(ups)
            for i in range(n):
                for s in 'lr': out[i][s] = reach(i, s, ups[i], Ws[i])[:2]
            for i, f in enumerate(out):
                f['P'].z += ups[i]
                for s in 'lr':
                    p, q = f.pop(s); f['Q'][f'foot_{s}'] = q @ rq[f'foot_{s}']; leg(f, s, p)
                    pt = math.asin(max(-1, min(1, -(q @ X).z))); on = (i - plan[s][2]) % n <= plan[s][3]
                    f['Q'][f'ball_{s}'] = (q @ Quaternion(Y, -max(0., pt) * (1. if on else .35))) @ rq[f'ball_{s}']
                hy = fwd(f, 'head'); turn(f, 'head', Quaternion(Z, -hy * .7)); pi = math.asin(max(-1, min(1, -(f['Q']['head'] @ rq['head'].inverted() @ X).z))); turn(f, 'head', Quaternion(Y, (deg(c.get('chin', 2)) - pi) * .75))
                carry(f, i, n, True)
            out.append(mix(out[0], out[0], 0)); return out, up, ups
        out, up, ups = build()
        if up - HIP < c.get('sink', -.055) and n > c.get('least', 19): return walk(name, dict(c, n=n - 1), speed)
        for it in range(4):
            out, up, ups = build(); act = N['write'](name, out); zl, zr = N['boot_lows'](act, n); w0 = min(zl.min(), zr.min())
            if w0 > -.0015: break
            for i in range(n):
                for s, z in (('l', zl[i]), ('r', zr[i])):
                    if z < -.0005: lift[(i, s)] = lift.get((i, s), 0) - z
        print(f'{name}: CMU {tk} stride {a / FPS:.2f}-{b / FPS:.2f} s, {sp:.2f} m/s there, stretched x{stretch:.2f}, feet moved back {ahead}, hips {up - HIP:+.3f} to {max(ups) - HIP:+.3f}, contact l/r {plan["l"][3]}/{plan["r"][3]} of {n}, lowest sole {w0 * 1000:.1f} mm')
        info[name] = dict(src=f'CMU {tk} {a / FPS:.2f}-{b / FPS:.2f} s', frames=n, design=dict(CYCLE=round(CYC, 4), N=n))

    c = CAST[who]
    if 'idle' in c: still(c.get('idle_name', 'A_Idle'), c['idle'])
    if 'talk' in c: still('A_Talk', c['talk'])
    if 'walk' in c: walk(c.get('walk_name', 'A_Brisk'), c['walk'], c.get('speed', 2.3))
