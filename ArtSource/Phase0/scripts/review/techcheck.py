"""Independent review: re-import every FBX, check pivot, fit, hard surfaces, tris, materials, UVs.
Writes phase0/review/techcheck.json and prints a table."""
import bpy, bmesh, json, math, os, sys
from mathutils import Vector
from collections import defaultdict
sys.path.insert(0, '/home/claude/art/scripts'); import artkit as K

UNIQUE = {'print_desert', 'clipboard_sheet', 'ledger_page', 'keytag_101', 'soda_label', 'takeout_print', 'plaque_front_desk', 'screen_tv'}
OUT = K.ROOT + '/review'
_argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT_JSON = _argv[0] if _argv else OUT + '/techcheck.json'
res = {}

def import_slot(slot):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    f = f'{K.ROOT}/props/{slot}/SM_{slot}.fbx'
    bpy.ops.import_scene.fbx(filepath=f, use_custom_normals=True)
    return [o for o in bpy.data.objects]

def plane_stats(objs, nrm, tol=0.995):
    """area-weighted histogram of face planes whose normal ~ nrm, in pivot-local Blender metres."""
    h = defaultdict(float); ext = {}
    ax = max(range(3), key=lambda i: abs(nrm[i]))
    for o in objs:
        if o.type != 'MESH': continue
        M = o.matrix_world; R = M.to_3x3()
        for p in o.data.polygons:
            n = (R @ p.normal).normalized()
            if n.dot(Vector(nrm)) < tol: continue
            c = M @ p.center; key = round(c[ax], 3)
            h[key] += p.area * abs(R.determinant()) ** (2/3)
            vs = [M @ o.data.vertices[v].co for v in p.vertices]
            e = ext.setdefault(key, [[1e9]*3, [-1e9]*3])
            for v in vs:
                for i in range(3): e[0][i] = min(e[0][i], v[i]); e[1][i] = max(e[1][i], v[i])
    return h, ext

def ue_cm(v_bl):  # Blender local m -> UE cm offset (for axis)
    return (v_bl[0]*100, -v_bl[1]*100, v_bl[2]*100)

for slot in K.SPEC:
    r = {}; res[slot] = r
    try:
        objs = import_slot(slot)
    except Exception as e:
        r['import'] = f'FAIL {e}'; continue
    meshes = [o for o in objs if o.type == 'MESH']
    r['import'] = 'ok'; r['objects'] = [(o.name, o.type, [round(x, 4) for x in o.location], [round(x, 4) for x in o.rotation_euler], [round(x, 4) for x in o.scale], o.parent.name if o.parent else None) for o in objs]
    roots = [o for o in objs if o.parent is None]
    r['root_at_origin'] = all(o.location.length < 1e-4 for o in roots)
    # union bounds (pivot-local)
    dg = bpy.context.evaluated_depsgraph_get(); pts = []
    for o in meshes:
        pts += [o.matrix_world @ Vector(c) for c in o.bound_box]
    mn = [min(p[i] for p in pts) for i in range(3)]; mx = [max(p[i] for p in pts) for i in range(3)]
    lo, hi = K.fit_box_local(slot)
    over = [max(lo[i]-mn[i], mx[i]-hi[i]) for i in range(3)]
    fill = [(mx[i]-mn[i]) / (hi[i]-lo[i]) for i in range(3)]
    r['fit_overflow_cm'] = round(max(over)*100, 1); r['fit_overflow_axis_cm'] = [round(v*100, 1) for v in over]
    r['fill'] = [round(v, 2) for v in fill]
    r['bounds_ue_min'] = [round(v, 1) for v in (mn[0]*100, -mx[1]*100, mn[2]*100)]
    r['bounds_ue_max'] = [round(v, 1) for v in (mx[0]*100, -mn[1]*100, mx[2]*100)]
    r['check_fit_per_obj'] = {o.name: K.check_fit(o, slot) for o in meshes}
    # tris, materials, UVs
    tris = 0; mats = set(); uvissues = []; uvratio = defaultdict(lambda: [0.0, 0.0]); uvbounds = {}
    smooth = 0; nfaces = 0; ngons = 0; nonmanifold = 0
    for o in meshes:
        me = o.data; me.calc_loop_triangles(); tris += len(me.loop_triangles)
        S = abs(o.matrix_world.to_3x3().determinant()) ** (2/3)
        if not me.uv_layers: uvissues.append(f'{o.name}: no UV'); continue
        uv = me.uv_layers[0].data
        for p in me.polygons:
            nfaces += 1; smooth += p.use_smooth
            mname = me.materials[p.material_index].name.split('.')[0] if me.materials and me.materials[p.material_index] else 'NONE'
            mats.add(mname)
            us = [uv[li].uv for li in p.loop_indices]
            a = 0.0
            for i in range(1, len(us)-1):
                a += abs((us[i]-us[0]).cross(us[i+1]-us[0])) / 2
            uvratio[mname][0] += a; uvratio[mname][1] += p.area * S
            b = uvbounds.setdefault(mname, [1e9, 1e9, -1e9, -1e9])
            for u in us: b[0] = min(b[0], u.x); b[1] = min(b[1], u.y); b[2] = max(b[2], u.x); b[3] = max(b[3], u.y)
    r['tris'] = tris; r['materials'] = sorted(mats)
    r['bad_materials'] = sorted(m for m in mats if m not in K.MATERIALS)
    r['uv_issues'] = uvissues
    r['uv_density'] = {m: round(v[0]/v[1], 2) if v[1] else None for m, v in uvratio.items()}  # ~1.0 expected for tiling
    r['uv_bounds'] = {m: [round(x, 2) for x in b] for m, b in uvbounds.items()}
    r['smooth_frac'] = round(smooth / max(1, nfaces), 2)
    r['n_uv_layers'] = [len(o.data.uv_layers) for o in meshes]

