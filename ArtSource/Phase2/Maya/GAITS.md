# Maya (MPFB) gait numbers

Measured on the final clips in `Maya.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.942** | 4.011 | 4.009–4.016 (0.003) | -0.0002 |
| A_Brisk | 16 | 30 | 0.5333 | **1.228** | 2.302 | 2.3–2.305 (0.002) | -0.0011 |
| A_Walk | 40 | 30 | 1.3333 | **1.15** | 0.862 | 0.165–1.16 (0.17) | -0.0 |
| A_Idle | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0034 | -0.0001 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.942 m (median per frame 2.941 m), per foot {'l': 4.012, 'r': 4.011} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.10× the authored playback rate (cadence 147–179 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.228 m.
- **A_Walk** (UAL Walk_Loop, optional slow walk): not foot-locked, so the slide speed varies a little (0.165–1.16 m/s). Best fit CYCLE = 1.15 m (median 1.165 m), natural speed 0.862 m/s. Use A_Hurry at guest speeds.
- A_Hurry: pelvis X range [0.0228, 0.0228] m (first = last), head height [1.296, 1.329] m, head tilt [-2.3, -2.3]°, bag bottom [0.102, 0.142] m, loop seam 0.0 mm, lowest shoe point -0.0002 m.
- A_Brisk: pelvis X range [0.0228, 0.0228] m (first = last), head height [1.41, 1.445] m, head tilt [-5.2, -4.1]°, bag bottom [0.215, 0.26] m, loop seam 0.0 mm, lowest shoe point -0.0011 m.
- A_Walk: pelvis X range [0.023, 0.023] m (first = last), head height [1.409, 1.456] m, head tilt [-3.0, -1.1]°, bag bottom [0.22, 0.275] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Idle: pelvis X range [-0.012, -0.0102] m (first = last), head height [1.452, 1.463] m, head tilt [-6.7, -2.2]°, bag bottom [0.258, 0.272] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/Maya/work/gaits.json`.
