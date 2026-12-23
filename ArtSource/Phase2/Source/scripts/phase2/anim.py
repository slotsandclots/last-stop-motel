"""Step 2 (Phase 2, any character; from scripts/mpfb_ingame/anim.py): in-game clips on the MPFB game_engine rig
(facing +X, 30 fps, in place, loops with last == first).
Guests: A_Idle (UAL Idle_Loop, bag in the right fist), A_Walk (UAL Walk_Loop), A_Hurry (procedural foot-locked legs,
        UAL jog upper body, same 2.94 m design cycle as Ben).
Dot:    A_Walk (procedural foot-locked walk for 2.1 m/s, UAL walk upper body, caddy), A_IdleStaff and A_Clean
        (retargeted from the Phase 1 clips, caddy arm re-solved, feet grounded).
Usage: python -I anim.py <Name>  (build/<Name>/work/prep.blend -> work/anim.blend + work/anim_info.json)"""
import bpy, sys, math, json
import numpy as np
from mathutils import Matrix, Vector, Quaternion
sys.path.insert(0, '/home/claude/art/scripts/phase2')
import rig as RG
from ingame import BEN_HURRY
import p2ctx as X
NAME = sys.argv[-1]; G = X.cfg(NAME)

W_DIR = X.work_dir(NAME)
bpy.ops.wm.open_mainfile(filepath=f'{W_DIR}/prep.blend')
arm = bpy.data.objects['Armature']
R = RG.Rig(arm)
src, made = RG.import_ual()
for o in made: o.hide_set(False) if False else None
rt = RG.Retarget(R, src)
X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))

# ------------------------------------------------------------------ hurry design (all tunable)
HURRY = dict(BEN_HURRY, **G.get('hurry', {}))
IDLE_FEET = G['idle_feet']                       # ankle xy targets for the idle stance
BAG = dict(off=Vector(G['bag_off']))             # grip point relative to the right shoulder joint (world)
BEN_ARM = .5069
GRIP = dict(curl01=-78, curl02=-88, curl03=-22, thumb01=-60, thumb02=20, thumb03=0)

rest = R.rest; restq = R.restq
def bone_len(a, b): return (rest[b].translation - rest[a].translation).length
def head(n): return rest[n].translation.copy()


def frame_basis(y, n):
    """Orthonormal 3x3 with columns (x, y, z) where y = dir, x = hinge (perp to y)."""
    y = y.normalized(); x = (n - y * n.dot(y)).normalized(); z = x.cross(y)
    return Matrix((x, y, z)).transposed()


def two_bone(Sp, Wp, L1, L2, pole):
    d = Wp - Sp; D = d.length
    D = min(D, (L1 + L2) * .995); u = d.normalized()
    cosA = (L1 * L1 + D * D - L2 * L2) / (2 * L1 * D); cosA = max(-1, min(1, cosA)); sinA = math.sqrt(1 - cosA * cosA)
    pp = (pole - u * pole.dot(u)).normalized()
    E = Sp + L1 * (cosA * u + sinA * pp)
    Wc = Sp + u * D
    return E, Wc, (Wp - Sp).length / (L1 + L2)


def set_chain(fr, up, lo, Sp, E, Wp, n_rest_up, n_rest_lo):
    """Writes world rotations of a 2-bone chain so it passes S->E->W, mapping the rest hinge onto the new hinge."""
    n_new = (E - Sp).cross(Wp - E).normalized()
    for b, a, c, nr in ((up, Sp, E, n_rest_up), (lo, E, Wp, n_rest_lo)):
        M0 = frame_basis(restq[b].to_matrix() @ Y, nr)
        M1 = frame_basis(c - a, n_new)
        fr['Q'][b] = (M1 @ M0.inverted()).to_quaternion() @ restq[b]


# rest hinge axes
ua0 = (head('lowerarm_r') - head('upperarm_r')); fa0 = (head('hand_r') - head('lowerarm_r'))
N_ARM = ua0.cross(fa0).normalized()
L_UA, L_FA = ua0.length, fa0.length
def leg_rest_hinge(side):
    return X.cross(head(f'calf_{side}') - head(f'thigh_{side}')).normalized(), X.cross(head(f'foot_{side}') - head(f'calf_{side}')).normalized()
L_TH, L_CA = bone_len('thigh_l', 'calf_l'), bone_len('calf_l', 'foot_l')
ARM_K = (bone_len('upperarm_r', 'lowerarm_r') + bone_len('lowerarm_r', 'hand_r')) / BEN_ARM if G.get('scale_from_ben', True) else 1.0
BAG['off'] = BAG['off'] * ARM_K
print('arm length ratio to Ben', round(ARM_K, 3), 'bag offset', tuple(round(x, 3) for x in BAG['off']))
L_FT = bone_len('foot_l', 'ball_l')
print('lengths upperarm %.3f forearm %.3f thigh %.3f calf %.3f foot %.3f' % (L_UA, L_FA, L_TH, L_CA, L_FT))

