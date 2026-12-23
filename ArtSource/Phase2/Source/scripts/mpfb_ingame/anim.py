"""Step 2: Ben's in-game clips on the MPFB game_engine rig (facing +X, 30 fps, in place, loops with last == first).
  A_Idle  : UAL Idle_Loop, right arm holding the tool case (IK, fixed hand orientation, closed fist)
  A_Walk  : UAL Walk_Loop, same bag arm, head steadied
  A_Hurry : guests' gait. Procedural legs (foot-locked: planted balls slide back at exactly CYCLE per loop) with the
            UAL Jog_Fwd_Loop upper body (damped), bag arm, head steadied. Tuned for ~4 m/s.
Usage: python -I anim.py  (reads work/prep.blend, writes work/anim.blend + work/anim_info.json)"""
import bpy, sys, math, json
import numpy as np
from mathutils import Matrix, Vector, Quaternion
sys.path.insert(0, '/home/claude/art/scripts/mpfb_ingame')
import rig as RG

W_DIR = '/home/claude/art/mpfb_ingame/work'
bpy.ops.wm.open_mainfile(filepath=f'{W_DIR}/prep.blend')
arm = bpy.data.objects['Armature']
R = RG.Rig(arm)
src, made = RG.import_ual()
rt = RG.Retarget(R, src)
X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))

# ------------------------------------------------------------------ hurry design (all tunable)
HURRY = dict(N=22, CYCLE=2.94, duty=.26, land=.30, foot_y=.105, bob=.02, pelvis_z=.893, lift=.20, lean=12.0, toeoff=62, head_tilt=6.0)
IDLE_FEET = {'l': (.04, .125), 'r': (-.12, -.125)}   # ankle xy targets for the idle stance
BAG = dict(off=Vector((0.0, -.165, -.535)))      # grip point relative to the right shoulder joint (world)
GRIP = dict(curl01=-78, curl02=-95, curl03=-55, thumb01=-60, thumb02=20, thumb03=0)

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
                ax, ang = kw, GRIP[f'curl0{j}']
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


def bag_arm(fr, clav_from_spine=False, off=None):
    off = off if off is not None else BAG['off']
    if clav_from_spine:
        fr['Q']['clavicle_r'] = fr['Q']['spine_03'] @ R.rel['clavicle_r'].to_quaternion()
    Wm = R.fk(fr)
    Sp = Wm['upperarm_r'].translation
    G = Sp + off
    Wp = G - QH @ GRIP_LOCAL
    E, Wc, ext = two_bone(Sp, Wp, L_UA, L_FA, Vector((-1, -.35, 0)))
    set_chain(fr, 'upperarm_r', 'lowerarm_r', Sp, E, Wc, N_ARM, N_ARM)
    fr['Q']['hand_r'] = QH
    fist(fr)
    return ext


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


shoe_objs = [o for o in bpy.data.objects if o.name in ('Ben_shoes',)]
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
    o = bpy.data.objects['Ben_shoes']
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
# ------------------------------------------------------------------ A_Idle
src_act = rt.use('Idle_Loop'); L = src_act.frame_range[1]; N = int(round(L))
frames = resample_src('Idle_Loop', [i * L / N for i in range(N + 1)])
lock_root(frames)
move_feet(frames, IDLE_FEET)     # UAL idle stands wide and staggered (40 cm wide, 41 cm front-back): narrow it
exts = [bag_arm(f) for f in frames]
print('idle arm extension', round(min(exts), 3), round(max(exts), 3))
hinge = {sd: leg_rest_hinge(sd) for sd in 'lr'}
ground_feet('A_Idle', frames)
info['A_Idle'] = dict(src='UAL1 Idle_Loop', frames=N)

# ------------------------------------------------------------------ A_Walk
src_act = rt.use('Walk_Loop'); L = src_act.frame_range[1]; N = int(round(L))
frames = resample_src('Walk_Loop', [i * L / N for i in range(N + 1)])
lock_root(frames)
for f in frames: f['P'].x = frames[0]['P'].x            # no pelvis X drift (UAL loop is already in place)
steady(frames, 'head', .5); steady(frames, 'neck_01', .7)
exts = [bag_arm(f) for f in frames]
print('walk arm extension', round(min(exts), 3), round(max(exts), 3))
hinge = {sd: leg_rest_hinge(sd) for sd in 'lr'}
ground_feet('A_Walk', frames)
info['A_Walk'] = dict(src='UAL1 Walk_Loop', frames=N)

# ------------------------------------------------------------------ A_Hurry (procedural legs + jog upper body)
H = HURRY; N = H['N']; CYC = H['CYCLE']; d = H['duty']
jog = rt.use('Jog_Fwd_Loop'); JL = jog.frame_range[1]
# jog left mid-stance ~ frame 3 of 28 -> align with our left mid-stance (phase d/2)
phi0 = 3.0 / 28.0 - d / 2
up = resample_src('Jog_Fwd_Loop', [((i / N + phi0) % 1.0) * JL for i in range(N + 1)])
lock_root(up)
# damp the jog upper body toward its mean (brisk hurry, not a sprint)
for b, k in (('pelvis', .4), ('spine_01', .35), ('spine_02', .35), ('spine_03', .35), ('neck_01', .4), ('head', .2),
             ('clavicle_l', .25), ('upperarm_l', .5), ('lowerarm_l', .7)):
    steady(up, b, k)
# lean: the jog mean lean is kept, minus a little (degrees about the left axis, + = upright)
lean_q = Quaternion(Y, math.radians(-H['lean']))


