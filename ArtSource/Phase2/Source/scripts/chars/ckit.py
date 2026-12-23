"""Character kit core: numpy mesh 'Parts', lofts, grids, Blender object building, render helpers."""
import bpy, bmesh, math, sys, os
import numpy as np
sys.path.insert(0, '/home/claude/art/scripts'); sys.path.insert(0, '/home/claude/art/scripts/chars')
import charkit as C
import sdf as S
import palette as PAL
from mathutils import Vector, Matrix

A = S.A


def nrm(v):
    v = A(v); n = np.linalg.norm(v, axis=-1, keepdims=True)
    return v / np.maximum(n, 1e-12)


def sstep(e0, e1, x):
    t = np.clip((A(x) - e0) / (e1 - e0), 0, 1); return t * t * (3 - 2 * t)


class Part:
    """A mesh piece in numpy. faces: list of index tuples. uv: list (per face) of [(u,v),...] or None.
    mat: slot name (str) or list per face. bone: rigid bone name or None. tag: weighting rule."""
    def __init__(self, name, V, F, uv=None, mat='skin', bone=None, tag='skin', smooth=True):
        self.name, self.V, self.F, self.uv, self.mat, self.bone, self.tag, self.smooth = \
            name, A(V).reshape(-1, 3), [tuple(int(i) for i in f) for f in F], uv, mat, bone, tag, smooth

    def copy(self, **kw):
        p = Part(self.name, self.V.copy(), list(self.F), None if self.uv is None else [list(x) for x in self.uv],
                 self.mat if isinstance(self.mat, str) else list(self.mat), self.bone, self.tag, self.smooth)
        for k, v in kw.items(): setattr(p, k, v)
        return p

    def tris(self):
        return sum(len(f) - 2 for f in self.F)

    def xform(self, M=None, t=(0, 0, 0)):
        if M is not None: self.V = self.V @ A(M).T
        self.V = self.V + A(t); return self

    def flip(self):
        self.F = [tuple(reversed(f)) for f in self.F]
        if self.uv is not None: self.uv = [list(reversed(x)) for x in self.uv]
        return self

    def mirror_y(self, name=None):
        p = self.copy(); p.V = p.V * A([1, -1, 1]); p.flip()
        if name: p.name = name
        return p

    def set_uv_swatch(self, sw):
        """Collapse all UVs of the part into the centre of an atlas swatch (keeps relative layout)."""
        u0, v0, u1, v1 = PAL.swatch_uv(sw)
        if self.uv is None: self.uv = [[(0, 0)] * len(f) for f in self.F]
        allp = np.array([p for f in self.uv for p in f], float)
        mn, mx = allp.min(0), allp.max(0); sc = np.maximum(mx - mn, 1e-9)
        self.uv = [[(u0 + (p[0] - mn[0]) / sc[0] * (u1 - u0), v0 + (p[1] - mn[1]) / sc[1] * (v1 - v0)) for p in f]
                   for f in self.uv]
        self.mat = 'char_atlas'
        return self


def join_parts(name, parts, **kw):
    V = []; F = []; uv = []; mats = []; off = 0
    for p in parts:
        V.append(p.V); F += [tuple(i + off for i in f) for f in p.F]; off += len(p.V)
        uv += p.uv if p.uv is not None else [[(0, 0)] * len(f) for f in p.F]
        mats += [p.mat] * len(p.F) if isinstance(p.mat, str) else list(p.mat)
    q = Part(name, np.concatenate(V), F, uv, mats, **kw)
    return q


# ---------------------------------------------------------------- generators
def grid_faces(rows, cols, closed_u=True, flip=False):
    F = []
    cu = cols if closed_u else cols - 1
    for r in range(rows - 1):
        for c in range(cu):
            a = r * cols + c; b = r * cols + (c + 1) % cols
            f = (a, b, b + cols, a + cols)
            F.append(f[::-1] if flip else f)
    return F


def grid_uv(rows, cols, closed_u=True, us=None, vs=None):
    us = np.linspace(0, 1, cols + (1 if closed_u else 0)) if us is None else us
    vs = np.linspace(0, 1, rows) if vs is None else vs
    UV = []
    cu = cols if closed_u else cols - 1
    for r in range(rows - 1):
        for c in range(cu):
            UV.append([(us[c], vs[r]), (us[c + 1], vs[r]), (us[c + 1], vs[r + 1]), (us[c], vs[r + 1])])
    return UV