# ------------------------------------------------------------------ right hand: target orientation + fist
d0 = (restq['hand_r'].to_matrix() @ Y).normalized()
k0 = (head('pinky_01_r') - head('index_01_r')); k0 = (k0 - d0 * k0.dot(d0)).normalized()
def basis3(a, b):
    c = a.cross(b); return Matrix((a, b, c)).transposed()
HAND_DIR = Vector((0, 0, -1)); HAND_K = Vector((-1, 0, 0))      # fingers down, index forward / pinky back
QH = (basis3(HAND_DIR, HAND_K) @ basis3(d0, k0).inverted()).to_quaternion() @ restq['hand_r']
FINGERS = ['index', 'middle', 'ring', 'pinky']


def fist(fr):
    """Right hand fingers curled (world rotations from the hand's current world rotation)."""
    Qh = fr['Q']['hand_r']
    kw = (Qh @ restq['hand_r'].inverted()) @ k0                 # knuckle axis in world, follows the hand
    dw = (Qh @ restq['hand_r'].inverted()) @ d0
    for f in FINGERS + ['thumb']:
        for j in (1, 2, 3):
            b = f'{f}_0{j}_r'; p = R.parent[b]
            base = fr['Q'][p] @ R.rel[b].to_quaternion()
            if f == 'thumb':
                ax, ang = (dw, GRIP['thumb01']) if j == 1 else (kw, GRIP[f'thumb0{j}'])
            else:
                ax, ang = kw, GRIP[f'curl0{j}'] + {('index', 2): 6, ('pinky', 2): 12, ('index', 3): 12, ('pinky', 3): 18}.get((f, j), 0)      # the short outer fingers stop at the palm
            fr['Q'][b] = Quaternion(ax, math.radians(ang)) @ base


def grip_local():
    """Grip centre in the hand bone's frame, from the curled middle finger (rest hand)."""
    fr = R.rest_frame(); fr['Q']['hand_r'] = restq['hand_r']; fist(fr); Wm = R.fk(fr)
    pts = [Wm['middle_01_r'].translation, Wm['middle_02_r'].translation, Wm['middle_03_r'].translation,
           Wm['middle_03_r'] @ Vector((0, bone_len('middle_02_r', 'middle_03_r'), 0)) if False else
           Wm['middle_03_r'].translation + Wm['middle_03_r'].to_3x3() @ Vector((0, .02, 0))]
    c = sum(pts, Vector()) / len(pts)
    return restq['hand_r'].inverted() @ (c - head('hand_r'))
GRIP_LOCAL = grip_local()
print('grip local', GRIP_LOCAL, 'dist from wrist', GRIP_LOCAL.length)


def hang_offset():
    """Natural carry: the arm hangs nearly straight, just far enough out for the bag to clear the hip. Returns the grip
    point relative to the shoulder joint and how far the bag hangs below / reaches inward from the grip."""
    bag = bpy.data.objects.get(f'{NAME}_Bag')
    if bag is None: return None, 0.0
    for v in bag.data.vertices: v.co.y = -.478 + (v.co.y + .478) * G.get('bag_thin', 1.0)     # a fat duffel pushes the arm out
    bag.data.update()
    c = np.array([v.co[:] for v in bag.data.vertices])
    drop = .8709 - float(c[:, 2].min())
    gz = head('upperarm_r').z - (L_UA + L_FA) * .95 - GRIP_LOCAL.length            # about where the fist hangs
    legs = []
    for o in bpy.data.objects:
        if o.name.split('_')[-1] not in ('body', 'outfit', 'jacket'): continue
        gn = {g.index: g.name for g in o.vertex_groups}
        for v in o.data.vertices:
            if v.groups and v.co.y < 0 and gn[max(v.groups, key=lambda q: q.weight).group] in ('pelvis', 'thigh_r', 'calf_r', 'spine_01'): legs.append((v.co.z, -v.co.y))
    legs = np.array(legs)
    outer = lambda z, h: float(legs[np.abs(legs[:, 0] - z) < h][:, 1].max(initial=0))
    hip = outer(gz + .03, .07); need = hip + .035                                   # knuckles beside the hip
    for z in np.arange(c[:, 2].min(), .8709 - .06, .03):                            # bag against the leg, slice by slice
        sl = c[np.abs(c[:, 2] - z) < .02]
        if len(sl): need = max(need, outer(gz + z - .8709, .03) + (float(sl[:, 1].max()) + .478) * G.get('bag_clear', 1.0) + .008)
    inner = need - hip
    lat = max(need + head('upperarm_r').y, .06)
    reach = (L_UA + L_FA) * .975
    lat_w = min(lat, reach * .5)
    off = Vector((.03, -lat_w, -math.sqrt(reach ** 2 - lat_w ** 2 - .03 ** 2))) + QH @ GRIP_LOCAL
    print('hang: hip %.3f bag inner %.3f lateral %.3f angle %.1f deg drop %.3f' % (hip, inner, lat, math.degrees(math.asin(lat_w / reach)), drop))
    return off, drop