def hermite(p0, p1, m0, m1, s):
    h00 = 2 * s ** 3 - 3 * s ** 2 + 1; h10 = s ** 3 - 2 * s ** 2 + s; h01 = -2 * s ** 3 + 3 * s ** 2; h11 = s ** 3 - s ** 2
    return h00 * p0 + h10 * m0 + h01 * p1 + h11 * m1


Lc = CYC * d
x_land = H['land']; x_off = x_land - Lc
BALL_Z = head('ball_l').z
def foot_target(phi):
    """(ball x, ball z, pitch deg, stance) at phase phi of this foot (0 = touchdown). x relative to hip x."""
    phi %= 1.0
    if phi < d:
        s = phi / d
        x = x_land - CYC * phi
        pitch = 0.0 if s < .45 else H['toeoff'] * ((s - .45) / .55) ** 1.5
        return x, BALL_Z, pitch, True
    s = (phi - d) / (1 - d)
    m = -CYC * (1 - d)
    x = hermite(x_off, x_land, m * .3, m * .45, s)
    z = BALL_Z + H['lift'] * math.sin(math.pi * s) ** .9 * (1 - .35 * s)
    pitch = float(np.interp(s, [0, .2, .6, .88, 1], [H['toeoff'], 58, 12, 0, 0]))
    return x, z, pitch, False


frames = []
max_ext = 0
hinge = {s: leg_rest_hinge(s) for s in 'lr'}
for i in range(N + 1):
    phi = i / N
    fr = up[i]
    # pelvis: in place, bob twice per loop, lowest at each mid-stance
    fr['P'] = Vector((rest['pelvis'].translation.x, rest['pelvis'].translation.y + up[i]['P'].y * 0,
                      H['pelvis_z'] - H['bob'] * math.cos(4 * math.pi * (phi - d / 2))))
    for b in ('pelvis',):
        fr['Q'][b] = lean_q.inverted() @ fr['Q'][b] if False else fr['Q'][b]
    fr['Q']['spine_01'] = lean_q @ fr['Q']['spine_01']
    for b in ('spine_02', 'spine_03', 'neck_01', 'head', 'clavicle_l', 'clavicle_r', 'upperarm_l', 'lowerarm_l', 'hand_l'):
        fr['Q'][b] = lean_q @ fr['Q'][b]
    for fn in FINGERS + ['thumb']:
        for j in (1, 2, 3): fr['Q'][f'{fn}_0{j}_l'] = lean_q @ fr['Q'][f'{fn}_0{j}_l']
    fr['Q']['head'] = Quaternion(Y, math.radians(H['head_tilt'])) @ fr['Q']['head']   # face level (jog head looks up after the lean fix)
    Wm = R.fk(fr)
    for side, off in (('l', 0.0), ('r', .5)):
        hip = Wm[f'thigh_{side}'].translation
        bx, bz, pitch, stance = foot_target(phi - off)
        sy = H['foot_y'] * (1 if side == 'l' else -1)
        B = Vector((rest['pelvis'].translation.x + bx, sy, bz))
        qf = Quaternion(Y, math.radians(pitch)) @ restq[f'foot_{side}']
        A = B - qf @ Vector((0, L_FT, 0))
        K, Ac, ext = two_bone(hip, A, L_TH, L_CA, Vector((1, 0, 0)))
        max_ext = max(max_ext, ext)
        if ext > .99: print('  reach', i, side, round(ext, 3), 'phase', round((phi - off) % 1, 3), 'ball', round(bx, 3), round(bz, 3), 'pitch', round(pitch, 1), 'hip', tuple(round(v, 3) for v in hip))
        set_chain(fr, f'thigh_{side}', f'calf_{side}', hip, K, Ac, *hinge[side])
        fr['Q'][f'foot_{side}'] = qf
        follow = qf @ R.rel[f'ball_{side}'].to_quaternion()
        if stance: fr['Q'][f'ball_{side}'] = restq[f'ball_{side}'].copy() if pitch > 0 else follow
        else:       # toes stay level near the floor, then follow the foot once the ball is clear
            t = min(1.0, max(0.0, (bz - BALL_Z - .01) / .15)); t = t * t * (3 - 2 * t)
            r0 = restq[f'ball_{side}']; fr['Q'][f'ball_{side}'] = r0.slerp(follow if follow.dot(r0) >= 0 else -follow, t)
    frames.append(fr)
print('hurry leg extension max', round(max_ext, 3))
exts = [bag_arm(f, clav_from_spine=True) for f in frames]
print('hurry arm extension', round(min(exts), 3), round(max(exts), 3))
write('A_Hurry', frames)
info['A_Hurry'] = dict(src='procedural legs (foot-locked) + UAL1 Jog_Fwd_Loop upper body', frames=N, design=H)

# ------------------------------------------------------------------ clean up
src.animation_data.action = None
for o in made: bpy.data.objects.remove(o, do_unlink=True)
for a in list(bpy.data.actions):
    if not a.name.startswith('A_'): bpy.data.actions.remove(a)
arm.animation_data.action = None
for pb in arm.pose.bones: pb.rotation_quaternion = (1, 0, 0, 0); pb.location = (0, 0, 0)
info['grip_local'] = list(GRIP_LOCAL); info['QH'] = list(QH)
json.dump(info, open(f'{W_DIR}/anim_info.json', 'w'), indent=1)
bpy.context.scene.render.fps = 30
bpy.ops.wm.save_as_mainfile(filepath=f'{W_DIR}/anim.blend')
