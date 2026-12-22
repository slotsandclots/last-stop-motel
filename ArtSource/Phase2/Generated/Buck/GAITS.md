# Buck (MPFB) gait numbers

Measured on the final clips in `Buck.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.95** | 4.022 | 4.009–4.045 (0.013) | -0.0002 |
| A_Brisk | 20 | 30 | 0.6667 | **1.538** | 2.307 | 2.299–2.324 (0.007) | -0.0014 |
| A_Idle | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0048 | -0.0001 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.95 m (median per frame 2.951 m), per foot {'l': 4.023, 'r': 4.022} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.89–1.09× the authored playback rate (cadence 146–179 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.538 m.
- A_Hurry: pelvis X range [0.006, 0.006] m (first = last), head height [1.473, 1.505] m, head tilt [1.2, 1.2]°, bag bottom [0.28, 0.321] m, loop seam 0.0 mm, lowest shoe point -0.0002 m.
- A_Brisk: pelvis X range [0.006, 0.006] m (first = last), head height [1.551, 1.586] m, head tilt [-1.6, -0.5]°, bag bottom [0.353, 0.4] m, loop seam 0.0 mm, lowest shoe point -0.0014 m.
- A_Idle: pelvis X range [-0.0334, -0.0314] m (first = last), head height [1.584, 1.599] m, head tilt [-3.1, 1.4]°, bag bottom [0.387, 0.404] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/Buck/work/gaits.json`.
