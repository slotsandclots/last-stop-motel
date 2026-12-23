"""Retarget + pose tools (Phase 2, any MPFB game_engine character, facing +X; from scripts/mpfb_ingame/rig.py). Import from bpy scripts.
Pose representation per frame: {'P': pelvis world location, 'Q': {bone: world rotation quaternion}}.
Bone positions come from FK of the rest offsets (only the pelvis translates), rotations are world-space,
so a bone's world rotation can be edited without changing its children's world rotations."""
import bpy, math
from mathutils import Matrix, Vector, Quaternion

UAL1 = '/home/claude/mpfbx/ual/UniversalAnimationLibrary/Universal Animation Library[Standard]/Unreal-Godot/UAL1_Standard.glb'
UAL2 = '/home/claude/mpfbx/ual/UniversalAnimationLibrary2/Universal Animation Library 2[Standard]/Unreal-Godot/UAL2_Standard.glb'
FPS = 30
NAME_MAP = {'Root': 'root', 'head': 'Head'}
TRUNK = ('Root', 'pelvis', 'spine_01', 'spine_02', 'spine_03', 'neck_01', 'head', 'clavicle_l', 'clavicle_r')
# MPFB rest neck leans forward; UAL's forward tilt doubles up -> pitch back (about the character's left axis = +Y)
PITCH = {'spine_03': -3.0, 'neck_01': -9.0, 'head': -13.0,
         # UAL flat feet come out ~4 deg toes-down on MPFB's feet (heel 1.5-2 cm up); level them
         'foot_l': -4.0, 'foot_r': -4.0, 'ball_l': -4.0, 'ball_r': -4.0}
R90 = Matrix.Rotation(math.radians(90), 4, 'Z')


class Rig:
    def __init__(self, arm):
        self.arm = arm
        self.order = []
        def walk(b):
            self.order.append(b.name)
            for c in b.children: walk(c)
        for b in arm.data.bones:
            if b.parent is None: walk(b)
        self.parent = {b.name: (b.parent.name if b.parent else None) for b in arm.data.bones}
        self.rest = {b.name: b.matrix_local.copy() for b in arm.data.bones}
        self.restq = {n: m.to_quaternion() for n, m in self.rest.items()}
        self.rel = {n: (self.rest[p].inverted() @ self.rest[n]) if p else None for n, p in self.parent.items()}

    def fk(self, fr):
        W = {}
        for n in self.order:
            p = self.parent[n]
            if n == 'pelvis': pos = fr['P']
            elif p is None: pos = self.rest[n].translation
            else: pos = (W[p] @ self.rel[n]).translation
            W[n] = Matrix.Translation(pos) @ fr['Q'][n].to_matrix().to_4x4()
        return W

    def rest_frame(self):
        return {'P': self.rest['pelvis'].translation.copy(), 'Q': {n: q.copy() for n, q in self.restq.items()}}

    def key(self, action, frames):
        """Writes frames (list of pose dicts) as keys 0..len-1 into action (local basis, quaternion; pelvis + loc)."""
        arm = self.arm
        arm.animation_data_create(); arm.animation_data.action = action
        try: arm.animation_data.action_slot = action.slots[0]
        except Exception: pass
        for pb in arm.pose.bones: pb.rotation_mode = 'QUATERNION'
        for i, fr in enumerate(frames):
            W = self.fk(fr)
            for n in self.order:
                p = self.parent[n]
                base = (W[p] @ self.rel[n]) if p else self.rest[n]
                basis = base.inverted() @ W[n]
                pb = arm.pose.bones[n]
                q = basis.to_quaternion()
                pb.rotation_quaternion = q
                pb.location = basis.translation if n in ('pelvis',) else Vector((0, 0, 0))
                pb.keyframe_insert('rotation_quaternion', frame=i)
                if n == 'pelvis': pb.keyframe_insert('location', frame=i)
        # quaternion sign continuity per bone (avoid flips on interpolation)
        for fc_group in {}:
            pass
        fix_quat_continuity(action)


def fix_quat_continuity(action):
    curves = {}
    for fc in iter_fcurves(action):
        if fc.data_path.endswith('rotation_quaternion'):
            curves.setdefault(fc.data_path, [None] * 4)[fc.array_index] = fc
    for dp, fcs in curves.items():
        if None in fcs: continue
        n = len(fcs[0].keyframe_points)
        prev = None
        for k in range(n):
            q = [fcs[c].keyframe_points[k].co[1] for c in range(4)]
            if prev is not None and sum(a * b for a, b in zip(q, prev)) < 0:
                q = [-x for x in q]
                for c in range(4): fcs[c].keyframe_points[k].co[1] = q[c]
            prev = q
        for f in fcs: f.update()


