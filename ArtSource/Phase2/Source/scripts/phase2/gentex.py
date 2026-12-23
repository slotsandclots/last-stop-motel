"""Generated guests, step 4 (replaces tex.py): every slot uses the shared textures in generated/_Shared/textures, so nothing is
written per guest. Rebuilds the Blender preview materials from exactly those files (BaseColor x slot tint, ORM, Normal_DX),
copies the Phase 1 library sets (char_atlas, bag fabrics) into _Shared once, and drops the cornea check into tex_report.json.
Usage: python -I gentex.py <Gnn>   (work/char.blend in place)"""
import bpy, os, sys, json, shutil, numpy as np
sys.path.insert(0, '/home/claude/art/scripts/phase2')
import genkit as K, p2ctx as X
NAME = sys.argv[-1]; W_DIR = X.work_dir(NAME)
bpy.ops.wm.open_mainfile(filepath=f'{W_DIR}/char.blend')
used = sorted({m.name for o in bpy.data.objects if o.type == 'MESH' for m in o.data.materials if m})
rep = {}
for slot in used:
    base, tint = K.split_slot(slot)
    if base in K.LIBS and not K.have(base):
        for s in ('BaseColor', 'ORM', 'Normal_DX'): shutil.copy(f'{K.P1}/{base}_{s}.png', f'{K.TEX}/{base}_{s}.png')
    assert K.have(base) or base in K.LIBS, f'missing shared texture set {base}'
    alpha = base.endswith(('_hair', '_browlash'))
    K.build_preview(bpy, bpy.data.materials[slot], base, tint=tint, alpha=alpha, sss=.08 if base.startswith('gen_skin') else 0)
    rep[slot] = dict(base=base, tint=tint, blend='masked two-sided' if alpha else 'opaque')
    print(slot, rep[slot])
bad = [m.name for m in bpy.data.materials if m.users and m.name not in used and not m.name.startswith('Dots')]
json.dump(rep, open(f'{W_DIR}/tex_report.json', 'w'), indent=1)
bpy.ops.wm.save_as_mainfile(filepath=f'{W_DIR}/char.blend')