HANG, BAG_DROP = None, 0.0
FLOOR_GAP = .06


def bag_arm(fr, clav_from_spine=False, off=None):
    off = off if off is not None else HANG if HANG is not None else BAG['off']
    if clav_from_spine:
        fr['Q']['clavicle_r'] = fr['Q']['spine_03'] @ R.rel['clavicle_r'].to_quaternion()
    Wm = R.fk(fr)
    Sp = Wm['upperarm_r'].translation
    G = Sp + off
    if BAG_DROP: G.z = max(G.z, BAG_DROP + FLOOR_GAP)          # short people keep the elbow bent so the bag stays off the floor
    Wp = G - QH @ GRIP_LOCAL
    E, Wc, ext = two_bone(Sp, Wp, L_UA, L_FA, Vector((-1, -.35, 0)))
    set_chain(fr, 'upperarm_r', 'lowerarm_r', Sp, E, Wc, N_ARM, N_ARM)
    fr['Q']['hand_r'] = QH
    fist(fr)
    return ext


HANG, BAG_DROP = hang_offset()

# ------------------------------------------------------------------ helpers
def resample_src(clip, times):
    rt.use(clip)
    return [rt.sample(t) for t in times]


def steady(frames, bone, keep):
    """Blend a bone's world rotation toward its loop average: keep=1 unchanged, 0 = frozen."""
    ref = RG.qavg([f['Q'][bone] for f in frames])
    for f in frames:
        q = f['Q'][bone]
        if q.dot(ref) < 0: q = -q
        f['Q'][bone] = ref.slerp(q, keep)


def lock_root(frames):
    for f in frames: f['Q']['Root'] = restq['Root'].copy()


shoe_objs = [bpy.data.objects[f'{NAME}_shoes']]
def lowest_sole(action, n):
    arm.animation_data.action = action
    try: arm.animation_data.action_slot = action.slots[0]
    except Exception: pass
    dg = bpy.context.evaluated_depsgraph_get(); out = []
    for i in range(n + 1):
        bpy.context.scene.frame_set(i); dg = bpy.context.evaluated_depsgraph_get()
        z = 1e9
        for o in shoe_objs:
            e = o.evaluated_get(dg); me = e.to_mesh()
            co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', co)
            z = min(z, float((np.array(e.matrix_world) @ np.c_[co.reshape(-1, 3), np.ones(len(me.vertices))].T)[2].min()))
            e.to_mesh_clear()
        out.append(z)
    return np.array(out)


def boot_lows(action, n):
    """Per frame lowest z of the left and right boot (world)."""
    arm.animation_data.action = action
    try: arm.animation_data.action_slot = action.slots[0]
    except Exception: pass
    o = bpy.data.objects[f'{NAME}_shoes']
    left = np.array([v.co.y > 0 for v in o.data.vertices])
    zl, zr = [], []
    for i in range(n + 1):
        bpy.context.scene.frame_set(i); dg = bpy.context.evaluated_depsgraph_get()
        e = o.evaluated_get(dg); me = e.to_mesh()
        co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', co); z = co.reshape(-1, 3)[:, 2] + e.matrix_world.translation.z
        zl.append(float(z[left].min())); zr.append(float(z[~left].min())); e.to_mesh_clear()
    return np.array(zl), np.array(zr)


