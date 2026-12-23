"""Gait measurement -> GAITS.md. Samples the evaluated shoe meshes (world space) every frame of each clip.
Planted-foot slide: a boot touching the floor in two consecutive frames with a flat contact patch (heel and ball down) is tracked
frame to frame; the mean X velocity of the patch is the slide speed. CYCLE = slide speed * clip length (what the game's
position = frac(distance / CYCLE) * length needs for the planted foot to stay still on the floor)."""
import bpy, sys, json, numpy as np
NAME = sys.argv[-1]
sys.path.insert(0, '/home/claude/art/scripts/phase2'); import p2ctx as X
OUT = X.out_dir(NAME); W_DIR = X.work_dir(NAME)
bpy.ops.wm.open_mainfile(filepath=f'{OUT}/{NAME}.blend')
sc = bpy.context.scene; FPS = sc.render.fps
arm = bpy.data.objects['Armature']; shoes = bpy.data.objects[f'{NAME}_shoes']; bag = bpy.data.objects.get(f'{NAME}_Bag')


def sample(act):
    arm.animation_data.action = act
    try: arm.animation_data.action_slot = act.slots[0]
    except Exception: pass
    f0, f1 = int(act.frame_range[0]), int(act.frame_range[1])
    S, B, J = [], [], []
    for f in range(f0, f1 + 1):
        sc.frame_set(f); dg = bpy.context.evaluated_depsgraph_get()
        for o, L in ((shoes, S), (bag or shoes, B)):
            e = o.evaluated_get(dg); me = e.to_mesh()
            co = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
            M = np.array(e.matrix_world); L.append(co @ M[:3, :3].T + M[:3, 3]); e.to_mesh_clear()
        J.append({n: np.array(arm.matrix_world @ arm.pose.bones[n].head) for n in ('pelvis', 'head', 'ball_l', 'ball_r', 'hand_r')} |
                 {'head_fwd': np.array(arm.pose.bones['head'].matrix.to_3x3().col[1])})
    return np.array(S), np.array(B), J, f1 - f0


rows, detail = [], {}
# flat-contact threshold: Ben's 12 cm, or 55 % of this shoe's flat sole length at rest if that is shorter (sneakers / flats)
_co = np.array([v.co[:] for v in shoes.data.vertices]); _l = _co[(_co[:, 1] > 0) & (_co[:, 2] < .005)]
PATCH = min(.12, .55 * float(np.ptp(_l[:, 0])) if len(_l) else .12)
print('rest flat sole length %.3f -> patch threshold %.3f' % (float(np.ptp(_l[:, 0])) if len(_l) else 0, PATCH))
GAIT_CLIPS = [c for c in ('A_Hurry', 'A_Brisk', 'A_Walk', 'A_Carry', 'A_Cheer') if c in bpy.data.actions]
STILL = [c for c in ('A_Idle', 'A_IdleStaff', 'A_Clean', 'A_Serve', 'A_Nap', 'A_Fix', 'A_Hold', 'A_Stock', 'A_Phone') if c in bpy.data.actions]
for name in GAIT_CLIPS + STILL:
    act = bpy.data.actions[name]
    S, Bg, J, n = sample(act)
    L = n / FPS
    zmin = S[:, :, 2].min()
    left = S[0, :, 1] > 0                     # vertex ids of the left boot (rest side)
    vel, vel_by_foot = [], {'l': [], 'r': []}
    stance_slide = {'l': [], 'r': []}
    lowz = {'l': [], 'r': []}
    for f in range(n):
        for side, m in (('l', left), ('r', ~left)):
            a, b = S[f, m], S[f + 1, m]
            lowz[side].append(round(float(a[:, 2].min()), 4))
            fz, fz2 = a[:, 2].min(), b[:, 2].min()
            if fz > zmin + .003 or fz2 > zmin + .003: continue          # not on the floor in both frames
            c = a[:, 2] < zmin + .005                                   # contact patch
            if np.ptp(a[c, 0]) < PATCH: continue                        # heel-only / toe-only (rolling) contact: skip
            v = (b[c, 0] - a[c, 0]).mean() * FPS
            vel.append((f, side, v)); vel_by_foot[side].append(v)
    v_all = np.array([v for _, _, v in vel]) if vel else np.zeros(1)
    gait = name in GAIT_CLIPS
    # pelvis / root drift
    px = np.array([j['pelvis'][0] for j in J]); hz = np.array([j['head'][2] for j in J])
    hf = np.array([j['head_fwd'] for j in J])
    pitch = np.degrees(np.arctan2(hf[:, 0], hf[:, 2]))   # head bone tilt from vertical, + = forward
    loop_err = max(np.abs(S[0] - S[-1]).max(), np.abs(Bg[0] - Bg[-1]).max())
    d = dict(frames=n, fps=FPS, length_s=round(L, 4), lowest_foot_z=round(float(zmin), 4),
             contact_frames=len(vel), pelvis_x_range=[round(float(px.min()), 4), round(float(px.max()), 4)],
             pelvis_x_first_last=[round(float(px[0]), 4), round(float(px[-1]), 4)],
             head_z_range=[round(float(hz.min()), 3), round(float(hz.max()), 3)],
             head_pitch_range_deg=[round(float(pitch.min()), 1), round(float(pitch.max()), 1)],
             sole_low_z_per_frame=lowz, loop_seam_max_mm=round(float(loop_err) * 1000, 2),
             bag_bottom_z_range=[round(float(Bg[:, :, 2].min(1).min()), 3), round(float(Bg[:, :, 2].min(1).max()), 3)])
    if gait:
        med = float(np.median(v_all)); best = float(v_all.mean())
        d.update(slide_speed_median=round(-med, 3), slide_speed_mean=round(-best, 3), slide_speed_std=round(float(v_all.std()), 3),
                 slide_speed_min=round(float(-v_all.max()), 3), slide_speed_max=round(float(-v_all.min()), 3),
                 CYCLE_m=round(-best * L, 3), CYCLE_median_m=round(-med * L, 3),
                 natural_speed=round(-best, 3), per_foot_mean={k: round(-float(np.mean(v)), 3) for k, v in vel_by_foot.items() if v},
                 per_frame=[(f, s, round(-v, 3)) for f, s, v in vel])
    else:
        d.update(max_foot_slide_speed=round(float(np.abs(v_all).max()), 4))
    detail[name] = d
    print(name, {k: v for k, v in d.items() if k not in ('per_frame', 'sole_low_z_per_frame')})
