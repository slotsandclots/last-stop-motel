# Last Stop Motel: Phase 1 shared character animations

Five looping animations on the shared `charkit.SKELETON` (24 bones, armature object `Armature`, root at the origin).
Every pose is generated procedurally in Python (foot and arm IK, periodic curves), baked to one key per frame and
exported with `charkit.export_anim()`. The skeleton and export settings are unchanged.

| File | Action | Frames (30 fps) | Length | Used for |
|---|---|---|---|---|
| `anims/A_Walk.fbx` | `A_Walk` | 0..30 | 1.000 s = 1 cycle = 2 steps = 1.92 m | Dot walking (3.0 m/s) and any slow moments (the game drives the playback time from distance) |
| `anims/A_Hurry.fbx` | `A_Hurry` | 0..22 | 0.733 s = 1 cycle = 2 steps = **2.80 m** | guests hurrying with luggage at 3.6-4.4 m/s (playback driven from distance with a 2.80 m cycle) |
| `anims/A_Idle.fbx` | `A_Idle` | 0..120 | 4.000 s | guests at the counter, bag in the right hand |
| `anims/A_IdleStaff.fbx` | `A_IdleStaff` | 0..120 | 4.000 s | Dot waiting in the lobby, caddy in the right hand |
| `anims/A_Clean.fbx` | `A_Clean` | 0..90 | 3.000 s | Dot tidying a room (loops for ~20 s) |

`anims/anims.blend` holds the armature with all five actions (fake users set, `A_Walk` assigned), the stand-in
mannequin (`MQ_*`, shapes parented to bones), a floor with a grid, and Dot's caddy stand-in (hidden).

## Loop convention
- Keys sit on every frame from 0 to N. **Frame N is an exact copy of frame 0** (the same quaternions, sign-matched to
  frame N-1 so the last interval interpolates the short way).
- Unreal imports N+1 keys, so the sequence length is N/30 s. A_Walk is exactly 1.000 s. When a looping sequence
  reaches its end, Unreal jumps back to time 0. Frames N and 0 are the same instant of the loop, so no pose is held twice.
  The duplicated key takes no time and causes no hitch. The game's `frac(distance / 1.92 m) * length` maps
  0 m to frame 0 and 0.96 m to frame 15. For A_Hurry, `frac(distance / 2.80 m) * length` maps 1.40 m to frame 11.
- All curves are periodic, so velocities also match across the seam. Measured change in per-frame bone rotation speed
  across the seam: Idle 0.02 deg/frame, IdleStaff 0.00, Clean 0.58. Walk shows 2.7 deg/frame and Hurry 13.3 deg/frame
  (calf_l), but that is the left heel strike happening at frame 0 (the knee starts absorbing the landing); the right
  heel strike at the middle of the cycle shows exactly the same jump, so it is not a seam error.
- Interpolation is linear between the per-frame keys (as Unreal does), so Blender playback matches the game.
- Channels: quaternion rotation keys on every bone; location keys only on `root` (always 0) and `pelvis`. No scale keys
  are authored. The FBX exporter bakes a constant scale of 1 like every other channel. No root motion.

## A_Walk: brisk walk, in place
- **One cycle = 30 frames = two steps. Stride 0.96 m per step.** Root and pelvis never move in X (pelvis X = 0.0000 on
  every frame). While a foot is on the ground, its contact point slides backward (-X) at exactly 1.92 m / 30 frames
  = 0.0640 m per frame. When the game moves the body forward at the same rate, the foot stays put.
- The foot rolls heel -> ball -> toe tip. Each stage pivots on a point that is planted: the heel sole point, then the
  `ball_*` joint (toes flat), then the toe tip (`ball_*` tail). The heel lifts only when the leg is fully extended
  (knee 4.5 deg), so the heel rise is driven by reach.

### Contact frames (left foot; the right foot is the same pattern 15 frames later)
| Frame | Left foot | Right foot |
|---|---|---|
| 0 | **heel strike** (toes up 20 deg) | **toe-off** (last frame the toe tip is down) |
| 4 | foot flat (ball down) | swing |
| 7-8 | heel lifts: rolls over the ball, toes stay flat | passing (crosses the left foot) |
| 13-14 | ball lifts: rolls over the toe tip | swing, knee straightening (about 3 deg at 27-29 / 12-14) |
| 15 | **toe-off** | **heel strike** |
| 19 | swing, knee peak 64 deg at ~21 | foot flat |
| 22-23 | passing | heel lifts |
| 28-29 | swing | ball lifts |
| 30 (= 0) | heel strike | toe-off |