# ---- hard surfaces (re-import each, measure planes in UE cm)
def hs(slot):
    objs = import_slot(slot); piv = K.SPEC[slot]['pivot']; return objs, piv
out = {}
objs, piv = hs('Room_Vanity')
h, ext = plane_stats(objs, (0, 0, 1))
cands = sorted(((piv[2] + z*100, a) for z, a in h.items() if 0.3 < (piv[2] + z*100)/100 < 1.2), key=lambda t: -t[1])[:4]
out['vanity_up_planes_Z_cm_area_m2'] = [(round(z, 2), round(a, 4)) for z, a in cands]
h, ext = plane_stats(objs, (-1, 0, 0))
out['vanity_-X_planes_X_cm'] = sorted([(round(piv[0] + x*100, 2), round(a, 4)) for x, a in h.items()], key=lambda t: -t[1])[:5]
objs, piv = hs('Room_Vanity_Mirror')
h, ext = plane_stats(objs, (-1, 0, 0))
mm = []
for x, a in sorted(h.items(), key=lambda t: -t[1])[:3]:
    e = ext[x]
    mm.append({'X': round(piv[0] + x*100, 2), 'area_m2': round(a, 4), 'Y': [round(piv[1] - e[1][1]*100, 1), round(piv[1] - e[0][1]*100, 1)], 'Z': [round(piv[2] + e[0][2]*100, 1), round(piv[2] + e[1][2]*100, 1)]})
out['mirror_-X_planes'] = mm
h, _ = plane_stats(objs, (1, 0, 0)); out['mirror_+X_planes_X'] = sorted([round(piv[0] + x*100, 2) for x in h])[:5]
objs, piv = hs('Room_TowelShelf')
h, ext = plane_stats(objs, (0, 0, 1))
out['shelf_up_planes_Z_cm_area'] = sorted([(round(piv[2] + z*100, 2), round(a, 4)) for z, a in h.items() if a > 0.01], key=lambda t: t[0])
objs, piv = hs('Lobby_Desk_Counter')
h, ext = plane_stats(objs, (0, 0, 1))
out['desk_up_planes_Z_cm_area'] = sorted([(round(piv[2] + z*100, 2), round(a, 4)) for z, a in h.items() if a > 0.01], key=lambda t: -t[1])[:5]
objs, piv = hs('Lobby_Desk_Computer')
h, ext = plane_stats(objs, (1, 0, 0))
sc = []
for x, a in sorted(h.items(), key=lambda t: -t[1])[:4]:
    e = ext[x]
    mats = set()
    sc.append({'X': round(piv[0] + x*100, 2), 'area_m2': round(a, 4), 'Y': [round(piv[1] - e[1][1]*100, 1), round(piv[1] - e[0][1]*100, 1)], 'Z': [round(piv[2] + e[0][2]*100, 1), round(piv[2] + e[1][2]*100, 1)]})
out['screen_+X_planes'] = sc
# which material is the screen plane?
for o in objs:
    if o.type != 'MESH': continue
    for p in o.data.polygons:
        n = (o.matrix_world.to_3x3() @ p.normal).normalized()
        if n.x > .995 and abs(piv[0] + (o.matrix_world @ p.center).x*100 - sc[0]['X']) < .05:
            out.setdefault('screen_plane_materials', set()).add(o.data.materials[p.material_index].name)
out['screen_plane_materials'] = sorted(out.get('screen_plane_materials', []))
# Nightstand top and bed mattress top
objs, piv = hs('Room_Nightstand'); h, _ = plane_stats(objs, (0, 0, 1))
out['nightstand_top_Z'] = sorted([(round(piv[2] + z*100, 2), round(a, 4)) for z, a in h.items()], key=lambda t: -t[1])[:3]
objs, piv = hs('Room_Bed_Frame'); h, _ = plane_stats(objs, (0, 0, 1), tol=.98)
out['bed_top_Z'] = sorted([(round(piv[2] + z*100, 2), round(a, 4)) for z, a in h.items()], key=lambda t: -t[1])[:3]
# TV wall reach (review P1-1): front wall inner face is UE X 10
objs, piv = hs('Room_TV')
out['tv_back_X_cm'] = round(piv[0] + min((o.matrix_world @ v.co).x for o in objs if o.type == 'MESH' for v in o.data.vertices) * 100, 2)
res['_hard_surfaces'] = out
json.dump(res, open(OUT_JSON, 'w'), indent=1, default=str)
print('\n==== SUMMARY')
for s, r in res.items():
    if s.startswith('_'): continue
    print(f"{s:24s} imp={r.get('import')} root0={r.get('root_at_origin')} over={r.get('fit_overflow_cm')}cm fill={r.get('fill')} tris={r.get('tris')} bad={r.get('bad_materials')} uv={r.get('uv_issues')} n={len(r.get('objects',[]))}")
print(json.dumps(out, indent=1, default=str))
