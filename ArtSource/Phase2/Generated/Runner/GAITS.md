# Runner (MPFB) gait numbers

Measured on the final clips in `Runner.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Walk | 20 | 30 | 0.6667 | **1.401** | 2.102 | 2.098–2.105 (0.003) | -0.0 |
| A_Carry | 20 | 30 | 0.6667 | **1.401** | 2.102 | 2.098–2.105 (0.003) | -0.0 |
| A_Cheer | 20 | 30 | 0.6667 | **1.401** | 2.102 | 2.098–2.105 (0.003) | -0.0 |
| A_IdleStaff | 60 | 30 | 2.0 | n/a | 0 | max foot slide 0.0036 | -0.0001 |
| A_Hold | 60 | 30 | 2.0 | n/a | 0 | max foot slide 0.0036 | -0.0001 |
| A_Stock | 40 | 30 | 1.3333 | n/a | 0 | max foot slide 0.0053 | -0.0001 |
| A_Phone | 60 | 30 | 2.0 | n/a | 0 | max foot slide 0.0036 | -0.0001 |

- **A_Walk** (UAL Walk_Loop, optional slow walk): not foot-locked, so the slide speed varies a little (2.098–2.105 m/s). Best fit CYCLE = 1.401 m (median 1.4 m), natural speed 2.102 m/s. Use A_Hurry at guest speeds.
- A_Walk: pelvis X range [0.0074, 0.0074] m (first = last), head height [1.66, 1.692] m, head tilt [-1.9, -0.8]°, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Carry: pelvis X range [0.0074, 0.0074] m (first = last), head height [1.66, 1.692] m, head tilt [-1.9, -0.8]°, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Cheer: pelvis X range [0.0074, 0.0074] m (first = last), head height [1.66, 1.692] m, head tilt [-1.9, -0.8]°, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_IdleStaff: pelvis X range [-0.0352, -0.033] m (first = last), head height [1.682, 1.698] m, head tilt [-3.4, 1.1]°, loop seam 0.0 mm, lowest shoe point -0.0001 m.
- A_Hold: pelvis X range [-0.0352, -0.033] m (first = last), head height [1.682, 1.698] m, head tilt [-3.4, 1.1]°, loop seam 0.0 mm, lowest shoe point -0.0001 m.
- A_Stock: pelvis X range [-0.0352, -0.033] m (first = last), head height [1.671, 1.69] m, head tilt [0.6, 5.0]°, loop seam 0.0 mm, lowest shoe point -0.0001 m.
- A_Phone: pelvis X range [-0.0352, -0.033] m (first = last), head height [1.682, 1.698] m, head tilt [-3.4, 1.1]°, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/Runner/work/gaits.json`.
