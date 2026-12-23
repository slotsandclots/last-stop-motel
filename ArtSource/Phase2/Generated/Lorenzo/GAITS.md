# Lorenzo (MPFB) gait numbers

Measured on the final clips in `Lorenzo.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.94** | 4.009 | 4.008–4.011 (0.001) | 0.0 |
| A_Brisk | 20 | 30 | 0.6667 | **1.476** | 2.214 | 1.531–2.3 (0.212) | -0.0002 |
| A_Idle | 211 | 30 | 7.0333 | n/a | 0 | max foot slide 0.0 | -0.0 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.94 m (median per frame 2.94 m), per foot {'l': 4.009, 'r': 4.009} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.10× the authored playback rate (cadence 147–180 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.476 m.
- A_Hurry: pelvis X range [0.0073, 0.0073] m (first = last), head height [1.582, 1.614] m, head tilt [2.1, 2.1]°, bag bottom [0.41, 0.451] m, loop seam 0.0 mm, lowest shoe point 0.0 m.
- A_Brisk: pelvis X range [-0.0105, 0.0148] m (first = last), head height [1.651, 1.701] m, head tilt [-0.7, 1.1]°, bag bottom [0.482, 0.544] m, loop seam 0.0 mm, lowest shoe point -0.0002 m.
- A_Idle: pelvis X range [-0.0403, -0.0102] m (first = last), head height [1.695, 1.705] m, head tilt [-3.3, 7.1]°, bag bottom [0.519, 0.552] m, loop seam 0.0 mm, lowest shoe point -0.0 m.

Per-frame planted slide speeds are in `build/Lorenzo/work/gaits.json`.
