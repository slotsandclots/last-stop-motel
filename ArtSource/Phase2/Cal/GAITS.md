# Cal (MPFB) gait numbers

Measured on the final clips in `Cal.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.94** | 4.008 | 4.005–4.01 (0.002) | -0.0 |
| A_Brisk | 22 | 30 | 0.7333 | **1.671** | 2.279 | 2.075–2.303 (0.052) | -0.0005 |
| A_Walk | 40 | 30 | 1.3333 | **1.455** | 1.091 | 1.018–1.179 (0.042) | -0.0 |
| A_Idle | 211 | 30 | 7.0333 | n/a | 0 | max foot slide 0.0 | -0.0 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.94 m (median per frame 2.94 m), per foot {'l': 4.008, 'r': 4.008} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.10× the authored playback rate (cadence 147–180 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.671 m.
- **A_Walk** (UAL Walk_Loop, optional slow walk): not foot-locked, so the slide speed varies a little (1.018–1.179 m/s). Best fit CYCLE = 1.455 m (median 1.45 m), natural speed 1.091 m/s. Use A_Hurry at guest speeds.
- A_Hurry: pelvis X range [0.0071, 0.0071] m (first = last), head height [1.543, 1.575] m, head tilt [1.5, 1.5]°, bag bottom [0.274, 0.316] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Brisk: pelvis X range [-0.0103, 0.0261] m (first = last), head height [1.595, 1.651] m, head tilt [-2.5, -1.1]°, bag bottom [0.324, 0.39] m, loop seam 0.0 mm, lowest shoe point -0.0005 m.
- A_Walk: pelvis X range [0.0074, 0.0074] m (first = last), head height [1.588, 1.643] m, head tilt [0.9, 2.7]°, bag bottom [0.323, 0.39] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Idle: pelvis X range [-0.045, -0.013] m (first = last), head height [1.64, 1.646] m, head tilt [-1.2, 6.7]°, bag bottom [0.387, 0.404] m, loop seam 0.0 mm, lowest shoe point -0.0 m.

Per-frame planted slide speeds are in `build/Cal/work/gaits.json`.
