"""Fix 2 budget check on the exported FBXs: tris <= 20k, material slots <= 6, bones identical to charkit.SKELETON
(names, parents, head positions), check_rig from stats.json.   python -I verify_budgets.py [Name ...]"""
import sys, json
sys.path.insert(0, '/home/claude/art/scripts')
import bpy
import numpy as np
import charkit as C

CAST = ['June', 'Ben', 'Maya', 'Ria', 'Cal', 'Sam', 'Dot']
names = sys.argv[1:] or CAST
ok_all = True
for n in names:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=f'{C.CH}/{n}/SK_{n}.fbx')
    meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    arms = [o for o in bpy.context.scene.objects if o.type == 'ARMATURE']
    tris = sum(sum(len(p.vertices) - 2 for p in o.data.polygons) for o in meshes)
    slots = sorted({s.material.name.split('.')[0] for o in meshes for s in o.material_slots if s.material})
    arm = arms[0]; M = np.array(arm.matrix_world)
    bones = {b.name: (b.parent.name if b.parent else None, M[:3, :3] @ np.array(b.head_local) + M[:3, 3]) for b in arm.data.bones}
    sc = 100.0 if max(abs(v[1][2]) for v in bones.values()) > 10 else 1.0
    probs = []
    if set(bones) != set(C.BONES): probs.append(f'bone set differs: {set(bones) ^ set(C.BONES)}')
    for bn, par, h, t in C.SKELETON:
        if bn not in bones: continue
        if bones[bn][0] != par: probs.append(f'{bn} parent {bones[bn][0]} != {par}')
        if np.linalg.norm(bones[bn][1] / sc - np.array(h)) > 1e-3: probs.append(f'{bn} head {bones[bn][1] / sc} != {h}')
    st = json.load(open(f'{C.CH}/{n}/stats.json'))
    ok = tris <= 20000 and len(slots) <= 6 and not probs and st['check_rig'] == 'OK'
    ok_all &= ok
    print(f"{n:5s} tris={tris} slots={len(slots)} bones={len(bones)} skeleton={'identical' if not probs else probs} "
          f"check_rig={st['check_rig']} -> {'OK' if ok else 'FAIL'}")
print('ALL OK' if ok_all else 'SOME FAIL')
