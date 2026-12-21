"""Small modelling kit for the opening's props. Coordinates are centimetres: x forward, y LEFT, z up."""
import bpy, bmesh, math
import numpy as np
from mathutils import Matrix, Vector, Euler

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)

def obj(name, verts, faces, mat=None, smooth=40):
    me = bpy.data.meshes.new(name); me.from_pydata([tuple(map(float, v)) for v in verts], [], [tuple(int(i) for i in f) for f in faces])
    me.validate(); me.update()
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
    if mat: me.materials.append(MATS[mat])
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-3); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free()
    o['smooth'] = smooth
    return o

MATS = {}
def mat(name):
    MATS[name] = bpy.data.materials.new(name); return MATS[name]

def interp(keys, x):
    """Monotone cubic through (x, value...) keys."""
    k = np.array(sorted(keys), float); X = k[:, 0]; out = []
    x = np.atleast_1d(x)
    for c in range(1, k.shape[1]):
        Y = k[:, c]; h = np.diff(X); d = np.diff(Y) / h; m = np.zeros(len(X)); m[0], m[-1] = d[0], d[-1]
        for i in range(1, len(X) - 1):
            if d[i - 1] * d[i] > 0:
                w1, w2 = 2 * h[i] + h[i - 1], h[i] + 2 * h[i - 1]; m[i] = (w1 + w2) / (w1 / d[i - 1] + w2 / d[i])
        i = np.clip(np.searchsorted(X, x, 'right') - 1, 0, len(h) - 1); t = (x - X[i]) / h[i]
        out.append((2*t**3-3*t**2+1)*Y[i] + (t**3-2*t**2+t)*h[i]*m[i] + (-2*t**3+3*t**2)*Y[i+1] + (t**3-t**2)*h[i]*m[i+1])
    return np.array(out).T

def loft(name, loops, m=None, smooth=40, cap=True, closed=True):
    n = len(loops[0]); V = [v for L in loops for v in L]; F = []
    for i in range(len(loops) - 1):
        for j in range(n if closed else n - 1):
            a, b = i * n + j, i * n + (j + 1) % n; F.append((a, b, b + n, a + n))
    if cap and closed: F.append(tuple(range(n))[::-1]); F.append(tuple(range((len(loops) - 1) * n, len(loops) * n)))
    return obj(name, V, F, m, smooth)

def rrect(hx, hy, r, k=6):
    """Rounded rectangle loop in 2D, counter-clockwise."""
    r = min(r, hx * .999, hy * .999); P = []
    for cx, cy, a0 in ((hx - r, hy - r, 0), (-hx + r, hy - r, 90), (-hx + r, -hy + r, 180), (hx - r, -hy + r, 270)):
        for i in range(k + 1):
            a = math.radians(a0 + 90 * i / k); P.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return P

def rpoly(pts, r, k=5):
    """Rounds the corners of a polygon."""
    P = []; n = len(pts)
    for i in range(n):
        p, a, b = (Vector(pts[j % n]) for j in (i, i - 1, i + 1)); u, v = (a - p).normalized(), (b - p).normalized()
        ang = u.angle(v); d = min(r / math.tan(ang / 2), (a - p).length * .45, (b - p).length * .45); s, e = p + u * d, p + v * d
        for t in np.linspace(0, 1, k + 1): P.append(tuple(s * (1-t)**2 + p * 2*t*(1-t) + e * t*t))
    return P

def prism(name, poly, axis, a, b, m=None, smooth=30):
    """Extrudes a 2D polygon along x (poly = y,z), y (x,z) or z (x,y)."""
    f = {'x': lambda p, t: (t, p[0], p[1]), 'y': lambda p, t: (p[0], t, p[1]), 'z': lambda p, t: (p[0], p[1], t)}[axis]
    return loft(name, [[f(p, a) for p in poly], [f(p, b) for p in poly]], m, smooth)

def box(name, c, d, m, bevel=.6, rot=(0, 0, 0), seg=2):
    h = [x / 2 for x in d]
    V = [(sx*h[0], sy*h[1], sz*h[2]) for sx in (-1, 1) for sy in (-1, 1) for sz in (-1, 1)]
    o = obj(name, V, [(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)], m, 35)
    if bevel:
        bm = bmesh.new(); bm.from_mesh(o.data)
        bmesh.ops.bevel(bm, geom=bm.edges[:] , offset=min(bevel, min(h) * .95), segments=seg, profile=.5, affect='EDGES'); bm.to_mesh(o.data); bm.free()
    return place(o, c, rot)

