"""Pose solver for the shared Last Stop Motel skeleton (numpy only, no bpy).

Conventions
- Blender armature space == world (Armature object sits at the origin, unrotated). +X forward, +Y left, +Z up.
- Every bone gets a WORLD DELTA rotation Rw (3x3): the bone's posed orientation = Rw @ rest orientation, rotating about
  the bone's head. Children inherit position from the parent: head = parent_head + Rw_parent @ (rest offset).
- local(name, D): Rw = Rw_parent @ D, with D expressed in the rest (world-aligned) axes.
- to_basis(): pose-bone basis quaternion = Rr^T Rw_parent^T Rw Rr (Rr = bone rest matrix from Blender).
"""
import math
import numpy as np
import sys
sys.path.insert(0, '/home/claude/art/scripts')

# Copy of charkit.SKELETON (charkit imports bpy at import time; keep this module bpy-free). Checked against
# charkit in build_anims.py.
SKELETON = [
 ('root',       None,         (0, 0, 0),          (0, .25, 0)),
 ('pelvis',     'root',       (0, 0, .98),        (0, 0, 1.06)),
 ('spine_01',   'pelvis',     (0, 0, 1.06),       (0, 0, 1.18)),
 ('spine_02',   'spine_01',   (0, 0, 1.18),       (-.005, 0, 1.30)),
 ('spine_03',   'spine_02',   (-.005, 0, 1.30),   (-.01, 0, 1.45)),
 ('neck',       'spine_03',   (-.01, 0, 1.45),    (.005, 0, 1.55)),
 ('head',       'neck',       (.005, 0, 1.55),    (.005, 0, 1.76)),
 ('clavicle_l', 'spine_03',   (.01, .03, 1.42),   (-.01, .17, 1.43)),
 ('upperarm_l', 'clavicle_l', (-.01, .18, 1.43),  (-.02, .325, 1.18)),
 ('lowerarm_l', 'upperarm_l', (-.02, .325, 1.18), (.01, .45, .955)),
 ('hand_l',     'lowerarm_l', (.01, .45, .955),   (.025, .495, .87)),
 ('clavicle_r', 'spine_03',   (.01, -.03, 1.42),  (-.01, -.17, 1.43)),
 ('upperarm_r', 'clavicle_r', (-.01, -.18, 1.43), (-.02, -.325, 1.18)),
 ('lowerarm_r', 'upperarm_r', (-.02, -.325, 1.18), (.01, -.45, .955)),
 ('hand_r',     'lowerarm_r', (.01, -.45, .955),  (.025, -.495, .87)),
 ('thigh_l',    'pelvis',     (0, .10, .94),      (.01, .10, .51)),
 ('calf_l',     'thigh_l',    (.01, .10, .51),    (-.01, .10, .09)),
 ('foot_l',     'calf_l',     (-.01, .10, .09),   (.11, .10, .025)),
 ('ball_l',     'foot_l',     (.11, .10, .025),   (.19, .10, .025)),
 ('thigh_r',    'pelvis',     (0, -.10, .94),     (.01, -.10, .51)),
 ('calf_r',     'thigh_r',    (.01, -.10, .51),   (-.01, -.10, .09)),
 ('foot_r',     'calf_r',     (-.01, -.10, .09),  (.11, -.10, .025)),
 ('ball_r',     'foot_r',     (.11, -.10, .025),  (.19, -.10, .025)),
 ('prop_r',     'hand_r',     (.02, -.47, .90),   (.02, -.47, .80)),
]
PARENT = {n: p for n, p, h, t in SKELETON}
HEAD = {n: np.array(h, float) for n, p, h, t in SKELETON}
TAIL = {n: np.array(t, float) for n, p, h, t in SKELETON}
ORDER = [s[0] for s in SKELETON]
I3 = np.eye(3)

# virtual shoe points (rest, world): heel under/behind the ankle, sole at z=0
HEEL_OFS = np.array([-.075, 0, -.09])      # relative to foot head (ankle)


def unit(v):
    v = np.asarray(v, float); n = np.linalg.norm(v)
    return v / n if n > 1e-12 else v


def rot(axis, deg):
    a = unit(axis); t = math.radians(deg); c, s = math.cos(t), math.sin(t)
    K = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]])
    return I3 + s * K + (1 - c) * K @ K