def ground_feet(name, frames, lo=.03, hi=.06, iters=3):
    """Source gaits whose feet float/dig: pelvis set so the median planted boot sits on the floor, then each boot that
    is near the floor (lowest point < lo, fading out by hi) is moved onto it with leg IK (foot rotation kept)."""
    act = write(name, frames); n = len(frames) - 1
    zl, zr = boot_lows(act, n)
    base = float(np.median(np.minimum(zl, zr)))
    for f in frames: f['P'] = f['P'] - Vector((0, 0, base))
    worst = 0
    for it in range(iters):
        act = write(name, frames); zl, zr = boot_lows(act, n)
        for i, fr in enumerate(frames[:-1]):
            for side, z in (('l', zl[i]), ('r', zr[i])):
                w = 1.0 if z < lo else (0.0 if z > hi else 1 - (z - lo) / (hi - lo))
                if w <= 0 or abs(z) < 1e-4: continue
                Wm = R.fk(fr)
                hip = Wm[f'thigh_{side}'].translation; K = Wm[f'calf_{side}'].translation
                A = Wm[f'foot_{side}'].translation + Vector((0, 0, -z * w))
                pole = K - (hip + A) / 2
                K2, Ac, ext = two_bone(hip, A, L_TH, L_CA, pole)
                worst = max(worst, ext)
                # minimal swing of thigh and calf (keeps the source twist, so grounded and free frames match)
                for b, a0, b0, a1, b1 in ((f'thigh_{side}', hip, K, hip, K2), (f'calf_{side}', K, Wm[f'foot_{side}'].translation, K2, Ac)):
                    fr['Q'][b] = (b0 - a0).rotation_difference(b1 - a1) @ fr['Q'][b]
    act = write(name, frames); zl, zr = boot_lows(act, n)
    print(name, 'feet grounded: base %.4f, worst leg extension %.3f, planted boot z range %.4f..%.4f' %
          (base, worst, min(zl.min(), zr.min()), np.median(np.minimum(zl, zr))))
    return act


def leg_hinge_now(fr, side):
    """Rest hinges for set_chain that keep the current thigh/calf twist (hinge = the bones' rest x axes, which is what
    set_chain maps onto the new bend-plane normal)."""
    return hinge[side]


def move_feet(frames, targets):
    """Moves each ankle by a constant offset (target - frame-0 position, xy only) with leg IK; foot rotations kept."""
    W0 = R.fk(frames[0])
    delta = {sd: Vector((targets[sd][0], targets[sd][1], 0)) - Vector((W0[f'foot_{sd}'].translation.x, W0[f'foot_{sd}'].translation.y, 0)) for sd in targets}
    worst = 0
    for fr in frames:
        Wm = R.fk(fr)
        for side, dl in delta.items():
            hip = Wm[f'thigh_{side}'].translation; K = Wm[f'calf_{side}'].translation; A0 = Wm[f'foot_{side}'].translation
            A = A0 + dl
            K2, Ac, ext = two_bone(hip, A, L_TH, L_CA, Vector((1, .15 if side == 'l' else -.15, 0))); worst = max(worst, ext)   # knees forward, slightly out
            for b, a0, b0, a1, b1 in ((f'thigh_{side}', hip, K, hip, K2), (f'calf_{side}', K, A0, K2, Ac)):
                fr['Q'][b] = (b0 - a0).rotation_difference(b1 - a1) @ fr['Q'][b]
    print('feet moved', {k: tuple(round(x, 3) for x in v) for k, v in delta.items()}, 'worst extension %.3f' % worst)


def stand_tall(frames, feet=None, ext=.992, lean=3.0, arm_l=12.0, elbow_l=12.0, arm_r=0.0, trunk=True):
    """The library idle is a game-ready crouch (knees 33 deg, arms held out). Makes it a relaxed stand: pelvis raised until
    the straighter leg is nearly extended, trunk more upright, free arm closer to the body. The sway is kept."""
    if trunk:
        ql = Quaternion(Y, math.radians(-lean))
        up_b = [b for b in R.order if b not in ('Root', 'pelvis') and not b.startswith(('thigh', 'calf', 'foot', 'ball'))]
        for fr in frames:
            for b in up_b: fr['Q'][b] = ql @ fr['Q'][b]
            for b in ('neck_01', 'head'): fr['Q'][b] = ql.inverted() @ fr['Q'][b]
    for side, a, sg in (('l', arm_l, -1), ('r', arm_r, 1)):
        if not a: continue
        q = Quaternion(X, math.radians(sg * a))
        chain = [b for b in R.order if b.endswith(f'_{side}') and not b.startswith(('clavicle', 'thigh', 'calf', 'foot', 'ball'))]
        for fr in frames:
            for b in chain: fr['Q'][b] = q @ fr['Q'][b]
            if elbow_l:                                              # open the elbow a little
                W = R.fk(fr); u = (W[f'lowerarm_{side}'].translation - W[f'upperarm_{side}'].translation).normalized()
                f_ = (W[f'hand_{side}'].translation - W[f'lowerarm_{side}'].translation).normalized()
                ax = f_.cross(u)
                if ax.length > 1e-3:
                    qe = Quaternion(ax.normalized(), min(math.radians(elbow_l), f_.angle(u) * .6))
                    for b in chain:
                        if not b.startswith('upperarm'): fr['Q'][b] = qe @ fr['Q'][b]
    # legs: raise every frame by the same amount, feet stay where they are
    Lg = L_TH + L_CA; tg = []; dz = 1e9
    for fr in frames:
        W = R.fk(fr); t = {}
        for sd in 'lr':
            A = W[f'foot_{sd}'].translation.copy(); H = W[f'thigh_{sd}'].translation
            t[sd] = A; h = math.sqrt(max(0, (ext * Lg) ** 2 - (A.x - H.x) ** 2 - (A.y - H.y) ** 2)); dz = min(dz, h - (H.z - A.z))
        tg.append(t)
    for fr, t in zip(frames, tg):
        W0 = R.fk(fr); fr['P'] = fr['P'] + Vector((0, 0, dz)); W = R.fk(fr)
        for sd in 'lr':
            hip = W[f'thigh_{sd}'].translation; A0 = W[f'foot_{sd}'].translation; K = W[f'calf_{sd}'].translation
            K2, Ac, e_ = two_bone(hip, t[sd], L_TH, L_CA, Vector((1, .12 if sd == 'l' else -.12, 0)))
            for b, a0, b0, a1, b1 in ((f'thigh_{sd}', hip, K, hip, K2), (f'calf_{sd}', K, A0, K2, Ac)):
                fr['Q'][b] = (b0 - a0).rotation_difference(b1 - a1) @ fr['Q'][b]
    print('stand tall: pelvis raised %.3f m' % dz)


