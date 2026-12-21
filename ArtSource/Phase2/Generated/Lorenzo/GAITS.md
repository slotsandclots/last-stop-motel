# Lorenzo (MPFB) gait numbers

Measured on the final clips in `Lorenzo.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.94** | 4.009 | 4.008–4.011 (0.001) | -0.0 |
| A_Brisk | 20 | 30 | 0.6667 | **1.534** | 2.301 | 2.3–2.302 (0.001) | -0.0004 |
| A_Idle | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0032 | -0.0001 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.94 m (median per frame 2.94 m), per foot {'l': 4.009, 'r': 4.009} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.10× the authored playback rate (cadence 147–180 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.534 m.
- A_Hurry: pelvis X range [0.0075, 0.0075] m (first = last), head height [1.583, 1.615] m, head tilt [2.1, 2.1]°, bag bottom [0.407, 0.449] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Brisk: pelvis X range [0.0075, 0.0075] m (first = last), head height [1.667, 1.703] m, head tilt [-0.7, 0.3]°, bag bottom [0.487, 0.536] m, loop seam 0.0 mm, lowest shoe point -0.0004 m.
- A_Idle: pelvis X range [-0.0357, -0.0334] m (first = last), head height [1.692, 1.708] m, head tilt [-2.3, 2.2]°, bag bottom [0.512, 0.532] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/Lorenzo/work/gaits.json`.