def Rx(d): return rot((1, 0, 0), d)
def Ry(d): return rot((0, 1, 0), d)
def Rz(d): return rot((0, 0, 1), d)


def lean(fwd=0., side=0., twist=0.):
    """World-axis delta for an upward-pointing bone: fwd>0 tilts it forward (+X), side>0 tilts it to its LEFT (+Y),
    twist>0 turns it to the left (yaw)."""
    return Rz(twist) @ Rx(-side) @ Ry(fwd)


def swing(d, toward, deg):
    """Rotation that moves direction d toward vector 'toward' by deg."""
    ax = np.cross(unit(d), unit(toward))
    if np.linalg.norm(ax) < 1e-9: return I3
    return rot(ax, deg)


def frame(d, s):
    d = unit(d); s = unit(s - d * (s @ d)); return np.column_stack([d, s, np.cross(d, s)])


def smooth(t):  # smoothstep 0..1
    t = min(max(t, 0.), 1.); return t * t * (3 - 2 * t)


def smoother(t):
    t = min(max(t, 0.), 1.); return t * t * t * (t * (6 * t - 15) + 10)


def hermite(p0, p1, m0, m1, t):
    t2, t3 = t * t, t * t * t
    return (2 * t3 - 3 * t2 + 1) * p0 + (t3 - 2 * t2 + t) * m0 + (-2 * t3 + 3 * t2) * p1 + (t3 - t2) * m1


def periodic_spline(keys, period):
    """keys: list of (frame, value) with frames in [0, period). Periodic Catmull-Rom -> f(frame)."""
    keys = sorted((float(k[0]), np.asarray(k[1], float)) for k in keys)
    ext = [(f - period, v) for f, v in keys[-2:]] + keys + [(f + period, v) for f, v in keys[:2]]
    fr = [k[0] for k in ext]; va = [k[1] for k in ext]

    def f(x):
        x = x % period
        i = max(j for j in range(1, len(ext) - 2) if fr[j] <= x) if x >= fr[2] else 1
        x0, x1 = fr[i], fr[i + 1]
        m0 = (va[i + 1] - va[i - 1]) / (fr[i + 1] - fr[i - 1]) * (x1 - x0)
        m1 = (va[i + 2] - va[i]) / (fr[i + 2] - fr[i]) * (x1 - x0)
        return hermite(va[i], va[i + 1], m0, m1, (x - x0) / (x1 - x0))
    return f