def write(name, frames):
    frames[-1] = {'P': frames[0]['P'].copy(), 'Q': {k: v.copy() for k, v in frames[0]['Q'].items()}}
    if name in bpy.data.actions: bpy.data.actions.remove(bpy.data.actions[name])
    act = bpy.data.actions.new(name); act.use_fake_user = True
    R.key(act, frames)
    return act


def ground(name, frames, mode='min'):
    """Shifts the pelvis so the lowest shoe point over the loop is at z=0, re-keys."""
    act = write(name, frames)
    z = lowest_sole(act, len(frames) - 1)
    dz = -z.min()
    for f in frames: f['P'] = f['P'] + Vector((0, 0, dz))
    act = write(name, frames)
    print(name, 'ground shift %.4f' % dz)
    return act


info = {}
hinge = {sd: leg_rest_hinge(sd) for sd in 'lr'}
LEG = L_TH + L_CA
BEN_LEG, BEN_FOOT_Z = .8544, .0878                      # Ben's thigh+calf and ankle height (his A_Hurry was tuned on them)


def ual_clip(name, src_name, feet=None, steady_head=None):
    act = rt.use(src_name); L = act.frame_range[1]; N = int(round(L))
    frames = resample_src(src_name, [i * L / N for i in range(N + 1)])
    lock_root(frames)
    if steady_head:
        for f in frames: f['P'].x = frames[0]['P'].x
        steady(frames, 'head', .5); steady(frames, 'neck_01', .7)
    if feet: move_feet(frames, feet); stand_tall(frames)
    exts = [bag_arm(f) for f in frames]
    print(name, 'arm extension', round(min(exts), 3), round(max(exts), 3))
    ground_feet(name, frames)
    info[name] = dict(src=f'UAL1 {src_name}', frames=N)


def hermite(p0, p1, m0, m1, s):
    h00 = 2 * s ** 3 - 3 * s ** 2 + 1; h10 = s ** 3 - 2 * s ** 2 + s; h01 = -2 * s ** 3 + 3 * s ** 2; h11 = s ** 3 - s ** 2
    return h00 * p0 + h10 * m0 + h01 * p1 + h11 * m1


BALL_Z = head('ball_l').z


