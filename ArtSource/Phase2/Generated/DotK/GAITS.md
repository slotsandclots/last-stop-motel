# DotK (MPFB) gait numbers

Measured on the final clips in `DotK.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.943** | 4.013 | 4.009–4.021 (0.006) | -0.0001 |
| A_Brisk | 18 | 30 | 0.6 | **1.383** | 2.304 | 2.299–2.314 (0.007) | -0.0001 |
| A_Idle | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0 | -0.0001 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.943 m (median per frame 2.94 m), per foot {'l': 4.013, 'r': 4.013} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.10× the authored playback rate (cadence 147–179 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.383 m.
- A_Hurry: pelvis X range [0.0283, 0.0283] m (first = last), head height [1.061, 1.095] m, head tilt [-1.1, -1.1]°, bag bottom [0.06, 0.06] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.
- A_Brisk: pelvis X range [0.0283, 0.0283] m (first = last), head height [1.208, 1.244] m, head tilt [-3.9, -2.9]°, bag bottom [0.06, 0.071] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.
- A_Idle: pelvis X range [-0.0011, 0.0004] m (first = last), head height [1.256, 1.268] m, head tilt [-5.5, -1.0]°, bag bottom [0.075, 0.089] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/DotK/work/gaits.json`.