def rmf(path, n0):
    """Rotation-minimising frames along a polyline. Returns T, N, B arrays (M,3)."""
    P = A(path); M = len(P)
    T = np.zeros((M, 3))
    T[1:-1] = P[2:] - P[:-2]; T[0] = P[1] - P[0]; T[-1] = P[-1] - P[-2]; T = nrm(T)
    N = np.zeros((M, 3)); n = A(n0) - np.dot(n0, T[0]) * T[0]; N[0] = n / np.linalg.norm(n)
    for i in range(M - 1):
        v1 = P[i + 1] - P[i]; c1 = v1 @ v1
        if c1 < 1e-16: N[i + 1] = N[i]; continue
        rL = N[i] - (2 / c1) * (v1 @ N[i]) * v1; tL = T[i] - (2 / c1) * (v1 @ T[i]) * v1
        v2 = T[i + 1] - tL; c2 = v2 @ v2
        N[i + 1] = rL - (2 / c2) * (v2 @ rL) * v2 if c2 > 1e-16 else rL
        N[i + 1] = nrm(N[i + 1] - (N[i + 1] @ T[i + 1]) * T[i + 1])
    B = np.cross(T, N)
    return T, N, B


def loft(name, path, sections, n0=(0, 0, 1), cap0=None, cap1=None, frames=None, mat='skin', closed=True,
         uv_len=None, uv_around=1.0, **kw):
    """path (M,3); sections (M,K,2) coords in (N,B) frame per path point.
    cap0/cap1: None (open), 'fan' (centre vertex = path end), or a point (3,) for the tip vertex.
    uv: u = around (0..uv_around), v = along (arc length, or 0..1 if uv_len is None -> scaled to uv_len metres per unit)."""
    P = A(path); Sx = A(sections); M, K = Sx.shape[:2]
    if frames is None: T, Nn, B = rmf(P, n0)
    else: T, Nn, B = frames
    V = P[:, None, :] + Sx[..., 0:1] * Nn[:, None, :] + Sx[..., 1:2] * B[:, None, :]
    V = V.reshape(-1, 3)
    F = grid_faces(M, K, closed_u=closed)
    seg = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]
    vs = seg / (uv_len if uv_len else max(seg[-1], 1e-9))
    UV = grid_uv(M, K, closed_u=closed, us=np.linspace(0, uv_around, K + (1 if closed else 0)), vs=vs)
    V = list(V); F = list(F)
    for which, cap in ((0, cap0), (1, cap1)):
        if cap is None: continue
        row = 0 if which == 0 else M - 1
        tip = P[row] if (isinstance(cap, str)) else A(cap)
        ci = len(V); V.append(tip)
        vv = vs[row]
        for k in range(K if closed else K - 1):
            a = row * K + k; b = row * K + (k + 1) % K
            F.append((b, a, ci) if which == 0 else (a, b, ci))
            UV.append([(k / K * uv_around, vv), ((k + 1) / K * uv_around, vv), ((k + .5) / K * uv_around, vv)]
                      if which == 1 else [((k + 1) / K * uv_around, vv), (k / K * uv_around, vv),
                                          ((k + .5) / K * uv_around, vv)])
    p = Part(name, V, F, UV, mat, **kw)
    if closed:
        # Fix 2: wind the faces outward by construction. A face's normal is cross(d section/dk, T): it points out of
        # the section when the section runs counter-clockwise in a right-handed (T, N, B) frame. Sections given
        # clockwise (strips, tails) or frames made left-handed by the caller used to come out inside-out.
        area = sum(polygon_area2d(s_) for s_ in Sx)
        hand = np.sign(np.einsum('ij,ij->i', np.cross(Nn, B), T).sum())
        if area * hand < 0: p.flip()
        p.oriented = True
    return p


def polygon_area2d(Q):
    """Signed area of a closed 2D polygon (K,2); > 0 = counter-clockwise."""
    Q = A(Q); x, y = Q[:, 0], Q[:, 1]
    return .5 * float((x * np.roll(y, -1) - np.roll(x, -1) * y).sum())


