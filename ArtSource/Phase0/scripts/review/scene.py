"""Review scene: Room 101 + desk with ALL props at pivots, collision/contact analysis, renders.
Usage: python -I scene.py [--analyze] [--render cam1,cam2,...|all] [--samples 48] [--res 1280 720] [--test]"""
import bpy, json, math, os, sys, time
from mathutils import Vector
from mathutils.bvhtree import BVHTree
sys.path.insert(0, '/home/claude/art/scripts'); sys.path.insert(0, '/home/claude/art/scripts/lighting')
import artkit as K, lookdev as L

OUT = K.ROOT + '/review'
DIRTY = {'Room_Bed_Laundry', 'Room_TrashLiner', 'Room_SodaCan', 'Room_TakeoutCarton'}
CLEAN_ONLY = {'Room_Bed_CleanCovers'}
CHORE = {'Room_Tray'}
SLOTS = [s for s in L.ROOM_SLOTS + L.DESK_SLOTS]

def build():
    sc = L.reset_scene(); data = L.load_lights(); P = data['presets']['golden']
    L.setup_render(sc, ev100=P['ev100'], white_balance_k=P.get('white_balance_k', 6500), threads=4)
    L.setup_world(sc, 'golden', sky_lux=P['sky_lux_blender'])
    s = P['sun']; L.add_sun(sc, s['pitch'], s['yaw'], s['lux'], L.kelvin_rgb(s['color_temp_k']), s['source_angle_deg'])
    L.build_room101('golden', 'high'); L.build_desk('golden', 'high')
    by = {}
    for slot in SLOTS:
        before = set(bpy.data.objects); r = L.place_props([slot], proxies=False)
        by[slot] = [o for o in set(bpy.data.objects) - before if o.type == 'MESH']
        if r[slot] != 'fbx': print('!! slot', slot, r[slot])
    L.lamp_glow('golden', on=True)
    # review-only cameras
    L.add_camera('cam_review_shelf', (330, 190, 150), (340, 25, 105), 70)
    return sc, by

def world_bvh(objs):
    dg = bpy.context.evaluated_depsgraph_get(); vs = []; fs = []
    for o in objs:
        ev = o.evaluated_get(dg); me = ev.to_mesh(); me.calc_loop_triangles(); off = len(vs)
        vs += [o.matrix_world @ v.co for v in me.vertices]; fs += [[off + i for i in t.vertices] for t in me.loop_triangles]
        ev.to_mesh_clear()
    return BVHTree.FromPolygons(vs, fs), vs

def aabb(vs):
    return [min(v[i] for v in vs) for i in range(3)], [max(v[i] for v in vs) for i in range(3)]

