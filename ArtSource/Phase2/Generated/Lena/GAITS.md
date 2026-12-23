# Lena (MPFB) gait numbers

Measured on the final clips in `Lena.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.948** | 4.02 | 4.009–4.042 (0.016) | -0.0 |
| A_Brisk | 19 | 30 | 0.6333 | **1.348** | 2.128 | 0.62–2.3 (0.503) | -0.0007 |
| A_Idle | 226 | 30 | 7.5333 | n/a | 0 | max foot slide 0.0 | -0.0 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.948 m (median per frame 2.94 m), per foot {'l': 4.02, 'r': 4.02} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.09× the authored playback rate (cadence 147–179 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.348 m.
- A_Hurry: pelvis X range [0.0242, 0.0242] m (first = last), head height [1.347, 1.38] m, head tilt [-0.9, -0.9]°, bag bottom [0.103, 0.144] m, loop seam 0.0 mm, lowest shoe point -0.0 m.
- A_Brisk: pelvis X range [0.0046, 0.0524] m (first = last), head height [1.421, 1.49] m, head tilt [-2.5, -0.6]°, bag bottom [0.166, 0.246] m, loop seam 0.0 mm, lowest shoe point -0.0007 m.
- A_Idle: pelvis X range [-0.0023, 0.0102] m (first = last), head height [1.479, 1.489] m, head tilt [-10.3, 8.3]°, bag bottom [0.245, 0.27] m, loop seam 0.0 mm, lowest shoe point -0.0 m.

Per-frame planted slide speeds are in `build/Lena/work/gaits.json`.
