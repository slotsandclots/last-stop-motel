"""Review filmstrips for A_Hurry and A_Clean: stand-in mannequin rows (from anims.blend) plus rows on the real
characters (SK_June.fbx for A_Hurry, SK_Dot.fbx for A_Clean, imported read-only, actions applied by bone name).
Run: python -I render_review.py hurry|clean|all"""
import sys, os, math
sys.path.insert(0, '/home/claude/art/scripts/anims'); sys.path.insert(0, '/home/claude/art/scripts/review_p1')
import bpy, bmesh
from mathutils import Vector, Matrix
import numpy as np
import render as R
import mannequin
import rlib
from PIL import Image

REV = '/home/claude/art/phase1/review'
BLEND = '/home/claude/art/phase1/anims/anims.blend'
TABLE = ((.25, -.20, 0.), (.75, .55, .875))          # wipe surface: top at 0.875 m


def rag_bm():
    """stand-in rag under the left palm (folded cloth ~18 x 15 cm, 8 mm thick), in rest coordinates."""
    h = Vector((.01, .45, .955)); t = Vector((.025, .495, .87)); d = (t - h).normalized()
    n = Vector((0, -1, 0)); s = d.cross(n)
    c = h + d * .075 + n * .021
    M = Matrix((list(s * .15) + [0], list(d * .17) + [0], list(n * .008) + [0], [0, 0, 0, 1])).transposed()
    M.translation = c
    bm = bmesh.new(); bmesh.ops.create_cube(bm, size=1); bmesh.ops.transform(bm, matrix=M, verts=bm.verts)
    return bm


def add_rag(arm):
    if 'rag' not in mannequin.COLS: mannequin.COLS['rag'] = (.95, .90, .81)
    o = mannequin._obj('RAG_standin', rag_bm(), 'rag'); mannequin.parent_to_bone(o, arm, 'hand_l'); return o


def table(name='TABLE'):
    m = rlib.mat('rv_table', 'B9C2C6', .5)
    return rlib.box(name, TABLE[0], TABLE[1], m)


# ------------------------------------------------------------------ mannequin rows (anims.blend)
def mannequin_rows(what):
    sc, cam = R.setup()
    A = bpy.data.actions; rows = []
    if what == 'hurry':
        R.V = 2.80 / 22
        fr = [0, 3, 5, 8, 11, 14, 16, 19]
        rows.append(('MQ side', R.render_frames(sc, cam, A['A_Hurry'], fr, 'side', slide=True)))
        rows.append(('MQ front', R.render_frames(sc, cam, A['A_Hurry'], fr, 'front', slide=True)))
    else:
        R.swap_carry('caddy'); add_rag(bpy.data.objects['Armature']); table()
        fr = [0, 4, 7, 11, 15, 19, 23, 26]        # one full stroke: hand at her left end ~f7.5, right end ~f22.5
        rows.append(('MQ 3/4', R.render_frames(sc, cam, A['A_Clean'], fr, 'q34l', ortho=2.0)))
        rows.append(('MQ side', R.render_frames(sc, cam, A['A_Clean'], fr, 'side', ortho=2.0)))
    return rows, fr


# ------------------------------------------------------------------ character rows
def char_scene(name, action):
    rlib.reset()
    with bpy.data.libraries.load(BLEND, link=False) as (src, dst):
        dst.actions = [action]
    act = dst.actions[0]
    arm, meshes = rlib.import_char(name)
    rlib.set_action(arm, act)
    rlib.interior(floor=False, wall_x=-3.0)
    fl, grid = mannequin.floor(8., .2)
    fl.data.materials[0] = rlib.mat('rv_floor', '8A6A52', .75)
    grid.data.materials[0] = rlib.mat('rv_grid', '5E4636', .75)
    rlib.light('key', 'AREA', (2.0, 1.8, 3.0), 700, (1, .84, .68), 2.5, (0, 0, 1))
    rlib.light('fill', 'AREA', (2.5, -2.4, 1.6), 380, (1, .9, .8), 2.5, (0, 0, 1))
    rlib.light('rim', 'AREA', (-1.5, -1.6, 2.6), 250, (1, .84, .66), 2.0, (0, 0, 1.2))
    rlib.render_setup((220, 380), 14)
    sc = bpy.context.scene; sc.render.threads = 4
    return sc, arm, grid


def cam_ortho(view, ortho, target):
    cam = rlib.camera((0, 0, 0), (1, 0, 0), 50, ortho=ortho); R.set_view(cam, view, ortho, target); return cam


def char_frames(sc, grid, frames, tag, slide_v=0.):
    out = []
    for f in frames:
        sc.frame_set(f)
        grid.location.x = (-slide_v * f) % .2 if slide_v else 0
        p = f'/tmp/at/frames/{tag}_{f:03d}.png'; rlib.render(p); out.append((f, p))
    return out


def char_rows(what, fr):
    rows = []
    if what == 'hurry':
        sc, arm, grid = char_scene('June', 'A_Hurry')
        v = 2.80 / 22
        cam_ortho('side', 2.1, (0, 0, .9))
        rows.append(('June side', char_frames(sc, grid, fr, 'June_side', v)))
        cam_ortho('q34', 2.1, (0, 0, .9))
        rows.append(('June 3/4', char_frames(sc, grid, fr, 'June_q34', v)))
    else:
        sc, arm, grid = char_scene('Dot', 'A_Clean')
        add_rag(arm); table()
        cam_ortho('q34l', 2.0, (0, 0, .9))
        rows.append(('Dot 3/4', char_frames(sc, grid, fr, 'Dot_q34')))
        # doorway view: 4 m away, eye height 1.6 m, 35 mm, from the front-right (the caddy side)
        d = Vector((1., -.8, 0)).normalized() * 4.0
        rlib.camera((d.x + .2, d.y + .1, 1.6), (.2, .1, .85), 35)
        row = char_frames(sc, grid, fr, 'Dot_door')
        # onion skin of the two stroke ends (f7 and f23) to show the wipe width as seen from the doorway
        a = Image.open(dict(row)[7]).convert('RGB'); b = Image.open(dict(row)[23]).convert('RGB')
        p = '/tmp/at/frames/Dot_door_onion.png'; Image.blend(a, b, .5).save(p)
        rows.append(('Dot from 4 m', row + [('7+23 overlay', p)]))
    return rows


if __name__ == '__main__':
    what = sys.argv[-1]
    for w in (('hurry', 'clean') if what == 'all' else (what,)):
        mq, fr = mannequin_rows(w)
        ch = char_rows(w, fr)
        if w == 'hurry':
            title = ('A_Hurry (guests): 22 f cycle = 2 steps = 2.80 m, in place. Floor grid slides 2.80 m/cycle: planted feet '
                     'stick to it. L heel strike f0, toe-off f7, flight f8-10; R heel strike f11, toe-off f18, flight f19-21')
            R.strip(mq + ch, f'{REV}/hurry_strip.png', title)
        else:
            title = ('A_Clean (Dot): 90 f loop, 3 back-and-forth wipes (38 cm) on a 0.875 m surface; rag = stand-in '
                     '(belongs in SK_Dot); last row = doorway view from 4 m')
            R.strip(mq + ch, f'{REV}/clean_strip.png', title)
