# G03 (MPFB) gait numbers

Measured on the final clips in `G03.blend` (same data as the FBX files in `anims/`). All clips are in place, 30 fps, and the last frame repeats the first. Method (same as Ben's): every frame, a shoe is planted when it touches the floor (lowest point < 3 mm) in two consecutive frames with a flat contact patch (shoe vertices < 5 mm above the floor spanning at least 12 cm, so heel and ball are both down; pure heel-strike and toe-off rolling frames are left out), and that patch is tracked to the next frame. Their mean backward X speed is the planted-foot slide speed. **CYCLE = slide speed × clip length**: this is the value the game needs for `position = frac(distance / CYCLE) * length` to keep the planted foot still. Natural speed = CYCLE / length.

| clip | frames | fps | length s | CYCLE m | natural speed m/s | slide speed min–max m/s (std) | lowest foot z m |
|---|---|---|---|---|---|---|---|
| A_Hurry | 22 | 30 | 0.7333 | **2.944** | 4.014 | 4.009–4.024 (0.007) | -0.0005 |
| A_Idle | 75 | 30 | 2.5 | n/a | 0 | max foot slide 0.0018 | -0.0001 |

- **A_Hurry** (guests): procedural, foot-locked legs built on the same 2.94 m design cycle as Ben (22 frames). Measured CYCLE = 2.944 m (median per frame 2.94 m), per foot {'l': 4.014, 'r': 4.014} m/s. Ben measures 2.949 m, so the game can use one value (2.949) for every guest. At 3.6–4.4 m/s that is 0.90–1.10× the authored playback rate (cadence 147–179 steps/min).
- A_Hurry: pelvis X range [0.0273, 0.0273] m (first = last), head height [1.348, 1.381] m, head tilt [-1.9, -1.9]°, bag bottom [0.248, 0.289] m, loop seam 0.0 mm, lowest shoe point -0.0005 m.
- A_Idle: pelvis X range [-0.0085, -0.0067] m (first = last), head height [1.453, 1.467] m, head tilt [-6.2, -1.8]°, bag bottom [0.356, 0.372] m, loop seam 0.0 mm, lowest shoe point -0.0001 m.

Per-frame planted slide speeds are in `build/G03/work/gaits.json`.