def place(o, c=(0, 0, 0), rot=(0, 0, 0)):
    o.data.transform(Matrix.Translation(Vector(c)) @ Euler([math.radians(a) for a in rot]).to_matrix().to_4x4()); return o

def lathe(name, prof, m=None, seg=32, smooth=35, close=False):
    """Revolves (radius, height) points about z."""
    V = []; F = []; n = len(prof)
    for i in range(seg):
        a = 2 * math.pi * i / seg; V += [(r * math.cos(a), r * math.sin(a), z) for r, z in prof]
    for i in range(seg):
        for j in range(n if close else n - 1):
            a, b, k = i * n + j, i * n + (j + 1) % n, ((i + 1) % seg) * n; F.append((a, k + j, k + (j + 1) % n, b))
    return obj(name, V, F, m, smooth)

def cyl(name, c, r, h, m, rot=(0, 0, 0), seg=20, bev=.3, r2=None):
    r2 = r if r2 is None else r2
    return place(lathe(name, [(0, -h/2), (r - bev, -h/2), (r, -h/2 + bev), (r2, h/2 - bev), (r2 - bev, h/2), (0, h/2)], m, seg), c, rot)

def ball(name, c, d, m, seg=20, rot=(0, 0, 0)):
    o = lathe(name, [(math.sin(a) * .5, -math.cos(a) * .5) for a in np.linspace(0, math.pi, seg // 2 + 1)], m, seg)
    o.data.transform(Matrix.Diagonal((*d, 1))); return place(o, c, rot)

def tube(name, path, r, m, seg=8, closed=False, cap=True):
    P = [Vector(p) for p in path]; n = len(P); loops = []; up = Vector((0, 0, 1)); pn = None
    for i in range(n):
        t = (P[(i + 1) % n] - P[i - 1]) if closed else (P[min(i + 1, n - 1)] - P[max(i - 1, 0)]); t.normalize()
        if pn is None: pn = t.cross(up if abs(t.z) < .9 else Vector((1, 0, 0))).normalized()
        pn = (pn - t * pn.dot(t)).normalized(); b = t.cross(pn); rr = r[i] if hasattr(r, '__len__') else r
        loops.append([P[i] + (pn * math.cos(a) + b * math.sin(a)) * rr for a in (2 * math.pi * k / seg for k in range(seg))])
    if closed: loops.append(loops[0])
    return loft(name, loops, m, 50, cap=not closed)

def arc(c, r, a0, a1, n, plane='xz'):
    out = []
    for t in np.linspace(math.radians(a0), math.radians(a1), n):
        u, v = r * math.cos(t), r * math.sin(t)
        out.append({'xz': (c[0]+u, c[1], c[2]+v), 'yz': (c[0], c[1]+u, c[2]+v), 'xy': (c[0]+u, c[1]+v, c[2])}[plane])
    return out

def boolean(a, b, op='DIFFERENCE', keep=False):
    md = a.modifiers.new('b', 'BOOLEAN'); md.operation = op; md.object = b; md.solver = 'EXACT'
    apply(a)
    if not keep: bpy.data.objects.remove(b)
    return a

def apply(o):
    dg = bpy.context.evaluated_depsgraph_get(); dg.update()
    me = bpy.data.meshes.new_from_object(o.evaluated_get(dg)); o.modifiers.clear(); o.data = me

def dup(o, name=None):
    c = o.copy(); c.data = o.data.copy(); bpy.context.scene.collection.objects.link(c); c.name = name or o.name; return c

def mirror(o):
    c = dup(o, o.name + '_m'); c.data.transform(Matrix.Scale(-1, 4, (0, 1, 0))); c.data.flip_normals(); return c

def select(objs):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]

def join(objs, name):
    for o in objs:
        for p in o.data.polygons: p.use_smooth = True
        select([o]); bpy.ops.object.shade_smooth_by_angle(angle=math.radians(o.get('smooth', 40)))
        for md in list(o.modifiers): pass
        if o.modifiers: apply(o)
    select(objs)
    if len(objs) > 1: bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active; o.name = name; o.data.name = name; return o
