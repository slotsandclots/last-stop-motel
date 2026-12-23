# Dot (MPFB) gait numbers

Measured on the final clips in `Dot.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Walk | 19 | 30 | 0.6333 | **1.303** | 2.058 | 1.956–2.1 (0.047) | -0.0007 |
| A_IdleStaff | 226 | 30 | 7.5333 | n/a | 0 | max foot slide 0.0 | -0.0 |
| A_Clean | 90 | 30 | 3.0 | n/a | 0 | max foot slide 0.002 | -0.0001 |

- **A_Walk** (Dot, 2.1 m/s): procedural, foot-locked heel-to-toe walk (double support, no flight) with the UAL walk upper body and the caddy. Design cycle 1.33 m over 19 frames; measured **CYCLE = 1.303 m** (median 1.312 m), natural speed 2.058 m/s, so at 2.1 m/s it plays at 1.02× (cadence 193 steps/min). Per foot {'l': 2.059, 'r': 2.056} m/s.
- A_Walk: pelvis X range [0.0017, 0.035] m (first = last), head height [1.381, 1.428] m, head tilt [-2.6, -0.9]°, bag bottom [0.339, 0.391] m, loop seam 0.0 mm, lowest shoe point -0.0007 m.
- A_IdleStaff: pelvis X range [-0.1078, 0.0327] m (first = last), head height [1.391, 1.414] m, head tilt [-11.9, 4.3]°, bag bottom [0.36, 0.393] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Clean: pelvis X range [0.0453, 0.0626] m (first = last), head height [1.338, 1.356] m, head tilt [23.1, 43.9]°, bag bottom [0.422, 0.442] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/Dot/work/gaits.json`.