def gait(name, H, upper_src, phase_src, damp, walk=False, bag_clav=True, probe=False):
    """Foot-locked procedural legs (planted ball slides back at exactly CYCLE per loop) + a damped UAL upper body.
    walk=True: double support (duty > .5), pelvis highest at mid-stance, flatter feet."""
    N = H['N']; CYC = H['CYCLE']; d = H['duty']
    srcact = rt.use(upper_src); SL = srcact.frame_range[1]
    phi0 = phase_src - (d / 2 if not walk else d / 2)
    up = resample_src(upper_src, [((i / N + phi0) % 1.0) * SL for i in range(N + 1)])
    lock_root(up)
    for b, k in damp: steady(up, b, k)
    lean_q = Quaternion(Y, math.radians(-H['lean']))
    x_land = H['land'] * LEG / BEN_LEG if not walk else H['land']
    x_off = x_land - CYC * d

    HEEL = H.get('heel', 0)                       # optional heel strike (deg, toe up at landing), only Dot's walk sets it
    HB = None
    if HEEL:
        sh_ = np.array([v.co[:] for v in shoe_objs[0].data.vertices]); s_ = sh_[(sh_[:, 1] > 0) & (sh_[:, 2] < .006)]
        HB = np.array([head('ball_l').x - s_[:, 0].min() - .008, head('ball_l').z])      # ball relative to the heel contact

    def foot_target(phi):
        '''Ball target; a negative (toe-up) pitch pivots about the heel, whose contact point follows the planted path.'''
        x, z, pitch, st = foot_target0(phi)
        if not HEEL: return x, z, pitch, st
        phi %= 1.0
        s = phi / .12 if phi < .12 else ((phi - d) / (1 - d) - 1 if phi > d else 1.0)
        if 0 <= s < 1: hp = -HEEL * (1 - s) ** 1.5
        elif s < 0: hp = -HEEL * float(np.interp(s, [-.42, -.10, 0], [0, 1, 1]))
        else: hp = 0.0
        if hp:
            t = math.radians(-hp); x += HB[0] * math.cos(t) - HB[1] * math.sin(t) - HB[0]; z += HB[0] * math.sin(t) + HB[1] * math.cos(t) - HB[1]
        return x, z, pitch + hp, st

    def foot_target0(phi):
        phi %= 1.0
        if phi < d:
            s = phi / d
            x = x_land - CYC * phi
            t0 = H.get('toeoff_t0', .45 if not walk else .6)
            pitch = 0.0 if s < t0 else H['toeoff'] * ((s - t0) / (1 - t0)) ** H.get('toeoff_pow', 1.5)
            return x, BALL_Z, pitch, True
        s = (phi - d) / (1 - d)
        m = -CYC * (1 - d)
        x = hermite(x_off, x_land, m * .3, m * .45, s)
        z = BALL_Z + H['lift'] * math.sin(math.pi * s) ** .9 * (1 - .35 * s)
        pitch = float(np.interp(s, [0, .2, .6, .88, 1], [H['toeoff'], H['toeoff'] * .93, H['toeoff'] * .2, 0, 0]))
        return x, z, pitch, False

    pz0 = H.get('pelvis_z') if walk else BEN_FOOT_Z + (H['pelvis_z'] - BEN_FOOT_Z) * LEG / BEN_LEG
    if walk: pz0 = rest['pelvis'].translation.z - H.get('pelvis_drop', .03)
    lift_fix = {}
    def build(pz0):
        frames = []; max_ext = 0
        for i in range(N + 1):
            phi = i / N
            fr = {'P': up[i]['P'].copy(), 'Q': {k: v.copy() for k, v in up[i]['Q'].items()}}
            sign = H.get('bob_sign', 1 if walk else -1)
            fr['P'] = Vector((rest['pelvis'].translation.x, rest['pelvis'].translation.y,
                              pz0 + sign * H['bob'] * math.cos(4 * math.pi * (phi - d / 2))))
            for b in ('spine_01', 'spine_02', 'spine_03', 'neck_01', 'head', 'clavicle_l', 'clavicle_r', 'upperarm_l', 'lowerarm_l', 'hand_l'):
                fr['Q'][b] = lean_q @ fr['Q'][b]
            for fn in FINGERS + ['thumb']:
                for j in (1, 2, 3): fr['Q'][f'{fn}_0{j}_l'] = lean_q @ fr['Q'][f'{fn}_0{j}_l']
            fr['Q']['head'] = Quaternion(Y, math.radians(H['head_tilt'])) @ fr['Q']['head']
            if 'hips' in H: H['hips'](fr, phi)      # own side sway and roll of the pelvis; the legs are solved after it
            Wm = R.fk(fr)
            for side, off in (('l', 0.0), ('r', .5)):
                hip = Wm[f'thigh_{side}'].translation
                bx, bz, pitch, stance = foot_target(phi - off)
                sy = H['foot_y'] * (1 if side == 'l' else -1)
                B = Vector((rest['pelvis'].translation.x + bx, sy, bz + lift_fix.get((i, side), 0.0)))
                qf = Quaternion(Y, math.radians(pitch)) @ restq[f'foot_{side}']
                A = B - qf @ Vector((0, L_FT, 0))
                K, Ac, ext = two_bone(hip, A, L_TH, L_CA, Vector((1, 0, 0)))
                max_ext = max(max_ext, (A - hip).length / (L_TH + L_CA))
                set_chain(fr, f'thigh_{side}', f'calf_{side}', hip, K, Ac, *hinge[side])
                fr['Q'][f'foot_{side}'] = qf
                follow = qf @ R.rel[f'ball_{side}'].to_quaternion()
                if stance: fr['Q'][f'ball_{side}'] = restq[f'ball_{side}'].copy() if pitch > 0 else follow
                else:
                    t = min(1.0, max(0.0, (bz - BALL_Z - .01) / .15)); t = t * t * (3 - 2 * t)
                    r0 = restq[f'ball_{side}']; fr['Q'][f'ball_{side}'] = r0.slerp(follow if follow.dot(r0) >= 0 else -follow, t)
            frames.append(fr)
        return frames, max_ext
    for attempt in range(12):
        frames, max_ext = build(pz0)
        if max_ext <= H.get('max_reach', .993): break
        print(f'  {name}: leg reach {max_ext:.3f} at pelvis z {pz0:.3f}, lowering 1 cm')
        pz0 -= .01
        if probe and attempt >= 2: return False
    if probe: return True
    # shoe soles must not dip under the floor (skinning at the ball joint during toe-off; shoe shapes differ): lift the
    # ball target of that foot by the measured penetration (z only, so the planted slide speed is unchanged)
    for it in range(3):
        act = write(name, frames); zl, zr = boot_lows(act, N)
        worst = min(zl.min(), zr.min())
        if worst > -.0015: break
        for i in range(N):
            for side, z in (('l', zl[i]), ('r', zr[i])):
                if z < -.0005: lift_fix[(i, side)] = lift_fix.get((i, side), 0.0) - z
        lift_fix.update({(N, sd): lift_fix.get((0, sd), 0.0) for sd in 'lr'})
        frames, max_ext = build(pz0)
        print(f'  {name}: sole fix pass {it}, was {worst * 1000:.1f} mm, lifted {len(lift_fix)} foot-frames')
    print(name, 'leg extension max', round(max_ext, 3), 'pelvis z', round(pz0, 3), 'land', round(x_land, 3))
    exts = [H['arms'](f, i / N) for i, f in enumerate(frames)] if H.get('arms') else [bag_arm(f, clav_from_spine=bag_clav) for f in frames]
    print(name, 'arm extension', round(min(exts), 3), round(max(exts), 3))
    write(name, frames)
    info[name] = dict(src=f'procedural legs (foot-locked) + UAL1 {upper_src} upper body', frames=N,
                      design=dict({k: v for k, v in H.items() if k not in ('arms', 'hips')}, pelvis_z=round(pz0, 4), land=round(x_land, 4)))