def is_closed(p):
    """True when every edge of the part is shared by exactly two faces (watertight)."""
    from collections import Counter
    E = Counter()
    for f in p.F:
        for k in range(len(f)):
            a, b = f[k], f[(k + 1) % len(f)]; E[(min(a, b), max(a, b))] += 1
    return bool(E) and all(c == 2 for c in E.values())


def signed_volume(p):
    v = 0.0
    for f in p.F:
        P = p.V[list(f)]
        for k in range(1, len(f) - 1): v += float(np.dot(P[0], np.cross(P[k], P[k + 1])))
    return v / 6


def orient_known(p):
    """Fix 2: the exact part of every orientation fix-up. Parts whose generator already winds them outward
    (p.oriented) are left alone; closed (watertight) parts are oriented by their signed volume (exact for any
    consistently wound closed mesh). Returns True if handled, False for open parts (caller's heuristic decides)."""
    if getattr(p, 'oriented', False): return True
    if is_closed(p):
        if signed_volume(p) < 0: p.flip()
        p.oriented = True
        return True
    return False


def ring(K, a, b, p=2.0, phase=0.0, off=(0, 0)):
    """Superellipse ring with K points: half-axes a (N dir), b (B dir), exponent p."""
    t = np.linspace(0, 2 * np.pi, K, endpoint=False) + phase
    c, s = np.cos(t), np.sin(t)
    x = a * np.sign(c) * np.abs(c) ** (2 / p); y = b * np.sign(s) * np.abs(s) ** (2 / p)
    return np.stack([x + off[0], y + off[1]], 1)


def uvsphere(name, c, r, rows=8, cols=12, mat='skin', axis=None, **kw):
    """Sphere with poles along axis (default z). Returns Part (quads + tri fans)."""
    th = np.linspace(0, np.pi, rows + 1)[1:-1]; ph = np.linspace(0, 2 * np.pi, cols, endpoint=False)
    V = [(0, 0, 1)]
    for t in th:
        for p in ph: V.append((math.sin(t) * math.cos(p), math.sin(t) * math.sin(p), math.cos(t)))
    V.append((0, 0, -1)); V = A(V)
    F = []
    for c_ in range(cols): F.append((0, 1 + c_, 1 + (c_ + 1) % cols))
    for r_ in range(rows - 2):
        for c_ in range(cols):
            a = 1 + r_ * cols + c_; b = 1 + r_ * cols + (c_ + 1) % cols
            F.append((a, a + cols, b + cols, b))
    last = len(V) - 1; base = 1 + (rows - 2) * cols
    for c_ in range(cols): F.append((base + c_, last, base + (c_ + 1) % cols))
    if axis is not None:
        z = nrm(axis); x = nrm(np.cross([0, 1, 0] if abs(z[1]) < .9 else [1, 0, 0], z)); y = np.cross(z, x)
        V = V @ np.stack([x, y, z])
    V = V * A(r) + A(c)
    return Part(name, V, F, None, mat, **kw)


def box_uv_world(p, scale=1.0):
    """World-scale box projection UVs (1 UV = 1 m / scale)."""
    uv = []
    for f in p.F:
        pts = p.V[list(f)]
        n = np.cross(pts[1] - pts[0], pts[-1] - pts[0]); ax = int(np.argmax(np.abs(n)))
        if ax == 0: q = pts[:, [1, 2]]
        elif ax == 1: q = pts[:, [0, 2]]
        else: q = pts[:, [0, 1]]
        uv.append([tuple(x * scale) for x in q])
    p.uv = uv; return p


# ---------------------------------------------------------------- Blender objects
def to_object(p, coll=None):
    me = bpy.data.meshes.new(p.name)
    me.from_pydata([tuple(v) for v in p.V], [], p.F)
    me.validate(clean_customdata=False)
    mats = [p.mat] * len(p.F) if isinstance(p.mat, str) else p.mat
    names = []
    for m in mats:
        if m not in names: names.append(m)
    for m in names: me.materials.append(C.cmat(m))
    idx = np.array([names.index(m) for m in mats])
    if len(me.polygons) == len(p.F):
        me.polygons.foreach_set('material_index', idx)
        me.polygons.foreach_set('use_smooth', np.full(len(p.F), p.smooth))
    uvl = me.uv_layers.new(name='UVMap')
    if p.uv is not None and len(me.polygons) == len(p.F):
        flat = np.array([c for f in p.uv for c in f], np.float32).reshape(-1)
        if len(flat) == 2 * len(me.loops): uvl.data.foreach_set('uv', flat)
    o = bpy.data.objects.new(p.name, me)
    (coll or bpy.context.scene.collection).objects.link(o)
    return o