def iter_fcurves(action):
    try:
        for layer in action.layers:
            for strip in layer.strips:
                for cb in strip.channelbags:
                    for fc in cb.fcurves: yield fc
    except AttributeError:
        for fc in action.fcurves: yield fc


def import_ual():
    """Imports UAL1 + UAL2 (one source armature, rotated to face +X). Returns (src armature, created objects)."""
    sc = bpy.context.scene; sc.render.fps = FPS; sc.render.fps_base = 1
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=UAL1)
    new1 = [o for o in bpy.data.objects if o not in before]
    before2 = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=UAL2)
    new2 = [o for o in bpy.data.objects if o not in before2]
    for o in new1 + new2:
        if o.type == 'MESH': o.hide_render = True; o.hide_viewport = True
    src = [o for o in new1 if o.type == 'ARMATURE'][0]
    src.matrix_world = R90 @ src.matrix_world
    for o in new2:
        if o.type == 'ARMATURE': o.hide_viewport = True
    return src, new1 + new2


P1_NAME_MAP = {'Root': 'root', 'neck_01': 'neck'}


def import_p1():
    """Appends the Phase 1 anim armature (charkit, 24 bones, faces +X) with its actions as 'P1_Armature'."""
    with bpy.data.libraries.load('/home/claude/art/phase1/anims/anims.blend', link=False) as (src, dst):
        dst.objects = ['Armature']; dst.actions = list(src.actions)
    o = dst.objects[0]; o.name = 'P1_Armature'; o.data.name = 'P1_Armature'
    bpy.context.scene.collection.objects.link(o)
    for a in dst.actions: a.name = 'P1_' + a.name
    return o


class Retarget:
    def __init__(self, rig, src, name_map=None, pitch=None):
        self.rig, self.src = rig, src
        self.name_map = NAME_MAP if name_map is None else name_map
        self.pitch = PITCH if pitch is None else pitch
        tgt = rig.arm
        self.pairs = {n: self.name_map.get(n, n) for n in rig.order if self.name_map.get(n, n) in src.data.bones}
        Ws = src.matrix_world
        self.src_rest = {b.name: Ws @ b.matrix_local for b in src.data.bones}
        self.swing = {}
        for tn, sn in self.pairs.items():
            ds = (self.src_rest[sn].to_3x3() @ Vector((0, 1, 0))).normalized()
            dt = (rig.rest[tn].to_3x3() @ Vector((0, 1, 0))).normalized()
            self.swing[tn] = Quaternion() if tn in TRUNK else ds.rotation_difference(dt)
        sl = (self.src_rest['thigh_l'].translation - self.src_rest['foot_l'].translation).length
        tl = (rig.rest['thigh_l'].translation - rig.rest['foot_l'].translation).length
        self.k = tl / sl
        print('retarget: mapped', len(self.pairs), 'of', len(rig.order), 'leg ratio', round(self.k, 3))

    def use(self, action_name):
        act = bpy.data.actions[action_name]
        self.src.animation_data_create(); self.src.animation_data.action = act
        try: self.src.animation_data.action_slot = act.slots[0]
        except Exception: pass
        return act

    def sample(self, t):
        """Target pose at source time t (frames, float)."""
        sc = bpy.context.scene
        sc.frame_set(int(math.floor(t)), subframe=t - math.floor(t))
        Ws = self.src.matrix_world
        sp = {b.name: Ws @ b.matrix for b in self.src.pose.bones}
        rig = self.rig
        Q = {}
        P = rig.rest['pelvis'].translation.copy()
        for tn in rig.order:
            sn = self.pairs.get(tn)
            if sn is None:
                p = rig.parent[tn]
                Q[tn] = (Q[p] @ rig.rel[tn].to_quaternion()) if p else rig.restq[tn]
                continue
            Rs = sp[sn].to_quaternion(); Rs0 = self.src_rest[sn].to_quaternion()
            Rt = Rs @ Rs0.inverted() @ self.swing[tn].inverted() @ rig.restq[tn]
            if tn in self.pitch: Rt = Quaternion((0, 1, 0), math.radians(self.pitch[tn])) @ Rt
            Q[tn] = Rt
            if tn == 'pelvis':
                P = rig.rest['pelvis'].translation + (sp[sn].translation - self.src_rest[sn].translation) * self.k
        return {'P': P, 'Q': Q}


def qavg(qs):
    """Approximate average of nearby quaternions."""
    ref = qs[0]; acc = [0.0] * 4
    for q in qs:
        s = 1 if q.dot(ref) >= 0 else -1
        for i in range(4): acc[i] += s * q[i]
    return Quaternion(acc).normalized()
