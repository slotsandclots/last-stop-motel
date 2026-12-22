# Pip (MPFB) gait numbers

Measured on the final clips in `Pip.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.942** | 4.012 | 4.009–4.017 (0.003) | -0.0002 |
| A_Brisk | 16 | 30 | 0.5333 | **1.228** | 2.303 | 2.3–2.305 (0.002) | -0.0002 |
| A_Idle | 90 | 30 | 3.0 | n/a | 0 | max foot slide 0.0039 | -0.0 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.942 m (median per frame 2.941 m), per foot {'l': 4.012, 'r': 4.012} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.10× the authored playback rate (cadence 147–179 steps/min).
- **A_Brisk** (what the game plays for guests, 2.04 to 2.65 m/s): foot-locked heel-to-toe walk. Measured CYCLE = 1.228 m.
- A_Hurry: pelvis X range [0.0231, 0.0231] m (first = last), head height [1.518, 1.551] m, head tilt [-1.2, -1.2]°, bag bottom [0.681, 0.721] m, loop seam 0.0 mm, lowest shoe point -0.0002 m.
- A_Brisk: pelvis X range [0.0231, 0.0231] m (first = last), head height [1.567, 1.627] m, head tilt [-5.3, -0.2]°, bag bottom [0.728, 0.797] m, loop seam 0.0 mm, lowest shoe point -0.0002 m.
- A_Idle: pelvis X range [-0.0162, -0.0142] m (first = last), head height [1.593, 1.611] m, head tilt [-6.2, -0.5]°, bag bottom [0.758, 0.784] m, loop seam 0.0 mm, lowest shoe point -0.0 m.

Per-frame planted slide speeds are in `build/Pip/work/gaits.json`.
