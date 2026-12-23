"""Step "face" (any Phase 2 character), after export's inputs are ready: adds teeth and moving-face shape keys to
work/char.blend, so the game can blink, talk and smile (morph targets, driven by GuestFace in the game).

MPFB's own expression targets (CC0, MakeHuman) move its base mesh. The finished character has lost most of that mesh
(parts under clothes, decimated hands) and gained hand-made ones (moustaches, beards), so the same person is built again
without clothes, every target is read as an offset field on that base mesh, and each vertex of the finished head takes
the offset of the skin it sits on. Usage: python -I face.py <Name>"""
import bpy, sys, os, math, json, addon_utils
import numpy as np
from mathutils import Matrix, Vector
from mathutils.kdtree import KDTree
from mathutils.bvhtree import BVHTree
from mathutils.interpolate import poly_3d_calc
sys.path.insert(0, '/home/claude/art/scripts/phase2')
import p2ctx as X
addon_utils.enable('bl_ext.user_default.mpfb', default_set=True)
from bl_ext.user_default.mpfb.services import HumanService, TargetService, LocationService
NAME = sys.argv[-1]; C = X.char(NAME); W_DIR = X.work_dir(NAME)
UNITS = os.path.join(LocationService.get_mpfb_data('targets'), 'expression', 'units')
both = lambda a, w=1.: {a.replace('*', 'left'): w, a.replace('*', 'right'): w}
# what the game drives -> MakeHuman face units
MORPHS = {
    'Blink': both('eye-*-closure'),
    'Jaw': {'mouth-open': .62},
    'Wide': {'mouth-retraction': .8, 'mouth-open': .10},
    'Round': {'mouth-pursing': .85, 'mouth-open': .12},
    'Smile': {'mouth-corner-puller': 1., **both('eye-*-slit', .25)},
    'Frown': {'mouth-depression': 1.},
    'BrowUp': {**both('eyebrows-*-up', .6), **both('eyebrows-*-inner-up', .7)},
    'BrowDown': both('eyebrows-*-down'),
}
LOOK = {'LookL': ('z', 14), 'LookR': ('z', -14), 'LookU': ('y', -9), 'LookD': ('y', 11)}      # degrees at weight 1
MOVES = ('body', 'eyebrows', 'eyelashes', 'brows', 'moustache', 'beard', 'beardUnder', 'smile', 'mouthIn')   # hair, hats and glasses stay with the skull


def base_offsets():
    """The person's bare base mesh (facing +X) and {morph: offsets}, both as arrays in base-mesh vertex order."""
    hi = HumanService._create_default_human_info_dict(); hi['name'] = 'FaceRef'; hi['phenotype'].update(C['phenotype'])
    hi['targets'] = [dict(target=k, value=v) for k, v in C['targets'].items()]; hi['rig'] = 'game_engine'
    st = HumanService.get_default_deserialization_settings(); st['subdiv_levels'] = 0
    ref = HumanService.deserialize_from_dict(hi, st); arm = ref.parent
    TargetService.bake_targets(ref)
    R = np.array(Matrix.Rotation(math.radians(90), 3, 'Z'))
    P = np.array([v.co[:] for v in ref.data.vertices])
    race = C['phenotype'].get('race', {'caucasian': 1.}); tot = sum(race.values()) or 1
    cache = {}
    def unit(u):
        if u not in cache:
            d = np.zeros_like(P)
            for r, w in race.items():
                if w <= 0: continue
                k = TargetService.load_target(ref, f'{UNITS}/{r}/{u}.target.gz', weight=0., name=f'{r}_{u}'[:60])
                d += (np.array([q.co[:] for q in k.data]) - P) * w / tot
            cache[u] = d @ R.T
        return cache[u]
    M = {m: sum(unit(u) * w for u, w in us.items()) for m, us in MORPHS.items()}
    faces = [list(p.vertices) for p in ref.data.polygons]
    groups = {g.name: g.index for g in ref.vertex_groups}
    gi = groups['body']; skin = np.array([any(e.group == gi and e.weight > 0 for e in v.groups) for v in ref.data.vertices])
    part = lambda g: np.array([any(e.group == groups[g] and e.weight > 0 for e in v.groups) for v in ref.data.vertices])
    mouth = {g: part(f'helper-{g}') for g in ('upper-teeth', 'lower-teeth', 'tongue')}
    for o in (ref, arm): bpy.data.objects.remove(o)
    return P @ R.T, faces, skin, M, mouth


def carry(P, B, faces, skin, M, body):
    """Offsets for the points P: an exact base vertex where there is one, otherwise the nearest skin."""
    kd = KDTree(len(B)); [kd.insert(b, i) for i, b in enumerate(B)]; kd.balance()
    sf = [f for f in faces if skin[f[0]]]; bvh = BVHTree.FromPolygons([Vector(b) for b in B], sf)
    out = {m: np.zeros_like(P) for m in M}; far = 0
    for i, p in enumerate(P):
        _, j, d = kd.find(p)
        if d < 2e-4: ix, w = [j], [1.]
        elif not body and d < .004 and not skin[j]: ix, w = [j], [1.]                        # lashes sit on their own helper vertices
        else:
            q, _, f, d = bvh.find_nearest(Vector(p))
            ix = sf[f]; w = poly_3d_calc([Vector(B[k]) for k in ix], q); far = max(far, d)
        for m, D in M.items(): out[m][i] = np.tensordot(np.asarray(w), D[ix], 1)
    return out, far