def clear_scene():
    for o in list(bpy.data.objects): bpy.data.objects.remove(o, do_unlink=True)
    for coll in (bpy.data.meshes, bpy.data.armatures, bpy.data.cameras, bpy.data.lights, bpy.data.materials,
                 bpy.data.images, bpy.data.actions):
        for x in list(coll): coll.remove(x)


# ---------------------------------------------------------------- rendering
def render_setup(res=(640, 800), samples=32, exposure=-0.35):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    try: sc.cycles.denoiser = 'OPENIMAGEDENOISE'
    except Exception: pass
    sc.cycles.max_bounces = 6; sc.cycles.diffuse_bounces = 3; sc.cycles.glossy_bounces = 2
    sc.cycles.transparent_max_bounces = 4
    sc.render.threads_mode = 'FIXED'; sc.render.threads = 4
    sc.render.resolution_x, sc.render.resolution_y = res; sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = 'AgX'
    for look in ('AgX - Medium High Contrast', 'AgX - Base Contrast', 'None'):
        try: sc.view_settings.look = look; break
        except Exception: pass
    sc.view_settings.exposure = exposure
    sc.render.film_transparent = False
    sc.render.image_settings.file_format = 'PNG'


def look_at(obj, target):
    d = Vector(target) - obj.location
    obj.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()


def camera(name, loc, target, lens=50, coll=None):
    cd = bpy.data.cameras.new(name); cd.lens = lens; cd.sensor_width = 36
    o = bpy.data.objects.new(name, cd); (coll or bpy.context.scene.collection).objects.link(o)
    o.location = loc; look_at(o, target); bpy.context.scene.camera = o
    return o


def light(name, kind, loc, power, color=(1, .85, .7), size=.5, target=None, coll=None):
    ld = bpy.data.lights.new(name, kind); ld.energy = power; ld.color = color
    if kind == 'AREA': ld.size = size; ld.shape = 'DISK'
    if kind in ('POINT', 'SPOT'): ld.shadow_soft_size = size
    o = bpy.data.objects.new(name, ld); (coll or bpy.context.scene.collection).objects.link(o)
    o.location = loc
    if target is not None: look_at(o, target)
    return o


def lk_mat(name, hexc, rough=.8):
    if name in bpy.data.materials: return bpy.data.materials[name]
    m = bpy.data.materials.new(name); m.use_nodes = True
    p = m.node_tree.nodes['Principled BSDF']; p.inputs['Base Color'].default_value = C.srgb(hexc)
    p.inputs['Roughness'].default_value = rough
    return m


def world(color=(1, .9, .8), strength=.3):
    w = bpy.data.worlds.get('W') or bpy.data.worlds.new('W'); bpy.context.scene.world = w
    w.use_nodes = True; bg = w.node_tree.nodes['Background']
    bg.inputs['Color'].default_value = (*color, 1); bg.inputs['Strength'].default_value = strength


def lobby_lights(center=(0, 0, 1.4), key_side=1):
    """Warm interior lighting like the Phase 0 lobby: warm ceiling key, soft fill from the player side, faint rim."""
    cx, cy, cz = center
    light('key', 'AREA', (cx + 1.8, cy + 1.2 * key_side, 3.1), 170, (1, .82, .64), 1.6, (cx, cy, cz))
    light('fill', 'AREA', (cx + 2.4, cy - 1.0 * key_side, 1.6), 150, (1, .88, .76), 2.0, (cx, cy, cz))
    light('rim', 'AREA', (cx - 1.4, cy - .9 * key_side, 2.3), 140, (1, .84, .66), 1.0, (cx, cy, cz + .2))
    light('ceil', 'AREA', (cx + .6, cy, 3.0), 60, (1, .82, .62), 2.5, (cx + .6, cy, 0))
    world((1, .84, .7), .35)


def render(path):
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
