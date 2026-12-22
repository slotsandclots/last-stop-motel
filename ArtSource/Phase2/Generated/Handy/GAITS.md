# Handy (MPFB) gait numbers

Measured on the final clips in `Handy.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Walk | 20 | 30 | 0.6667 | **1.406** | 2.109 | 2.1–2.128 (0.013) | -0.0 |
| A_IdleStaff | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0 | -0.0 |
| A_Fix | 48 | 30 | 1.6 | n/a | 0 | max foot slide 0.0 | -0.0001 |

- **A_Walk** (UAL Walk_Loop, optional slow walk): not foot-locked, so the slide speed varies a little (2.1–2.128 m/s). Best fit CYCLE = 1.406 m (median 1.4 m), natural speed 2.109 m/s. Use A_Hurry at guest speeds.
- A_Walk: pelvis X range [0.007, 0.007] m (first = last), head height [1.55, 1.583] m, head tilt [-0.2, 0.9]°, bag bottom [0.756, 0.8] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_IdleStaff: pelvis X range [-0.0324, -0.0303] m (first = last), head height [1.577, 1.592] m, head tilt [-1.7, 2.8]°, bag bottom [0.782, 0.8] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Fix: pelvis X range [-0.0324, -0.0303] m (first = last), head height [1.547, 1.572] m, head tilt [14.2, 20.3]°, bag bottom [1.056, 1.108] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/Handy/work/gaits.json`.