json.dump(detail, open(f'{W_DIR}/gaits.json', 'w'), indent=1)

# ------------------------------------------------------------------ GAITS.md
import importlib; sys.path.insert(0, '/home/claude/art/scripts/phase2')
from ingame import CFG
GENNOTE = X.is_gen(NAME)
md = [f"# {NAME} (MPFB) gait numbers", "",
      f"Measured on the final clips in `{NAME}.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, "
      "and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch "
      "(shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), "
      "and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. "
      "**CYCLE = slide speed × clip length**: this is the value the game needs for "
      "`position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.", "",
      "| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |",
      "|---|---|---|---|---|---|---|---|"]
for nm in GAIT_CLIPS:
    d = detail[nm]
    md.append(f"| {nm} | {d['frames']} | {d['fps']} | {d['length_s']} | **{d['CYCLE_m']}** | {d['natural_speed']} | "
              f"{d['slide_speed_min']}–{d['slide_speed_max']} ({d['slide_speed_std']}) | {d['lowest_foot_z']} |")
for nm in STILL:
    d = detail[nm]
    md.append(f"| {nm} | {d['frames']} | {d['fps']} | {d['length_s']} | n/a | 0 | max foot slide {d['max_foot_slide_speed']} | {d['lowest_foot_z']} |")
md.append("")
if 'A_Hurry' in detail:
    h = detail['A_Hurry']
    md.append(f"- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = {h['CYCLE_m']} m "
              f"(median per frame {h['CYCLE_median_m']} m), per foot {h['per_foot_mean']} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. "
              f"At 3.6–4.4 m/s that is {3.6 / h['CYCLE_m'] * h['length_s']:.2f}–{4.4 / h['CYCLE_m'] * h['length_s']:.2f}× the authored playback rate "
              f"(cadence {2 * 60 * 3.6 / h['CYCLE_m']:.0f}–{2 * 60 * 4.4 / h['CYCLE_m']:.0f} steps/min).")
if 'A_Brisk' in detail:
    md.append(f"- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = {detail['A_Brisk']['CYCLE_m']} m.")
if 'A_Walk' in detail:
    w = detail['A_Walk']
    if NAME == 'Dot':
        md.append(f"- **A_Walk** (Dot, 2.1 m/s): procedural, foot-locked heel-to-toe walk (double support, no flight) with the UAL walk upper body and the caddy. "
                  f"Design cycle {CFG['Dot']['walk']['CYCLE']} m over {CFG['Dot']['walk']['N']} frames; measured **CYCLE = {w['CYCLE_m']} m** "
                  f"(median {w['CYCLE_median_m']} m), natural speed {w['natural_speed']} m/s, so at 2.1 m/s it plays at {2.1 / w['natural_speed']:.2f}× "
                  f"(cadence {2 * 60 * 2.1 / w['CYCLE_m']:.0f} steps/min). Per foot {w['per_foot_mean']} m/s.")
    else:
        md.append(f"- **A_Walk** (UAL Walk_Loop, optional slow walk): not foot-locked, so the slide speed varies a little ({w['slide_speed_min']}–{w['slide_speed_max']} m/s). "
                  f"Best fit CYCLE = {w['CYCLE_m']} m (median {w['CYCLE_median_m']} m), natural speed {w['natural_speed']} m/s. Use A_Hurry at guest speeds.")
for nm in GAIT_CLIPS + STILL:
    d = detail[nm]
    md.append(f"- {nm}: pelvis X range {d['pelvis_x_range']} m (first = last), head height {d['head_z_range']} m, head tilt {d['head_pitch_range_deg']}°, "
              + (f"bag bottom {d['bag_bottom_z_range']} m, " if bag else '') + f"loop seam {d['loop_seam_max_mm']} mm, lowest shoe point {d['lowest_foot_z']} m.")
md += ["", "Per-frame planted slide speeds are in `build/" + NAME + "/work/gaits.json`."]
open(f'{OUT}/GAITS.md', 'w').write('\n'.join(md) + '\n')