def add_keys(o, D):
    if not o.data.shape_keys: o.shape_key_add(name='Basis', from_mix=False)
    co = np.array([v.co[:] for v in o.data.vertices])
    for m, d in D.items():
        k = o.shape_key_add(name=m, from_mix=False); k.value = 0.; k.slider_min = -1.
        k.data.foreach_set('co', (co + d).astype(np.float32).ravel())


def head_only(o):
    """Offsets are only wanted on what the head carries: no clothes."""
    ids = {g.index for g in o.vertex_groups if g.name in ('head', 'neck_01')}
    return np.array([sum(e.weight for e in v.groups if e.group in ids) for v in o.data.vertices])


def teeth(arm, T):
    """Teeth and tongue the base mesh keeps behind the lips (its own helper parts, so the same targets move them)."""
    sys.path.insert(0, '/home/claude/art/scripts/chars'); import palette as PAL
    B, faces, M, mouth = T; atlas = bpy.data.materials['char_atlas']; sel = np.any(list(mouth.values()), 0); ix = np.nonzero(sel)[0]; new = {k: i for i, k in enumerate(ix)}
    F = [[new[k] for k in f] for f in faces if all(sel[k] for k in f)]; P = B[ix]; O = {m: D[ix] for m, D in M.items()}; kind = [not mouth['tongue'][ix[f[0]]] for f in F]
    me = bpy.data.meshes.new(f'{NAME}_teeth'); me.from_pydata([tuple(p) for p in P], [], F); me.materials.append(atlas)
    lay = me.uv_layers.new(name='UVMap').data
    for p in me.polygons:
        u0, v0, u1, v1 = PAL.swatch_uv('teeth' if kind[p.index] else 'scarf_red', .3); p.use_smooth = True
        for k in p.loop_indices: lay[k].uv = ((u0 + u1) / 2, (v0 + v1) / 2)
    o = bpy.data.objects.new(f'{NAME}_teeth', me); bpy.context.scene.collection.objects.link(o); o.parent = arm
    o.vertex_groups.new(name='head').add(list(range(len(P))), 1., 'REPLACE'); add_keys(o, O)
    bpy.ops.object.select_all(action='DESELECT'); bpy.context.view_layer.objects.active = o; o.select_set(True)
    m = o.modifiers.new('Armature', 'ARMATURE'); m.object = arm; return o


bpy.ops.wm.open_mainfile(filepath=f'{W_DIR}/char.blend')
arm = bpy.data.objects['Armature']; body = bpy.data.objects[f'{NAME}_body']
for a in bpy.data.objects:
    if a.type == 'MESH' and a.data.shape_keys: a.shape_key_clear()
B, faces, skin, M, mouth = base_offsets()
Pb = np.array([v.co[:] for v in body.data.vertices])
# prep.py lifted the character onto its soles; the lift is the height difference most vertices share with their twin
top = Pb[Pb[:, 2] > Pb[:, 2].max() - .16][::3]; dz = []
for p in top: near = np.hypot(*(B[skin][:, :2] - p[:2]).T) < 5e-5; dz += list(np.round(p[2] - B[skin][near, 2], 4))
v_, n_ = np.unique(dz, return_counts=True); B[:, 2] += v_[n_.argmax()]; print('lift', v_[n_.argmax()], 'shared by', n_.max(), 'of', len(top)); assert n_.max() > len(top) * .5
MOUTH_Z = float(B[mouth['upper-teeth']][:, 2].min())
rep = {}
old = bpy.data.objects.get(f'{NAME}_teeth')
if old: bpy.data.objects.remove(old)
if NAME != 'Buck': teeth(arm, (B, faces, M, mouth))
for o in [o for o in bpy.data.objects if o.type == 'MESH' and o.parent == arm]:
    part = o.name.split('_', 1)[1]
    if part not in MOVES: continue
    w = head_only(o); P = np.array([v.co[:] for v in o.data.vertices]); hs = np.nonzero(w > .3)[0]
    if len(hs) == 0: continue
    if part in ('moustache', 'smile'): P = P.copy(); P[:, 2] = np.maximum(P[:, 2], MOUTH_Z + .007)      # it grows on the upper lip, also where it hangs over the lower
    D, far = carry(P[hs], B, faces, skin, M, part == 'body'); full = {}
    peak = max(np.abs(d).max() for d in D.values())
    if peak < .0008: continue                                              # nothing on this part moves with the face
    for m, d in D.items(): full[m] = np.zeros_like(P); full[m][hs] = d
    add_keys(o, full); rep[part] = dict(far_mm=round(far * 1000, 1), peak_mm=round(peak * 1000, 1))
eyes = bpy.data.objects[f'{NAME}_eyes']; P = np.array([v.co[:] for v in eyes.data.vertices]); D = {}
for m, (ax, deg) in LOOK.items():
    r = np.array(Matrix.Rotation(math.radians(deg), 3, ax.upper())); d = np.zeros_like(P)
    for s in (P[:, 1] > 0, P[:, 1] <= 0): c = (P[s].max(0) + P[s].min(0)) / 2; d[s] = (P[s] - c) @ r.T + c - P[s]
    D[m] = d
add_keys(eyes, D); rep['eyes'] = 'look'
print('FACE', NAME, json.dumps(rep))
bpy.ops.wm.save_as_mainfile(filepath=os.environ.get('FACE_OUT', f'{W_DIR}/char.blend'))
