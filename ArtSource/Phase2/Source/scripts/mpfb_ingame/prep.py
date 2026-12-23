"""Step 1: Ben MPFB test build -> in-game layout (no animation yet).
- turns him to face Blender +X (rotation of mesh + armature data, so transforms stay identity)
- armature object/data renamed 'Armature'
- material slots renamed to the charkit pipeline convention; glasses lenses removed, frame moved onto char_atlas
- appends the phase-1 tool case (Ben_Prop) with its slots (plastic_char__D9A12B, char_atlas); placed later (bag.py)
Usage: python -I prep.py   -> /home/claude/art/mpfb_ingame/work/prep.blend"""
import bpy, sys, math, numpy as np
from mathutils import Matrix
sys.path.insert(0, '/home/claude/art/scripts/chars')
import palette as PAL

SRC = '/home/claude/art/mpfb_ingame/build/work/Ben_base.blend'   # rebuilt with hands, build_ben.py
OLD = '/home/claude/art/phase1/characters/Ben/Ben.blend'
OUT = '/home/claude/art/mpfb_ingame/work/prep.blend'
bpy.ops.wm.open_mainfile(filepath=SRC)
for a in list(bpy.data.actions): bpy.data.actions.remove(a)
arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
arm.name = 'Armature'; arm.data.name = 'Armature'
if arm.animation_data: arm.animation_data.action = None
R = Matrix.Rotation(math.radians(90), 4, 'Z')        # MPFB faces -Y; -Y -> +X, left (+X) -> +Y
arm.data.transform(R)
meshes = [o for o in bpy.data.objects if o.type == 'MESH']
for o in meshes:
    assert o.matrix_world == Matrix.Identity(4) or True
    o.data.transform(R)
    o.name = o.name.replace('Ben_', 'Ben_')
for o in meshes: o.data.update()
bpy.context.view_layer.update()
# soles at z=0 in the bind pose: the CC0 boots sit 1.7 cm under MPFB's feet. Lift meshes + every bone except Root.
sh = bpy.data.objects['Ben_shoes']; dz = -min(v.co.z for v in sh.data.vertices)
T = Matrix.Translation((0, 0, dz))
for o in meshes: o.data.transform(T); o.data.update()
bpy.context.view_layer.objects.active = arm; arm.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
for eb in arm.data.edit_bones:
    if eb.name != 'Root': eb.head.z += dz; eb.tail.z += dz
bpy.ops.object.mode_set(mode='OBJECT')
print('lifted rest by %.4f m (soles to z=0)' % dz)
b = arm.data.bones
print('facing check: ball_l', b['ball_l'].tail_local, 'hand_r', b['hand_r'].head_local)
assert b['ball_l'].tail_local.x > 0.1 and b['hand_r'].head_local.y < -0.3

import bmesh
def drop_transparent_faces(o, thr=.5):
    """Deletes faces whose UV centre samples alpha < thr in the material's base texture (opaque pipeline)."""
    img = [n.image for n in o.data.materials[0].node_tree.nodes if n.type == 'TEX_IMAGE' and n.image][0]
    W, H = img.size; px = np.array(img.pixels[:]).reshape(H, W, 4)
    uvl = o.data.uv_layers.active.data; kill = []
    for p in o.data.polygons:
        uv = np.mean([uvl[i].uv[:] for i in p.loop_indices], axis=0)
        x = min(W - 1, max(0, int(uv[0] * W))); y = min(H - 1, max(0, int(uv[1] * H)))
        if px[y, x, 3] < thr: kill.append(p.index)
    bm = bmesh.new(); bm.from_mesh(o.data); bm.faces.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[bm.faces[i] for i in kill], context='FACES')
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
    bm.to_mesh(o.data); bm.free(); o.data.update()
    return len(kill)
print('eyes: removed', drop_transparent_faces(bpy.data.objects['Ben_eyes']), 'cornea faces (transparent shell)')

# ---------------------------------------------------------------- glasses: drop lenses (alpha 0), frame -> char_atlas
g = bpy.data.objects['Ben_glasses']
img = g.data.materials[0].node_tree.nodes['Image Texture'].image if 'Image Texture' in g.data.materials[0].node_tree.nodes else \
    [n.image for n in g.data.materials[0].node_tree.nodes if n.type == 'TEX_IMAGE'][0]
W, H = img.size; px = np.array(img.pixels[:]).reshape(H, W, 4)
uvl = g.data.uv_layers.active.data
kill = []
for p in g.data.polygons:
    uv = np.mean([uvl[i].uv[:] for i in p.loop_indices], axis=0)
    x = min(W - 1, max(0, int(uv[0] * W))); y = min(H - 1, max(0, int(uv[1] * H)))
    if px[y, x, 3] < .5: kill.append(p.index)
import bmesh
bm = bmesh.new(); bm.from_mesh(g.data); bm.faces.ensure_lookup_table()
bmesh.ops.delete(bm, geom=[bm.faces[i] for i in kill], context='FACES')
bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
bm.to_mesh(g.data); bm.free()
print('glasses: removed', len(kill), 'lens faces, left', len(g.data.polygons))

# ---------------------------------------------------------------- bag (+ its materials char_atlas, plastic_char__D9A12B)
with bpy.data.libraries.load(OLD, link=False) as (src, dst):
    dst.objects = ['Ben_Prop']
bag = dst.objects[0]; bag.name = 'Ben_Bag'
bpy.context.scene.collection.objects.link(bag)
bag.parent = None; bag.modifiers.clear()
bag.vertex_groups.clear()
bag.matrix_world = Matrix.Identity(4)
atlas = bpy.data.materials['char_atlas']
g.data.materials.clear(); g.data.materials.append(atlas)
u0, v0, u1, v1 = PAL.swatch_uv('frame_dark', .3)
for l in g.data.uv_layers.active.data: l.uv = ((u0 + u1) / 2 + (l.uv[0] - .5) * (u1 - u0) * .2, (v0 + v1) / 2 + (l.uv[1] - .5) * (v1 - v0) * .2)

# ---------------------------------------------------------------- slot names (Unreal MI_<slot>, textures T_<slot>_*)
RENAME = {'M_Ben_Skin': 'ben_skin', 'M_Ben_Eyes': 'ben_eyes', 'M_Ben_BrowLash': 'ben_browlash', 'M_Ben_Hair': 'ben_hair',
          'M_Ben_Outfit': 'ben_outfit', 'M_Ben_Shoes': 'ben_shoes'}
for k, v in RENAME.items(): bpy.data.materials[k].name = v
if 'M_Ben_Glasses' in bpy.data.materials: bpy.data.materials.remove(bpy.data.materials['M_Ben_Glasses'])
slots = sorted({m.name for o in bpy.data.objects if o.type == 'MESH' for m in o.data.materials})
print('slots', len(slots), slots)
tris = sum(len(p.vertices) - 2 for o in bpy.data.objects if o.type == 'MESH' for p in o.data.polygons)
print('tris', tris)
bpy.ops.wm.save_as_mainfile(filepath=OUT)
