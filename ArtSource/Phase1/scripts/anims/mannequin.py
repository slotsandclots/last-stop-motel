"""Stand-in mannequin: simple shapes bone-parented to the shared skeleton (review only, not exported)."""
import bpy, bmesh, math
import numpy as np
from mathutils import Matrix, Vector

COLS = {'body': (.55, .55, .58), 'l': (.20, .42, .80), 'r': (.80, .30, .22), 'head': (.85, .66, .52),
        'bag': (.45, .27, .15), 'caddy': (.24, .49, .69), 'floor': (.82, .80, .74), 'line': (.35, .35, .38),
        'nose': (.9, .5, .4), 'eye': (.05, .05, .05)}


def mat(name):
    if name in bpy.data.materials: return bpy.data.materials[name]
    m = bpy.data.materials.new('MQ_' + name); m.use_nodes = True
    c = COLS[name]; p = m.node_tree.nodes['Principled BSDF']
    p.inputs['Base Color'].default_value = (*[x ** 2.2 for x in c], 1); p.inputs['Roughness'].default_value = .6
    m.diffuse_color = (*[x ** 2.2 for x in c], 1)
    return m


def _obj(name, bm, mname):
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    for poly in me.polygons: poly.use_smooth = True
    ob = bpy.data.objects.new(name, me); ob.data.materials.append(mat(mname))
    bpy.context.scene.collection.objects.link(ob)
    return ob


def ellipsoid(a, b, r1, r2=None, rz=None, seg=16):
    """ellipsoid spanning a->b (world rest coords), radii r1 (x-ish) r2 (y-ish)."""
    a, b = Vector(a), Vector(b); r2 = r2 or r1
    bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=seg, v_segments=10, radius=1)
    d = b - a; L = d.length
    S = Matrix.Diagonal((r1, r2, L / 2 + .15 * min(r1, r2), 1))
    R = d.to_track_quat('Z', 'Y').to_matrix().to_4x4()
    if rz is not None: R = R @ Matrix.Rotation(rz, 4, 'Z')
    M = Matrix.Translation((a + b) / 2) @ R @ S
    bmesh.ops.transform(bm, matrix=M, verts=bm.verts)
    return bm


def box(center, size, rot=None):
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1)
    M = Matrix.Translation(center) @ (rot or Matrix()) @ Matrix.Diagonal((*size, 1))
    bmesh.ops.transform(bm, matrix=M, verts=bm.verts); return bm


def parent_to_bone(ob, arm, bone):
    b = arm.data.bones[bone]
    ob.parent = arm; ob.parent_type = 'BONE'; ob.parent_bone = bone
    ob.matrix_parent_inverse = (arm.matrix_world @ b.matrix_local @ Matrix.Translation((0, b.length, 0))).inverted()
    ob.matrix_basis = Matrix()


def build(arm, carry='bag'):
    coll = []
    H = {b.name: b.head_local.copy() for b in arm.data.bones}; T = {b.name: b.tail_local.copy() for b in arm.data.bones}

    def add(name, bm, m, bone):
        ob = _obj('MQ_' + name, bm, m); parent_to_bone(ob, arm, bone); coll.append(ob); return ob
    add('pelvis', ellipsoid((0, 0, .90), (0, 0, 1.04), .12, .17), 'body', 'pelvis')
    add('spine1', ellipsoid((0, 0, 1.04), (0, 0, 1.20), .11, .15), 'body', 'spine_01')
    add('spine2', ellipsoid((0, 0, 1.16), (-.005, 0, 1.33), .12, .17), 'body', 'spine_02')
    add('chest', ellipsoid((-.005, 0, 1.27), (-.01, 0, 1.45), .12, .19), 'body', 'spine_03')
    add('neck', ellipsoid((-.01, 0, 1.43), (.0, 0, 1.57), .05), 'head', 'neck')
    add('head', ellipsoid((.0, 0, 1.55), (.01, 0, 1.77), .095, .085), 'head', 'head')
    add('nose', ellipsoid((.085, 0, 1.655), (.115, 0, 1.64), .018), 'nose', 'head')
    for s, sg in (('l', 1), ('r', -1)):
        add('eye' + s, ellipsoid((.08, sg * .035, 1.68), (.09, sg * .035, 1.68), .012), 'eye', 'head')
        add('clav' + s, ellipsoid(H[f'clavicle_{s}'], T[f'clavicle_{s}'], .04), s, f'clavicle_{s}')
        for b, r in (('upperarm', .045), ('lowerarm', .037), ('hand', .03)):
            add(b + s, ellipsoid(H[f'{b}_{s}'], T[f'{b}_{s}'], r), s, f'{b}_{s}')
        add('thigh' + s, ellipsoid(H[f'thigh_{s}'], T[f'thigh_{s}'], .07), s, f'thigh_{s}')
        add('calf' + s, ellipsoid(H[f'calf_{s}'], T[f'calf_{s}'], .05), s, f'calf_{s}')
        # shoe: heel (-.085) to ball (.11), sole at z=0
        add('foot' + s, box(Vector((.02, sg * .10, .045)), (.21, .09, .09)), s, f'foot_{s}')
        add('toe' + s, box(Vector((.15, sg * .10, .02)), (.08, .085, .04)), s, f'ball_{s}')
    if carry == 'bag':
        add('bag', box(Vector((.02, -.47, .57)), (.40, .14, .46)), 'bag', 'prop_r')
        add('handle', box(Vector((.02, -.47, .855)), (.10, .025, .05)), 'bag', 'prop_r')
    else:  # Dot's caddy: tub + spray bottle
        add('caddy', box(Vector((.02, -.47, .62)), (.34, .22, .16)), 'caddy', 'prop_r')
        add('caddy_h', box(Vector((.02, -.47, .80)), (.03, .02, .22)), 'caddy', 'prop_r')
        add('spray', ellipsoid((.10, -.47, .70), (.10, -.47, .86), .03), 'nose', 'prop_r')
    return coll


def floor(size=6., step=.2):
    """floor plane + grid lines (separate object so it can be slid for walk review)."""
    bm = box(Vector((0, 0, -.01)), (size, size, .02)); fl = _obj('MQ_floor', bm, 'floor')
    bm = bmesh.new()
    n = int(size / step)
    for i in range(-n, n + 1):
        x = i * step
        w = .012 if i % 5 else .025
        bmesh.ops.create_cube(bm, size=1, matrix=Matrix.Translation((x, 0, .001)) @ Matrix.Diagonal((w, size, .002, 1)))
    lines = _obj('MQ_grid', bm, 'line')
    return fl, lines
