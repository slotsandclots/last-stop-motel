"""Final beauty renders after the review fixes (Phase 0). Cycles CPU, denoised, AgX.
Usage: python -I final.py --jobs room101_doorway_clean,desk_staff [--res 1600 900] [--samples 64] [--out DIR] [--threads 4]
Jobs pick their own camera, prop state and lighting preset; jobs of one preset share one scene build."""
import bpy, os, sys, time
sys.path.insert(0, '/home/claude/art/scripts'); sys.path.insert(0, '/home/claude/art/scripts/lighting'); sys.path.insert(0, '/home/claude/art/scripts/review')
import artkit as K, lookdev as L, scene as S

JOBS = {  # name: (camera, state, preset)
    'room101_doorway_clean': ('cam_room_doorway', 'clean', 'golden'),
    'room101_doorway_dirty': ('cam_room_doorway', 'dirty', 'golden'),
    'room101_bed': ('cam_bed', 'clean', 'golden'),
    'room101_vanity': ('cam_vanity', 'clean', 'golden'),
    'desk_guest': ('cam_desk_guest', 'clean', 'golden'),
    'desk_staff': ('cam_desk_staff', 'clean', 'golden'),
    'room101_front_wall_dirty': ('cam_review_front', 'dirty', 'golden'),
    'room101_shelf_chore': ('cam_review_shelf', 'chore', 'golden'),
    'room101_night': ('cam_room_doorway', 'clean', 'night'),
}

def build(preset, threads):
    sc = L.reset_scene(); P = L.load_lights()['presets'][preset]
    L.setup_render(sc, ev100=P.get('interior_ev100', P['ev100']),
                   white_balance_k=P.get('interior_white_balance_k', P.get('white_balance_k', 6500)), threads=threads)
    L.setup_world(sc, preset, sky_lux=P['sky_lux_blender'])
    s = P['sun']
    if s['lux'] > 0: L.add_sun(sc, s['pitch'], s['yaw'], s['lux'], L.kelvin_rgb(s['color_temp_k']), s['source_angle_deg'])
    m = P.get('moon')
    if m: L.add_sun(sc, m['pitch'], m['yaw'], m['lux'], L.kelvin_rgb(m['color_temp_k']), 0.5, 'LK_Moon')
    L.build_room101(preset, 'high'); L.build_desk(preset, 'high')
    by = {}
    for slot in S.SLOTS:
        before = set(bpy.data.objects); L.place_props([slot], proxies=False)
        by[slot] = [o for o in set(bpy.data.objects) - before if o.type == 'MESH']
    L.lamp_glow(preset, on=True)
    L.add_camera('cam_review_shelf', (330, 190, 150), (340, 25, 105), 70)
    L.add_camera('cam_review_front', (300, 200, 165), (20, 330, 60), 90)
    return sc, by

if __name__ == '__main__':
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    def arg(k, d=None, n=1):
        if k not in argv: return d
        i = argv.index(k); return argv[i + 1] if n == 1 else argv[i + 1:i + 1 + n]
    jobs = arg('--jobs', ','.join(JOBS)).split(',')
    res = tuple(int(x) for x in arg('--res', ['1600', '900'], 2)); samples = int(arg('--samples', '64'))
    out = arg('--out', K.ROOT + '/final'); os.makedirs(out, exist_ok=True); threads = int(arg('--threads', '4'))
    for preset in ('golden', 'night'):
        mine = [j for j in jobs if JOBS[j][2] == preset]
        if not mine: continue
        sc, by = build(preset, threads)
        for j in mine:
            cam, state, _ = JOBS[j]; S.set_state(by, state)
            S.render(cam, f'{out}/{arg("--prefix", "")}{j}.png', res, samples)
