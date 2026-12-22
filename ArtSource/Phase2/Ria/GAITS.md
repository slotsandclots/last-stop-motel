# Ria (MPFB) gait numbers

Measured on the final clips in `Ria.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.944** | 4.015 | 4.009–4.025 (0.008) | -0.0001 |
| A_Brisk | 20 | 30 | 0.6667 | **1.537** | 2.306 | 2.298–2.321 (0.009) | -0.0001 |
| A_Walk | 40 | 30 | 1.3333 | **1.346** | 1.009 | 0.951–1.085 (0.034) | -0.0 |
| A_Idle | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0033 | -0.0001 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.944 m (median per frame 2.94 m), per foot {'l': 4.015, 'r': 4.015} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.10× the authored playback rate (cadence 147–179 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.537 m.
- **A_Walk** (UAL Walk_Loop, optional slow walk): not foot-locked, so the slide speed varies a little (0.951–1.085 m/s). Best fit CYCLE = 1.346 m (median 1.347 m), natural speed 1.009 m/s. Use A_Hurry at guest speeds.
- A_Hurry: pelvis X range [0.0227, 0.0227] m (first = last), head height [1.454, 1.487] m, head tilt [-0.4, -0.4]°, bag bottom [0.131, 0.171] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.
- A_Brisk: pelvis X range [0.0227, 0.0227] m (first = last), head height [1.527, 1.563] m, head tilt [-3.2, -2.2]°, bag bottom [0.203, 0.249] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.
- A_Walk: pelvis X range [0.023, 0.023] m (first = last), head height [1.513, 1.565] m, head tilt [-1.0, 0.8]°, bag bottom [0.195, 0.256] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Idle: pelvis X range [-0.0159, -0.0139] m (first = last), head height [1.562, 1.575] m, head tilt [-4.8, -0.3]°, bag bottom [0.239, 0.254] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/Ria/work/gaits.json`.
