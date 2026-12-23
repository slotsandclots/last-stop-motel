"""Re-import every SK_<Name>.fbx into an empty scene: 24 bones identical to charkit.SKELETON (names, parents,
head/tail), tris, slots, check_rig, loose verts, zero-area faces, heights. Writes review/fix1/verify.json."""
import sys; sys.path.insert(0, '/home/claude/art/scripts/fix1')
from rlib import *
import json
res = {}
for n in NAMES:
    reset(); arm, meshes = import_char(n)
    bones = {b.name: b for b in arm.data.bones}
    sk = {b[0]: b for b in C.SKELETON}
    bad = []
    if set(bones) != set(sk): bad.append(f'names differ {set(bones) ^ set(sk)}')
    for name, par, hd, tl in C.SKELETON:
        b = bones.get(name)
        if not b: continue
        if (b.parent.name if b.parent else None) != par: bad.append(f'{name} parent')
        # heads must match exactly; FBX stores no tails (the importer sets bone lengths), so compare directions
        H = b.head_local; D = (b.tail_local - H).normalized(); De = (mathutils.Vector(tl) - mathutils.Vector(hd)).normalized()
        if (H - mathutils.Vector(hd)).length > 1e-4: bad.append(f'{name} head {tuple(round(x,4) for x in H)}')
        if math.degrees(D.angle(De)) > .05: bad.append(f'{name} direction off {math.degrees(D.angle(De)):.3f} deg')
    tris = {}; slots = set(); loose = 0; zero = 0; zmax = 0; zmin = 9
    for o in meshes:
        me = o.data; me.calc_loop_triangles()
        tris[o.name] = len(me.loop_triangles)
        for sl in o.material_slots: slots.add(sl.material.name.split('.')[0])
        used = set(i for p in me.polygons for i in p.vertices); loose += len(me.vertices) - len(used)
        zero += sum(1 for p in me.polygons if p.area < 1e-10)
        for v in me.vertices:
            z = (o.matrix_world @ v.co).z; zmax = max(zmax, z); zmin = min(zmin, z)
    probs = C.check_rig(meshes, arm)
    res[n] = dict(bones=len(bones), skeleton_ok=not bad, bone_issues=bad, tris=tris, tris_total=sum(tris.values()),
                  slots=sorted(slots), n_slots=len(slots), check_rig=probs or 'OK', loose_verts=loose,
                  zero_area_faces=zero, top_z=round(zmax, 3), bottom_z=round(zmin, 4))
    print(n, res[n])
json.dump(res, open(f'{OUT}/verify.json', 'w'), indent=1)
