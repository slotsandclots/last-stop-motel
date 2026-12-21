# Clerk (MPFB) gait numbers

Measured on the final clips in `Clerk.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_IdleStaff | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0022 | -0.0001 |
| A_Serve | 72 | 30 | 2.4 | n/a | 0 | max foot slide 0.0023 | -0.0001 |
| A_Nap | 150 | 30 | 5.0 | n/a | 0 | max foot slide 0.0 | -0.0 |

- A_IdleStaff: pelvis X range [-0.0334, -0.0314] m (first = last), head height [1.541, 1.557] m, head tilt [-3.1, 1.4]°, loop seam 0.0 mm, lowest shoe point -0.0001 m.
- A_Serve: pelvis X range [-0.0334, -0.0314] m (first = last), head height [1.515, 1.542] m, head tilt [14.0, 22.0]°, loop seam 0.0 mm, lowest shoe point -0.0001 m.
- A_Nap: pelvis X range [-0.0316, -0.0316] m (first = last), head height [1.427, 1.454] m, head tilt [58.9, 60.8]°, loop seam 0.0 mm, lowest shoe point -0.0 m.

Per-frame planted slide speeds are in `build/Clerk/work/gaits.json`.