JOG_DAMP = (('pelvis', .4), ('spine_01', .35), ('spine_02', .35), ('spine_03', .35), ('neck_01', .4), ('head', .2),
            ('clavicle_l', .25), ('upperarm_l', .5), ('lowerarm_l', .7))
WALK_DAMP = (('pelvis', .6), ('spine_01', .6), ('spine_02', .6), ('spine_03', .6), ('neck_01', .5), ('head', .3),
             ('clavicle_l', .6), ('upperarm_l', .85), ('lowerarm_l', .9))


def lock_feet(frames):
    """Retargeted clips: different leg proportions make the planted feet drift. Pin each ankle's x/y to its loop
    average (z and foot rotation from the clip, so heel/toe lifts survive) with leg IK."""
    tg = {}
    for sd in 'lr':
        ps = [R.fk(f)[f'foot_{sd}'].translation for f in frames]
        tg[sd] = Vector((np.mean([p.x for p in ps]), np.mean([p.y for p in ps]), 0))
    worst = 0
    for fr in frames:
        Wm = R.fk(fr)
        for side in 'lr':
            hip = Wm[f'thigh_{side}'].translation; K = Wm[f'calf_{side}'].translation; A0 = Wm[f'foot_{side}'].translation
            A = Vector((tg[side].x, tg[side].y, A0.z))
            K2, Ac, ext = two_bone(hip, A, L_TH, L_CA, K - (hip + A0) / 2); worst = max(worst, ext)
            for b, a0, b0, a1, b1 in ((f'thigh_{side}', hip, K, hip, K2), (f'calf_{side}', K, A0, K2, Ac)):
                fr['Q'][b] = (b0 - a0).rotation_difference(b1 - a1) @ fr['Q'][b]
            fr['Q'][f'foot_{side}'] = fr['Q'][f'foot_{side}']      # world rotation kept
    print('feet locked, worst extension %.3f' % worst)


