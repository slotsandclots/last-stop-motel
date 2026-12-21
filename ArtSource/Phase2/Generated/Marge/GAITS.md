# Marge (MPFB) gait numbers

Measured on the final clips in `Marge.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.944** | 4.014 | 4.009–4.024 (0.007) | -0.0001 |
| A_Brisk | 19 | 30 | 0.6333 | **1.461** | 2.307 | 2.299–2.321 (0.009) | -0.0003 |
| A_Idle | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0 | -0.0001 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.944 m (median per frame 2.94 m), per foot {'l': 4.014, 'r': 4.014} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.10× the authored playback rate (cadence 147–179 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.461 m.
- A_Hurry: pelvis X range [0.0281, 0.0281] m (first = last), head height [1.191, 1.224] m, head tilt [-1.1, -1.1]°, bag bottom [0.166, 0.206] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.
- A_Brisk: pelvis X range [0.0281, 0.0281] m (first = last), head height [1.327, 1.363] m, head tilt [-4.0, -2.9]°, bag bottom [0.301, 0.346] m, loop seam 0.0 mm, lowest shoe point -0.0003 m.
- A_Idle: pelvis X range [-0.0046, -0.0029] m (first = last), head height [1.373, 1.385] m, head tilt [-5.5, -1.0]°, bag bottom [0.347, 0.362] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/Marge/work/gaits.json`.
