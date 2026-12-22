# June (MPFB) gait numbers

Measured on the final clips in `June.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.942** | 4.012 | 4.009–4.016 (0.003) | -0.0002 |
| A_Brisk | 17 | 30 | 0.5667 | **1.303** | 2.299 | 2.261–2.304 (0.01) | -0.0002 |
| A_Walk | 40 | 30 | 1.3333 | **1.198** | 0.898 | 0.161–1.182 (0.183) | -0.0 |
| A_Idle | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0024 | -0.0001 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.942 m (median per frame 2.941 m), per foot {'l': 4.012, 'r': 4.011} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.10× the authored playback rate (cadence 147–179 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.303 m.
- **A_Walk** (UAL Walk_Loop, optional slow walk): not foot-locked, so the slide speed varies a little (0.161–1.182 m/s). Best fit CYCLE = 1.198 m (median 1.232 m), natural speed 0.898 m/s. Use A_Hurry at guest speeds.
- A_Hurry: pelvis X range [0.0232, 0.0232] m (first = last), head height [1.373, 1.406] m, head tilt [-0.7, -0.7]°, bag bottom [0.207, 0.248] m, loop seam 0.0 mm, lowest shoe point -0.0002 m.
- A_Brisk: pelvis X range [0.0232, 0.0232] m (first = last), head height [1.451, 1.487] m, head tilt [-3.5, -2.5]°, bag bottom [0.285, 0.33] m, loop seam 0.0 mm, lowest shoe point -0.0002 m.
- A_Walk: pelvis X range [0.0235, 0.0235] m (first = last), head height [1.457, 1.506] m, head tilt [-1.3, 0.5]°, bag bottom [0.297, 0.354] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Idle: pelvis X range [-0.0132, -0.0113] m (first = last), head height [1.503, 1.515] m, head tilt [-5.1, -0.6]°, bag bottom [0.337, 0.352] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/June/work/gaits.json`.
