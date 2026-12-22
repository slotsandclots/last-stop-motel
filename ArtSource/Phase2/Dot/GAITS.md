# Dot (MPFB) gait numbers

Measured on the final clips in `Dot.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Walk | 17 | 30 | 0.5667 | **1.189** | 2.099 | 2.063–2.103 (0.01) | -0.0005 |
| A_IdleStaff | 120 | 30 | 4.0 | n/a | 0 | max foot slide 0.1238 | -0.0001 |
| A_Clean | 90 | 30 | 3.0 | n/a | 0 | max foot slide 0.002 | -0.0001 |

- **A_Walk** (Dot, 2.1 m/s): procedural, foot-locked heel-to-toe walk (double support, no flight) with the UAL walk upper body and the caddy. Design cycle 1.33 m over 19 frames; measured **CYCLE = 1.189 m** (median 1.191 m), natural speed 2.099 m/s, so at 2.1 m/s it plays at 1.00× (cadence 212 steps/min). Per foot {'l': 2.102, 'r': 2.096} m/s.
- A_Walk: pelvis X range [0.028, 0.028] m (first = last), head height [1.367, 1.4] m, head tilt [-3.5, -2.5]°, bag bottom [0.323, 0.364] m, loop seam 0.0 mm, lowest shoe point -0.0005 m.
- A_IdleStaff: pelvis X range [0.028, 0.028] m (first = last), head height [1.417, 1.423] m, head tilt [-8.9, -2.7]°, bag bottom [0.371, 0.396] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.
- A_Clean: pelvis X range [0.0453, 0.0626] m (first = last), head height [1.338, 1.356] m, head tilt [23.1, 43.9]°, bag bottom [0.422, 0.442] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/Dot/work/gaits.json`.