The stance phase is 15 frames, or 50% of the cycle. The feet hand over contact on frames 0 and 15 (on those frames one
toe and the other heel are both down), so the character is never airborne. That is what a 0.96 m step forces on this
leg length; see Known issues.

Body:
- Pelvis bob 3.2 cm: lowest 0.9355 m at the heel strikes (frames 0 and 15), highest 0.968 m at mid-stance (~7 and 22).
- Pelvis yaw ±8 deg (the hip on the forward leg's side leads), list ±3 deg (the swing side drops), sway ±1.6 cm over
  the stance foot, and a 4-6 deg forward tilt.
- Chest counter-rotates ±5 deg. Forward lean 5 deg. The torso leans 2 deg away from the bag to counterbalance it.
- Head is stabilised: it stays level and looks ahead, with ±1.25 deg yaw and a tiny counter-nod against the bob.
- **Left arm** swings ±20 deg about +3 deg forward: about 23 deg forward at frame ~16-17 (with the right leg) and 17
  deg back. The elbow bends 12-24 deg (more on the forward swing). The hand trails slightly.
- **Right arm (bag)** swings ±6 deg about +2 deg. The elbow stays slightly bent (rest bend plus 3 deg). The arm is
  brought in 10 deg from the 30 deg A-pose. The bag (`prop_r`) hangs plumb and lags by ±2.5 deg like a pendulum.
- Knee flexion stays between 3.0 and 64.5 deg on both legs, so the knees never hyperextend (IK minimum is 3 deg).

### Measured foot slide (full numbers in `review/walk_feet.txt`)
Sampled from the baked action in `anims.blend` (world space). A point counts as planted when it is within 1 mm of its
rest height.

| Point | Planted frames (L / R) | Measured X velocity | Expected | Error |
|---|---|---|---|---|
| heel sole point | 0-7 / 15-22 | -0.06400 m/frame = -1.9200 m/cycle | -1.92 m/cycle | 0.000 mm/frame |
| `ball_*` joint | 4-13 / 19-28 | -0.06400 m/frame | ″ | 0.000 mm/frame |
| toe tip (`ball_*` tail) | 4-15 / 19-30 | -0.06400 m/frame | ″ | 0.000 mm/frame |

- Lowest Z over the cycle: `ball_l`/`ball_r` joint 0.0250 m (= rest height, it never goes lower), toe tip 0.0250,
  heel sole point 0.0000, `foot_*` (ankle) 0.0900. Nothing goes below the floor on any key.
- Between keys (quarter-frame sampling with linear key interpolation, close to what Unreal does), planted points
  average -1.9202 m/cycle with at most 1.8 mm/frame deviation. The heel can dip 0.7 mm below the floor and the ball
  joint 2.6 mm below its rest height. Neither is visible.
- The FBX was re-imported and sampled again: ankle and ball joints match the blend within 0.002 mm on all 31 frames.
- Swing clearance: the toe tip stays at least 1.7 cm above its rest height just after toe-off and 5-11 cm above it at
  passing.

## A_Hurry: guests hurrying with luggage, in place (22 frames)
A light "late check-in" jog with a short flight phase: purposeful, not a sprint. Source: `scripts/anims/hurry.py`.
- **One cycle = 22 frames = two steps = 2.80 m (1.40 m per step).** Authored speed 2.80 m / 0.733 s = **3.82 m/s**,
  i.e. 1.36 cycles/s, 2.7 steps/s. At the game's 3.6-4.4 m/s it plays at 0.94-1.15x (1.29-1.57 cycles/s), so it
  looks as authored. Pelvis X = 0 on every frame (in place, no root motion).
- While a foot is on the ground its contact point slides backward (-X) at exactly 2.80 m / 22 frames = 0.12727 m per
  frame. The planted points are the heel sole point, the `ball_*` joint and the **shoe tip** (`ball_*` joint +
  (0.105, 0, -0.019) = the front of the rounded shoe toe, rest x 0.215, z 0.006). The toe-off pivot is the real shoe
  tip, not the `ball_*` tail, so the shoe does not dip under the floor at push-off (review item 20).
- Stance 7 of 22 frames per foot (32%), flight 4 frames per step (18%). The reviewer suggested 38% stance / 10%
  flight; with a 1.40 m step that would put 1.06 m of ground under a stance foot, and a 0.85 m hip-to-ankle leg can
  only cover about 0.85 m without crouching (checked with the IK: the leg runs out of reach). 7 frames is the longest
  stance that keeps the knees at jog angles.

### Contact frames (left foot; the right foot is the same pattern 11 frames later)
| Frame | Left foot | Right foot |
|---|---|---|
| 0 | **heel strike** (toes up 9 deg) | swing (heel high behind) |
| 1.6 | foot flat | swing; knee peak 94 deg at 3-4 |
| 3 | heel lifts: rolls over the ball joint | swing, knee drives forward |
| 5.6 | rolls over the shoe tip | swing |
| 7 | **toe-off** (last frame the shoe tip is down) | swing, reaching forward |
| 8-10 | **flight**: both feet off the ground | flight |
| 11 | swing | **heel strike** |
| 14-15 | swing; knee peak 94 deg | rolls over the ball joint |
| 18 | swing | **toe-off** |
| 19-21 | flight | flight |
| 22 (= 0) | heel strike | swing |

Body:
- Pelvis bob 4.45 cm, running pattern: lowest 0.903 m at mid-stance (frames 4 and 15), highest 0.947 m in flight
  (frames 9 and 20). Pelvis yaw ±6 deg, list ±4 deg, sway ±1.2 cm, forward tilt 8-9 deg.
- Trunk lean 11-13 deg forward (pelvis to neck), chest counter-rotates ±7 deg, leans 3 deg away from the bag.
- Knees: stance 10-44 deg (19 deg at heel strike, the knee absorbs the landing to 44 deg at mid-stance); swing peak
  94 deg (the heel kicks up and back, then the knee drives forward). Never below 10 deg, so no locked knees.
- Head stabilised: level yaw (15% of the chest turn), pitched 4 deg down to look along the path, ±1.2 deg counter-nod
  against the bob.
- **Left arm (free) pumps:** swings from 32 deg back to 22 deg forward with the right leg, elbow 70-92 deg (most bent at
  the front, hand up at the chest), slightly across the body.
- **Right arm (bag) is steady:** swings ±5 deg, elbow about 21 deg (20-24), held 22 deg out from vertical (8 deg in from
  the A-pose) so the bag clears the driving knee; shoulder braced up 2 deg. The bag (`prop_r`) swings ±8 deg fore and
  aft with a 3-frame lag behind the arm, plus ±1.5 deg of side bounce on each step.

### Measured foot slide (full numbers in `review/hurry_feet.txt`)
Sampled from the baked action in `anims.blend` (world space). A point counts as planted when it is within 1 mm of its
rest height.

| Point | Planted frames (L / R) | Measured X velocity | Expected | Error |
|---|---|---|---|---|
| heel sole point | 0-3 / 11-14 | -0.12727 m/frame = -2.8000 m/cycle | -2.80 m/cycle | 0.000 mm/frame |
| `ball_*` joint | 2-5 / 13-16 | -0.12727 m/frame | ″ | 0.000 mm/frame |
| shoe tip | 2-7 / 13-18 | -0.12727 m/frame | ″ | 0.000 mm/frame |

- Lowest Z over the cycle (bone points): heel sole point 0.0000, `ball_*` joint 0.0250 and shoe tip 0.0060 (= their
  rest heights), ankle 0.0900. Nothing goes below the floor on any key.
- Between keys (quarter-frame sampling, linear key interpolation): planted points average -2.7968 m/cycle, worst
  quarter-frame deviation 4.8 mm/frame (about 1.2 mm of position inside one key interval); the heel can dip 4.6 mm
  just before it lands. This is the price of 22 keys for a fast cycle; not visible at game speed.
- On the real meshes (all six guests, `scripts/anims/meshcheck.py`): lowest shoe vertex -3.9 mm (frame 5, the sole
  just ahead of the ball joint, where the foot and toe weights blend while the heel is up); A_Walk measures -8.9 mm on
  the same shoes. **No guest's bag comes within 6 cm of the body on any frame.**
- The FBX re-imports with 24 bones, frame range 0-22, and matches the blend within 0.003 mm (ankle and ball joints).

## A_Idle: guest at the counter (120 frames)
Calm and still enough to read at 1.2-2 m.
- **Weight shift:** weight moves onto the left leg (frames ~10-35), crosses over (~35-50), sits on the right leg
  (~55-90), and drifts back. The pelvis shifts ±2 cm and tilts ±3.2 deg, and the unloaded knee softens (knees 9-23 deg).
  The chest counter-tilts so the shoulders stay nearly level.
- **Breathing:** one breath per loop (15 per minute). The inhale is quicker than the exhale. The chest lifts slightly
  and the shoulders rise 2 deg.
- **Head look:** at frames 26-40 the head turns about 15 deg to the guest's left with a slight lift and tilt. The neck
  takes 40% of the turn. The look holds and drifts to 17 deg until ~60, comes back with a 1.5 deg overshoot (~76),
  and settles by 90.
- **Arms:** the left arm hangs relaxed (15 deg from vertical, elbow 14 deg) and lags the weight shift by a degree. The
  right arm holds the bag: the arm hangs with the elbow nearly straight. `prop_r` stays exactly vertical. The grip
  moves at most 1.9 cm as the body sways, and the bag never swings.
- Feet are planted (0.00 mm drift), toes out 7 deg (left) and 10 deg (right).

## A_IdleStaff: Dot in the lobby (120 frames)
Relaxed and a little sassy:
- Weight on the right leg with the hip cocked (pelvis shifted 2.2-3.1 cm right, left hip dropped 4-7 deg). The left
  leg is relaxed and turned out 20 deg.
- **Left hand on the hip.** The hand is placed by IK on a point that rides with the pelvis, with the elbow out and back.
- The head looks to her right (about 19 deg) at frames 20-60, comes back, and settles into a 6 deg tilt (~76-100).
- **Sigh** at frames 60-96: shoulders rise 7 deg, the chest lifts, then everything drops. This is in addition to one
  normal breath per loop.
- **Toe tap:** two impatient taps of the left toes at frames 40-53 (the foot pivots on the heel, toes up 13-14 deg).
  That is the only foot motion; the right foot is fully planted. The tap curve is clamped at 0 deg: the spline used to
  undershoot to -1.9 deg (toes down) between taps, which pushed the shoe tip 9 mm into the floor (review item 20).
- The right arm (caddy) hangs plumb in world space, 17 deg from vertical, independent of the torso tilt. The caddy
  tilts at most 0.8 deg.

## A_Clean: Dot tidying (90 frames)
Built to read from a doorway at 4 m (review items 15-17). Source: `scripts/anims/clean.py`.
- Split stance: left foot forward and out (0.17, 0.17), right foot back (-0.10, -0.16). Knees 11-24 deg. The pelvis
  hinges 11 deg and sits 3 cm forward toward the work; the chest leans about 21 deg in world space.
- **Left hand wipes three big back-and-forth strokes per loop** (one per second). The wrist travels 38 cm side to side
  (y 0.17 ± 0.19 m from the root, so -0.02 to 0.36), arcs 5 cm toward her at the ends (following the shoulder), and
  works 2.5 cm out and back over the loop. Stroke ends are at frames 7.5 (her left), 22.5 (her right), 37.5, 52.5,
  67.5 and 82.5. The arm is solved by IK from the protracting shoulder (clavicle follows the stroke); the elbow bends
  27-55 deg and the hand stays on target (0.0 mm). Palm down; the fingers lead the stroke direction by up to ±14 deg.
  The 90 deg pronation is still split 55% forearm / 45% wrist (no twist bones).
- **The torso follows the hand:** `spine_03` yaws -7 to +11 deg in world space (±9 deg) with a 4-frame lag, the pelvis
  turns ±3 deg and shifts its weight ±1.4 cm sideways with each stroke, and the chest leans into the reach (±1.5 deg).
  One slow weight shift forward and back per loop, two breaths per loop.
- The head follows the hand with a 4-frame lag: it turns 70% of the way (yaw 16-38 deg), tilted down toward the work.
- **Wrist height 0.955 m.** On SK_Dot the lowest left-hand vertex is 0.884-0.886 m over the loop, i.e. 9-11 mm above a
  0.875 m surface: that is the room for the rag (review item 15, belongs in Dot's body mesh). Without a rag, change
  `CENTER[2]` in `clean.py` to 0.947 (measured palm 0.8754-0.8777 m).
- **Surface for level design:** top at 0.875 m, covering at least x 0.30-0.55 m forward of Dot's root and y -0.10 to
  +0.45 m (her left); keep its front edge at x ≥ 0.25 m (her left knee).
- **Caddy:** the right upper arm is posed in world space (caddy plumb, tilt ≤ 1.5 deg), held out 3 deg from the
  A-pose and 12 deg forward, and its abduction cancels the torso turn so the grip stays put. Grip (`prop_r` head) at
  x 0.26-0.38, y -0.41 to -0.44, z 0.88-0.94 (was 0.17-0.28, -0.31 to -0.36, 0.78-0.81): on average 9 cm further
  out, 9 cm forward, and 10 cm higher because she leans less. On SK_Dot the caddy stays more than 6 cm from her body on
  every frame (before: it touched the right calf on every frame and went up to 25 mm into it).
- Feet planted (0.00 mm drift). Lowest SK_Dot vertex -2.6 mm (left heel, from knee-bend skinning).

## How to rebuild and check
```
/home/claude/bvenv/bin/python -I /home/claude/art/scripts/anims/build_anims.py   # bake, export the 5 FBX, save anims.blend
/home/claude/bvenv/bin/python -I /home/claude/art/scripts/anims/verify.py        # review/walk_feet.txt, hurry_feet.txt + FBX round trip
/home/claude/bvenv/bin/python -I /home/claude/art/scripts/anims/render.py walk   # review/walk_strip.png, idle_strip.png (mannequin)
/home/claude/bvenv/bin/python -I /home/claude/art/scripts/anims/render_review.py all  # review/hurry_strip.png, clean_strip.png (mannequin + SK_June / SK_Dot, ~1 min)
/home/claude/bvenv/bin/python -I /home/claude/art/scripts/anims/meshcheck.py June:A_Hurry Dot:A_Clean,A_IdleStaff  # real-mesh floor / prop / palm checks
python3 /home/claude/art/scripts/anims/qa.py                                     # seam / knee / floor / foot-drift numbers
```
Sources are in `/home/claude/art/scripts/anims/`:
- `core.py`: skeleton copy (asserted equal to charkit's), pose and two-bone IK solver, conversion to Blender basis.
- `walk.py`, `hurry.py`, `idle.py`, `clean.py`: the animations.
- `meshcheck.py`, `render_review.py`: checks and filmstrips on the real `SK_*` meshes (imported read-only).
- `mannequin.py`: the stand-in mannequin.
- `stick.py`: quick Pillow stick figures for iterating.

The baked Blender pose matches the solver to 0.000 mm on every bone head and tail (checked on every bake).

FBX round trip: each `A_*.fbx` was re-imported into an empty scene. Each has exactly the 24 `SKELETON` bones with the
same parents, one armature named `Armature`, no extra or `_end` leaf bones, and no meshes. The frame ranges are 0-30
(Walk), 0-22 (Hurry), 0-120, 0-120 and 0-90 (imported with `anim_offset=0`; Blender's importer adds +1 by default). An animation-only FBX has
no bind pose, so a re-imported armature's rest equals the exported frame's pose. Unreal ignores this when you import
onto the existing Skeleton from the `SK_*` files: choose that Skeleton in the import dialog.

## Known issues and notes for the reviewer
1. **Game speed vs. authored speed.** A_Walk covers 1.92 m in 1 s (natural speed 1.92 m/s); at 3.6-4.4 m/s it would
   play 1.9-2.3x fast. Guests now use **A_Hurry** (2.80 m cycle, authored at 3.82 m/s). **Game change needed:** the
   guest cycle-length constant goes from 1.92 m to 2.80 m and the guest locomotion sequence becomes A_Hurry. Dot keeps
   A_Walk with 1.92 m (at 3.0 m/s it plays 1.56x, about 3.1 steps/s: brisk but not comic).
2. **Long stride for this leg length.** 0.96 m steps on a 0.85 m hip-to-ankle leg force a few things:
   - Contact handover is instantaneous (50% stance, no visible double support).
   - Push-off is strong: the foot pitches up to about 60-64 deg at toe-off (frames 0 and 15).
   - Pelvis bob is 3.2 cm.
   - The swing knee straightens to 3 deg for about 2 frames before each heel strike.
   It reads as a long, purposeful stride.
3. **Heel landing between keys.** In the last third of a frame before heel strike, the heel touches down with about
   12 mm of forward travel relative to the ground (sampled at quarter frames). All integer frames are exact. Not
   visible at game speed.
4. **Bag clearance.** The bag arm is brought in from the 30 deg A-pose to about 20-22 deg (walk and idle). The grip
   sits about 0.36-0.38 m from the centre line. A bag more than ±0.12 m thick inward of the grip, or a very wide
   hip, could touch the thigh. Please check June's duffel and the widest characters. During the walk the grip is
   4-7 cm lower than at rest, so a bag whose bottom is 25 cm off the floor at rest gets to about 18 cm.
5. **Dot's hand on hip** (A_IdleStaff) aims the wrist 0.245 m out from the pelvis centre, which assumes a hip
   half-width of about 0.2 m including the smock. If it sinks in or floats on SK_Dot, change `tgt` in `idle.py`
   (one number).
6. **A_Clean forearm twist.** Wiping with the palm down needs about 90 deg of pronation and there are no twist bones,
   so the twist is shared between the forearm and the wrist. Check the deformation of the elbow and wrist on SK_Dot.
   Dot needs a surface with its top at 0.875 m in front of her, slightly left (see A_Clean for the area). Without one,
   she wipes the air.
7. These anims were reviewed on a capsule mannequin, not on the real character meshes, which were being built in
   parallel. Once the SK files land, the reviewer should check the arm and hip deformation in particular.

## Review fixes (REVIEW_P1.md, animation items)
- **10 (P1) Walk at game speed:** new `A_Hurry` (above): 22 frames, one cycle = two steps = 2.80 m, authored at
  3.82 m/s, flight phase 4 frames per step, stance 32%, swing knee peak 94 deg, pelvis bob 4.45 cm, trunk lean 11-13 deg,
  free arm pumping with the elbow at 70-92 deg, bag arm steady at ~21 deg with the bag swinging ±8 deg on a 3-frame lag,
  head stabilised. Planted feet slide at exactly 2.80 m/cycle on every key (0.000 mm/frame error). A_Walk is unchanged
  (keys identical, FBX file untouched). Coordinator: set the guest cycle length to 2.80 m and use A_Hurry for guests.
  Stance is 32% rather than the suggested 38% because of leg reach (see A_Hurry).
- **15 (P2) A_Clean readable from 4 m:** three back-and-forth strokes per loop, 38 cm wide, driven from the shoulder
  and elbow; torso yaws ±9 deg after the hand (4-frame lag); lean 21 deg (was 31), knees 11-24 deg (was 23-41); head
  turns 70% toward the hand. See the "from 4 m" row and the f7+f23 overlay in `review/clean_strip.png`. **Rag: not done
  here** - it belongs in Dot's body mesh (`fabric_cotton__F2E6CF`, ~60 tris, 100% `hand_l`, ~9 mm thick under the
  palm); the strips show an 18x15 cm, 8 mm stand-in parented to `hand_l`.
- **16 (P2) Wiping hand sinks:** wrist target raised from 0.93 to 0.955 m. Measured on SK_Dot: the lowest hand vertex is
  0.884-0.886 m (was 0.848-0.874), so the palm no longer enters a 0.875 m surface and leaves ~9 mm for the rag.
- **17 (P2) Caddy cuts the right calf:** grip moved on average 9 cm outward and 9 cm forward (the brief asked for 6
  and 4; the less-leaned pose needed more) (and the arm's abduction now
  cancels the torso turn). Measured on SK_Dot: the caddy is more than 6 cm from the body on every frame (before: in
  contact on every frame, up to 25 mm deep).
- **20 (P3) Soles under the floor:** A_Hurry pivots its push-off on the real shoe tip (lowest bone point = rest height;
  mesh -3.9 mm from weight blending at the ball joint). A_IdleStaff toe tap: the tap curve's undershoot is clamped, so
  the lowest SK_Dot vertex goes from -9.2 mm to -1.1 mm. **A_Walk is left unchanged** on the lead's instruction; its
  -8.9 mm at toe-off remains. The fix is ready if wanted: use the hurry.py shoe-tip pivot (`TIP_OFS`) for the toe
  phase in `walk.py` (it changes only frames 13-15 and 28-30 and must be re-verified with `verify.py`).
- Not animation items (character artist): 1-9, 11-14, 18, 19, 21-24.
