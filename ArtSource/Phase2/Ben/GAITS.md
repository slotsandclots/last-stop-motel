# Ben (MPFB) gait numbers

Measured on the final clips in `Ben.blend` (same data as the FBX files). All clips are in place, 30 fps, and the last frame repeats the first. Method: every frame, a boot is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (boot vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.949** | 4.021 | 4.009–4.036 (0.012) | -0.0 |
| A_Walk | 40 | 30 | 1.3333 | **1.335** | 1.001 | 0.956–1.114 (0.034) | -0.0 |
| A_Idle | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0024 | -0.0 |

- **A_Hurry** (guests): the legs are procedural and foot-locked, so the planted foot slides back at a constant speed by construction. Measured CYCLE = 2.949 m (median per frame 2.948 m), per foot {'l': 4.021, 'r': 4.021} m/s. At the game's 3.6–4.4 m/s that is 1.22–1.49 loops/s, which is 0.90–1.09× the authored playback rate (cadence 146–179 steps/min).
- **A_Walk** (UAL Walk_Loop): the source isn't foot-locked, so the slide speed varies a little (it's slower during heel strike and toe-off, 0.956–1.114 m/s). Best fit (mean over all planted frames): CYCLE = 1.335 m; median 1.323 m. Natural speed is only 1.001 m/s. Driving it at 4 m/s would play it at 4.0× speed, so use A_Hurry for guests at 3.6–4.4 m/s and keep A_Walk for slow movement.
- Pelvis X (forward) range: Hurry [0.0047, 0.0047], Walk [0.005, 0.005], Idle [-0.0345, -0.0325] m, so no drift (first = last).
- Head height range: Hurry [1.462, 1.494], Walk [1.522, 1.574], Idle [1.534, 1.551] m. Head tilt (head bone from vertical, + = forward) range: Hurry [0.9, 0.9]°, Walk [0.2, 2.1]°, Idle [-3.5, 1.0]°.
- Bag bottom height (min–max over the loop): Idle [0.298, 0.317], Walk [0.289, 0.351], Hurry [0.226, 0.267] m.
- Loop seam (largest vertex gap between the first and last frame): Hurry 0.0 mm, Walk 0.0 mm, Idle 0.0 mm.

Per-frame planted slide speeds are in `work/gaits.json`.