def analyze(by):
    rep = {}
    T = {s: world_bvh(o) for s, o in by.items() if o}
    box = {s: aabb(v) for s, (b, v) in T.items()}
    pairs = []
    ks = list(T)
    for i, a in enumerate(ks):
        for b in ks[i+1:]:
            if {a, b} <= (DIRTY | CLEAN_ONLY) and ('Room_Bed_Laundry' in (a, b) and 'Room_Bed_CleanCovers' in (a, b)): continue
            (amn, amx), (bmn, bmx) = box[a], box[b]
            if any(amx[k] < bmn[k] or bmx[k] < amn[k] for k in range(3)): continue
            ov = T[a][0].overlap(T[b][0])
            if not ov: continue
            # penetration depth: verts of one inside the other (nearest-face normal test)
            def depth(x, y):
                bt, _ = T[y]; d = 0.0; n = 0
                for v in T[x][1]:
                    hit = bt.find_nearest(v, 0.3)
                    if hit[0] is None: continue
                    loc, nrm, _, dist = hit
                    if (v - loc).dot(nrm) < 0: d = max(d, dist); n += 1 if dist > .01 else 0
                return d, n
            da, na = depth(a, b); db, nb = depth(b, a)
            pairs.append({'a': a, 'b': b, 'tri_pairs': len(ov), 'a_in_b_cm': round(da*100, 1), 'a_verts_in_b_gt1cm': na,
                          'b_in_a_cm': round(db*100, 1), 'b_verts_in_a_gt1cm': nb})
    rep['overlaps'] = pairs
    # contact / rest heights by raycast (UE cm)
    def ray_down(slots, x, y):
        bt = [T[s][0] for s in slots if s in T]; best = None
        o = Vector(K.ue_to_bl((x, y, 400)))
        for b in bt:
            h = b.ray_cast(o, Vector((0, 0, -1)), 5)
            if h[0] is not None and (best is None or h[0].z > best): best = h[0].z
        return None if best is None else round(best * 100, 1)
    def bottom(slot):
        return round(box[slot][0][2] * 100, 1) if slot in box else None
    rest = {
     'mattress_top@bed_centre': ray_down(['Room_Bed_Frame'], 368, 317),
     'mattress_top@(330,317)': ray_down(['Room_Bed_Frame'], 330, 317),
     'covers_top@(348,317)': ray_down(['Room_Bed_CleanCovers'], 348, 317),
     'covers_bottom_cm': bottom('Room_Bed_CleanCovers'), 'laundry_bottom_cm': bottom('Room_Bed_Laundry'),
     'nightstand_top@(457,173)': ray_down(['Room_Nightstand'], 457, 173), 'lamp_base_bottom': bottom('Room_Lamp_Base'),
     'counter_top@(240,-317)': ray_down(['Lobby_Desk_Counter'], 240, -317),
    }
    for s in ['Lobby_Desk_Computer', 'Lobby_Desk_Keyboard', 'Lobby_Desk_Mouse', 'Lobby_Desk_Register', 'Lobby_Desk_Key', 'Lobby_Desk_Bell',
              'Room_TowelStack', 'Room_SoapPair', 'Room_TrashBin', 'Room_TrashLiner', 'Room_SodaCan', 'Room_TakeoutCarton', 'Lobby_Stool',
              'Room_Bed_Frame', 'Room_Nightstand', 'Room_Vanity']:
        rest[f'{s}_bottom'] = bottom(s)
    rest['key_under@(215,-328)'] = ray_down(['Lobby_Desk_Register', 'Lobby_Desk_Counter'], 215, -328)
    rest['register_top@(216,-330)'] = ray_down(['Lobby_Desk_Register'], 216, -330)
    rest['shelf_top@(310,28)'] = ray_down(['Room_TowelShelf'], 310, 28)
    rest['bin_floor_inside@(148,412)'] = ray_down(['Room_TrashBin'], 148, 412)
    # wall clearance: props vs room shell
    shell = {'front_inner_X': 10, 'back_inner_X': 496, 'side0_inner_Y': 7, 'side1_inner_Y': 453}
    wall = {}
    for s in ['Room_TV', 'Room_Clipboard', 'Room_Bed_Headboard', 'Room_WallPrint', 'Room_Vanity', 'Room_TowelShelf', 'Room_Nightstand']:
        mn, mx = box[s]; wall[s] = {'UE_X': [round(mn[0]*100, 1), round(mx[0]*100, 1)], 'UE_Y': [round(-mx[1]*100, 1), round(-mn[1]*100, 1)], 'UE_Z': [round(mn[2]*100, 1), round(mx[2]*100, 1)]}
    rep['rest'] = rest; rep['wall_bounds'] = wall; rep['shell'] = shell
    # screen plane material
    mats = set()
    for o in by['Lobby_Desk_Computer']:
        for p in o.data.polygons:
            n = (o.matrix_world.to_3x3() @ p.normal).normalized(); c = o.matrix_world @ p.center
            if n.x > .995 and abs(c.x * 100 - 236.5) < .1: mats.add(o.material_slots[p.material_index].material.name)
    rep['screen_X236.5_materials'] = sorted(mats)
    json.dump(rep, open(OUT + '/scene_analysis.json', 'w'), indent=1)
    print(json.dumps(rep, indent=1))

def set_state(by, state):
    show = set(by)
    if state == 'clean': show -= DIRTY | CHORE
    elif state == 'dirty': show -= CLEAN_ONLY | CHORE
    elif state == 'chore': show -= DIRTY
    for s, objs in by.items():
        for o in objs: o.hide_render = s not in show

def render(cam, out, res, samples):
    sc = bpy.context.scene; sc.camera = bpy.data.objects[cam]
    sc.render.resolution_x, sc.render.resolution_y = res; sc.cycles.samples = samples
    sc.render.filepath = out; t = time.time(); bpy.ops.render.render(write_still=True)
    print(f'[render] {out} {time.time()-t:.0f}s', flush=True)

if __name__ == '__main__':
    argv = sys.argv[1:]
    def arg(k, d=None, n=1):
        if k not in argv: return d
        i = argv.index(k); return argv[i+1] if n == 1 else argv[i+1:i+1+n]
    sc, by = build()
    if '--analyze' in argv: analyze(by)
    res = tuple(int(x) for x in arg('--res', ['1280', '720'], 2)); samples = int(arg('--samples', '48'))
    jobs = {'cam_room_doorway': 'clean', 'cam_bed': 'clean', 'cam_vanity': 'clean', 'cam_desk_guest': 'clean', 'cam_desk_staff': 'clean',
            'dirty_room_doorway': 'dirty', 'cam_review_shelf': 'chore'}
    r = arg('--render')
    if r:
        sel = list(jobs) if r == 'all' else r.split(',')
        for j in sel:
            st = jobs[j]; cam = 'cam_room_doorway' if j == 'dirty_room_doorway' else j
            set_state(by, st)
            render(cam, f"{OUT}/{arg('--prefix', 'review_')}{j}.png", res, samples)
    if '--save' in argv:
        set_state(by, 'clean'); bpy.ops.wm.save_as_mainfile(filepath=OUT + '/review_scene.blend')
