# Dale (MPFB) gait numbers

Measured on the final clips in `Dale.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.94** | 4.009 | 4.008–4.01 (0.001) | -0.0 |
| A_Brisk | 20 | 30 | 0.6667 | **1.534** | 2.301 | 2.3–2.302 (0.001) | -0.0007 |
| A_Idle | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0024 | -0.0001 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.94 m (median per frame 2.94 m), per foot {'l': 4.009, 'r': 4.009} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.10× the authored playback rate (cadence 147–180 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.534 m.
- A_Hurry: pelvis X range [0.0066, 0.0066] m (first = last), head height [1.562, 1.593] m, head tilt [2.4, 2.4]°, bag bottom [0.222, 0.262] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Brisk: pelvis X range [0.0066, 0.0066] m (first = last), head height [1.647, 1.682] m, head tilt [-0.4, 0.6]°, bag bottom [0.301, 0.349] m, loop seam 0.0 mm, lowest shoe point -0.0007 m.
- A_Idle: pelvis X range [-0.0358, -0.0336] m (first = last), head height [1.671, 1.687] m, head tilt [-2.0, 2.5]°, bag bottom [0.326, 0.344] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/Dale/work/gaits.json`.