class Pose:
    def __init__(self):
        self.Rw = {'root': I3.copy()}; self.H = {'root': HEAD['root'].copy()}
        self.pelvis_offset = np.zeros(3)

    def set(self, n, Rw, offset=None):
        p = PARENT[n]
        h = self.H[p] + self.Rw[p] @ (HEAD[n] - HEAD[p])
        if offset is not None:
            h = h + offset
            if n == 'pelvis': self.pelvis_offset = np.asarray(offset, float)
        self.H[n] = h; self.Rw[n] = Rw

    def local(self, n, D=I3, offset=None):
        self.set(n, self.Rw[PARENT[n]] @ D, offset)

    def head_of(self, n):
        """head position of n implied by its parent (before setting n)."""
        p = PARENT[n]; return self.H[p] + self.Rw[p] @ (HEAD[n] - HEAD[p])

    def pt(self, n, p_rest):
        return self.H[n] + self.Rw[n] @ (np.asarray(p_rest, float) - HEAD[n])

    def tail(self, n): return self.pt(n, TAIL[n])

    def rest_dir(self, n):  # current world direction of the bone (head->tail)
        return unit(self.Rw[n] @ (TAIL[n] - HEAD[n]))

    # ------------------------------------------------------------ two-bone IK
    def two_bone(self, upper, lower, end, target, pole, min_bend=3.0):
        """Places upper/lower so that 'end' head reaches target, bending toward pole. Returns (reached, bend_deg)."""
        a = self.head_of(upper)
        L1 = np.linalg.norm(HEAD[lower] - HEAD[upper]); L2 = np.linalg.norm(HEAD[end] - HEAD[lower])
        dmax = math.sqrt(L1 * L1 + L2 * L2 + 2 * L1 * L2 * math.cos(math.radians(min_bend)))
        v = target - a; d = np.linalg.norm(v); reached = d <= dmax + 1e-9
        d = min(max(d, abs(L1 - L2) + 1e-4), dmax); u = v / np.linalg.norm(v)
        p = unit(pole - u * (pole @ u))
        x = (L1 * L1 - L2 * L2 + d * d) / (2 * d); y = math.sqrt(max(L1 * L1 - x * x, 0))
        mid = a + u * x + p * y; endp = a + u * d
        # rest frames
        ur = unit(HEAD[end] - HEAD[upper]); mr = HEAD[lower] - HEAD[upper]; pr = unit(mr - ur * (mr @ ur))
        sr = np.cross(ur, pr); s = np.cross(u, p)
        R1 = frame(mid - a, s) @ frame(HEAD[lower] - HEAD[upper], sr).T
        R2 = frame(endp - mid, s) @ frame(HEAD[end] - HEAD[lower], sr).T
        self.set(upper, R1); self.set(lower, R2)
        bend = math.degrees(math.acos(np.clip(unit(mid - a) @ unit(endp - mid), -1, 1)))
        return reached, bend

    def leg(self, side, ankle, Rfoot, Rball=None, pole=(1, 0, 0), min_bend=3.0):
        s = side
        r = self.two_bone(f'thigh_{s}', f'calf_{s}', f'foot_{s}', np.asarray(ankle, float), np.asarray(pole, float), min_bend)
        self.set(f'foot_{s}', Rfoot); self.set(f'ball_{s}', Rfoot if Rball is None else Rball)
        return r

    def knee_flex(self, s):
        """signed knee flexion in degrees (>0 = normal bend, knee forward of the hip-ankle line)."""
        t = self.H[f'thigh_{s}']; k = self.H[f'calf_{s}']; a = self.H[f'foot_{s}']
        ang = math.degrees(math.acos(np.clip(unit(k - t) @ unit(a - k), -1, 1)))
        # sign: knee in front of hip->ankle line along the leg's forward direction
        fwd = self.Rw[f'foot_{s}'] @ np.array([1, 0, 0])
        u = unit(a - t); off = (k - t) - u * ((k - t) @ u)
        return ang if off @ fwd >= 0 else -ang

    # ------------------------------------------------------------ Blender basis
    def basis(self, n, Rr):
        p = PARENT[n]; Rwp = self.Rw[p] if p else I3
        return Rr[n].T @ Rwp.T @ self.Rw[n] @ Rr[n]

    def all_points(self):
        return {n: (self.H[n], self.tail(n)) for n in ORDER if n in self.H}


def mat_to_quat(M):
    """3x3 -> (w,x,y,z)."""
    m = M; tr = m[0, 0] + m[1, 1] + m[2, 2]
    if tr > 0:
        s = math.sqrt(tr + 1.0) * 2; w = .25 * s
        x = (m[2, 1] - m[1, 2]) / s; y = (m[0, 2] - m[2, 0]) / s; z = (m[1, 0] - m[0, 1]) / s
    elif m[0, 0] > m[1, 1] and m[0, 0] > m[2, 2]:
        s = math.sqrt(1.0 + m[0, 0] - m[1, 1] - m[2, 2]) * 2; w = (m[2, 1] - m[1, 2]) / s
        x = .25 * s; y = (m[0, 1] + m[1, 0]) / s; z = (m[0, 2] + m[2, 0]) / s
    elif m[1, 1] > m[2, 2]:
        s = math.sqrt(1.0 + m[1, 1] - m[0, 0] - m[2, 2]) * 2; w = (m[0, 2] - m[2, 0]) / s
        x = (m[0, 1] + m[1, 0]) / s; y = .25 * s; z = (m[1, 2] + m[2, 1]) / s
    else:
        s = math.sqrt(1.0 + m[2, 2] - m[0, 0] - m[1, 1]) * 2; w = (m[1, 0] - m[0, 1]) / s
        x = (m[0, 2] + m[2, 0]) / s; y = (m[1, 2] + m[2, 1]) / s; z = .25 * s
    q = np.array([w, x, y, z]); return q / np.linalg.norm(q)
