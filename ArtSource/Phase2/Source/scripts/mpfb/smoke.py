import bpy, sys, time, addon_utils
addon_utils.enable('bl_ext.user_default.mpfb', default_set=True)
print(bpy.context.preferences.addons.keys())
from bl_ext.user_default.mpfb.services import HumanService, LocationService, AssetService
print(LocationService.get_user_data("clothes") if hasattr(LocationService,'get_user_data') else '')
for o in list(bpy.data.objects): bpy.data.objects.remove(o)
hi = HumanService._create_default_human_info_dict()
hi['name'] = 'Ben'
hi['phenotype'].update(gender=1.0, age=0.577, muscle=0.55, weight=0.55)
hi['rig'] = 'game_engine'
hi['eyes'] = 'low-poly/low-poly.mhclo'
hi['eyebrows'] = 'eyebrow001/eyebrow001.mhclo'
hi['eyelashes'] = 'eyelashes01/eyelashes01.mhclo'
hi['hair'] = 'short02/short02.mhclo'
hi['clothes'] = ['male_casualsuit05/male_casualsuit05.mhclo', 'shoes01/shoes01.mhclo']
hi['skin_mhmat'] = 'young_caucasian_male/young_caucasian_male.mhmat'
hi['skin_material_type'] = 'ENHANCED_SSS'
s = HumanService.get_default_deserialization_settings(); s['subdiv_levels'] = 0
t = time.time()
bm = HumanService.deserialize_from_dict(hi, s)
print('built in', time.time() - t)
for o in bpy.data.objects:
    print(o.name, o.type, o.parent.name if o.parent else None, [m.type + ':' + m.name for m in o.modifiers], len(o.data.polygons) if o.type == 'MESH' else '', [s.material.name for s in o.material_slots if s.material])
bpy.ops.wm.save_as_mainfile(filepath='/home/claude/art/mpfb_test/work/smoke.blend')
