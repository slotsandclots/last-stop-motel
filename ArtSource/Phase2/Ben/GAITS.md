# Ben (MPFB) gait numbers

Measured on the final clips in `Ben.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.949** | 4.021 | 4.009–4.036 (0.012) | -0.0 |
| A_Brisk | 20 | 30 | 0.6667 | **1.539** | 2.308 | 2.298–2.329 (0.012) | -0.0 |
| A_Walk | 40 | 30 | 1.3333 | **1.335** | 1.001 | 0.956–1.114 (0.034) | -0.0 |
| A_Idle | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0041 | -0.0 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.949 m (median per frame 2.948 m), per foot {'l': 4.021, 'r': 4.021} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.09× the authored playback rate (cadence 146–179 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.539 m.
- **A_Walk** (UAL Walk_Loop, optional slow walk): not foot-locked, so the slide speed varies a little (0.956–1.114 m/s). Best fit CYCLE = 1.335 m (median 1.323 m), natural speed 1.001 m/s. Use A_Hurry at guest speeds.
- A_Hurry: pelvis X range [0.0047, 0.0047] m (first = last), head height [1.462, 1.494] m, head tilt [0.9, 0.9]°, bag bottom [0.199, 0.24] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Brisk: pelvis X range [0.0047, 0.0047] m (first = last), head height [1.541, 1.577] m, head tilt [-2.0, -0.9]°, bag bottom [0.273, 0.321] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Walk: pelvis X range [0.005, 0.005] m (first = last), head height [1.522, 1.574] m, head tilt [0.2, 2.1]°, bag bottom [0.262, 0.324] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Idle: pelvis X range [-0.0345, -0.0325] m (first = last), head height [1.569, 1.584] m, head tilt [-3.5, 1.0]°, bag bottom [0.301, 0.319] m, loop seam 0.0 mm, lowest shoe point -0.0 m.

Per-frame planted slide speeds are in `build/Ben/work/gaits.json`.