def p1_clip(name, src_act, bag_off, left_fingers=0.0):
    """Phase 1 clip retargeted to this rig (world-rotation transfer), root locked, caddy arm re-solved (upright caddy),
    feet grounded."""
    p1 = RG.import_p1() if 'P1_Armature' not in bpy.data.objects else bpy.data.objects['P1_Armature']
    r1 = RG.Retarget(R, p1, name_map=RG.P1_NAME_MAP, pitch={'neck_01': -4.0, 'head': -6.0})
    act = r1.use('P1_' + src_act); L = act.frame_range[1]; N = int(round(L))
    frames = [r1.sample(t) for t in range(N + 1)]
    lock_root(frames)
    # rag hand: relaxed curl so the cloth sits under the fingers
    if left_fingers:
        for fr in frames:
            Qh = fr['Q']['hand_l']
            for f in FINGERS:
                for j in (1, 2, 3):
                    b = f'{f}_0{j}_l'; p = R.parent[b]
                    base = fr['Q'][p] @ R.rel[b].to_quaternion()
                    kw = (Qh @ restq['hand_l'].inverted()) @ ((head('pinky_01_l') - head('index_01_l')).normalized())
                    fr['Q'][b] = Quaternion(kw, math.radians(-left_fingers * (1.0 if j > 1 else .6))) @ base
    lock_feet(frames)
    stand_tall(frames, ext=.99, lean=0, arm_l=0, trunk=False)
    exts = [bag_arm(f, off=Vector(bag_off) * ARM_K if bag_off else None) for f in frames]
    print(name, 'caddy arm extension', round(min(exts), 3), round(max(exts), 3))
    ground_feet(name, frames)
    info[name] = dict(src=f'Phase 1 {src_act} (retargeted)', frames=N)
    return p1


def walk_that_fits(name, design, n0, phase):
    """Longest stride (in frames) the legs reach with at most 1 cm of pelvis drop, so nobody walks in a crouch."""
    nmin = min(n0, max(14, round(20 * LEG / BEN_LEG * .92)))
    n = next((n for n in range(n0, nmin, -1) if gait(name, design(n), 'Walk_Loop', phase, WALK_DAMP, walk=True, probe=True)), nmin)
    print(name, 'stride frames', n); gait(name, design(n), 'Walk_Loop', phase, WALK_DAMP, walk=True)


p1 = None
if G.get('clips') == 'clerk':
    import anim_clerk; anim_clerk.make(globals())
elif G.get('clips') in ('handy', 'runner'):
    import anim_crew, anim_clerk; anim_clerk.make(globals(), getattr(anim_crew, G['clips']))
elif G.get('vip'):
    import anim_vip, anim_clerk; anim_clerk.make(globals(), anim_vip.make(NAME))
elif NAME != 'Dot':
    ual_clip('A_Idle', 'Idle_Loop', feet=IDLE_FEET)
    if not G.get('no_walk'): ual_clip('A_Walk', 'Walk_Loop', steady_head=True)
    gait('A_Hurry', HURRY, 'Jog_Fwd_Loop', 3.0 / 28.0, JOG_DAMP)
    # What the game plays: guests cross the lot at 2.04 m/s arriving and 2.65 m/s leaving, so a brisk foot-locked walk
    # designed for 2.3 m/s fits both (0.89x to 1.15x). Same method as Dot's walk.
    # Shorter legs take shorter, quicker steps instead of crouching to reach.
    def brisk(n):
        k = n / 20
        return dict(N=n, CYCLE=2.3 * n / 30, duty=.53, land=.44 * k, foot_y=.09, bob=.018, lift=.09, lean=4.0, toeoff=54, toeoff_t0=.45,
                    toeoff_pow=1.35, max_reach=.997, head_tilt=1.5, pelvis_drop=.022, bob_sign=1, heel=17)
    walk_that_fits('A_Brisk', brisk, 20, .34)
else:
    W = G['walk']
    walk_that_fits('A_Walk', lambda n: dict(W, N=n, CYCLE=2.1 * n / 30, land=W['land'] * n / W['N']), W['N'], G.get('walk_phase', 0.0))
    p1 = p1_clip('A_IdleStaff', 'A_IdleStaff', None, left_fingers=0)
    p1_clip('A_Clean', 'A_Clean', G.get('clean_bag_off'), left_fingers=G.get('rag_curl', 25))

# ------------------------------------------------------------------ recorded movement replaces the calculated clips
from cap_cast import CAST
if NAME in CAST:
    import anim_cap; NO_BAG = bool(G.get('no_bag')); anim_cap.make(globals(), NAME)

# ------------------------------------------------------------------ clean up
src.animation_data.action = None
for o in made: bpy.data.objects.remove(o, do_unlink=True)
if p1: bpy.data.objects.remove(p1, do_unlink=True)
for a in list(bpy.data.actions):
    if not a.name.startswith('A_'): bpy.data.actions.remove(a)
arm.animation_data.action = None
for pb in arm.pose.bones: pb.rotation_quaternion = (1, 0, 0, 0); pb.location = (0, 0, 0)
info['grip_local'] = list(GRIP_LOCAL); info['QH'] = list(QH)
json.dump(info, open(f'{W_DIR}/anim_info.json', 'w'), indent=1)
bpy.context.scene.render.fps = 30
bpy.ops.wm.save_as_mainfile(filepath=f'{W_DIR}/anim.blend')
