# Phase 1 characters + anims: independent art review

Reviewer: art director + technical artist pass, 2026-12-20. Renders by the reviewer are in `review/p1/`.
Scripts are in `scripts/review_p1/` (re-runnable): `tech.py` (FBX re-import audit), `walk.py` (walk filmstrips),
`counter.py` (player's view), `frames.py` (pose strips/close-ups), `clip.py` (numeric layer-crossing check),
`measure.py`/`profile.py`/`shade.py`/`hatuv.py` (proportions, shading, hat UVs), `animcheck.py` (FBX vs blend, loops),
`headtest.py` (throwaway head-scale test).

Method: every `SK_<Name>.fbx` re-imported into an empty scene, materials rebuilt from the slot names with `charkit.cmat`
(as Unreal will build `MI_<slot>`), and the real actions from `anims.blend` played on the imported armature.
`animcheck.py` confirms the four `A_*.fbx` files match the `anims.blend` actions to 0.002 mm (bone heads, world space)
and that first and last frames are identical, so these renders show what the FBX files contain.

## Verdict: SHIP AFTER FIXES. Do not show Noble yet.

The technical side is solid and Unreal-ready. Skeleton, weights, budgets, slot names, the texture set, loops and foot
planting all pass, and the shared-skeleton combination works: no collapsed joints, Dot's wiping wrist deforms cleanly,
and no guest's bag goes through a thigh. The cast is also readable by colour and silhouette, as the brief asks.

The art is not yet at the level of the Phase 0 props. Five things hold it back:
1. Clothing layers cut through each other, and the player sees it at the counter (Sam's shirt and tie, Dot's apron bib).
2. Proportions: puffed "balloon" sleeve caps on broad shoulders, with real-size heads, give everyone a small-headed,
   padded-jacket look.
3. All seven share one face. It has a long, pointed V chin and the same smirk.
4. Hair is faceted and planky.
5. At the game's 3.6-4.4 m/s the walk plays as a comic 4+ steps per second.

All of these can be fixed inside the existing procedural pipeline (parameters and weight rules), so this is not a
rework.

### Contact sheet / key renders
- `p1/counter_cast.png`: all 7 in the player's view (1.65 m eye, 1.5 m away, 50 mm, warm interior, idle frame 0).
- `p1/chest_Sam.png`, `p1/bib_Dot.png`: layer clipping at the counter.
- `p1/headtest_June.png`: delivered head next to a 1.12x head (reviewer's throwaway test).
- `p1/walk_back_Ria.png`, `p1/walk_side_Dot.png`, `p1/neckback_Sam.png`: walking issues seen from behind and the side.

## Technical audit (all pass unless noted)
| Check | Result |
|---|---|
| Bones | 24 on all 7, names and parents exactly `charkit.SKELETON`, no leaf or extra bones, bone orientation 0.000 deg off charkit |
| Meshes | 2 per FBX (`<Name>_Body`, `<Name>_Prop`), only the Armature modifier |
| Slots | 6 each, all `<material>` / `<material>__<HEX>` from CHAR_MATERIALS (incl. `char_atlas`) |
| Weights | max 4 influences, 0 unweighted vertices, no stray vertex groups |
| Tris | 18,152 (Maya) to 19,890 (Ria), within 12k-20k |
| UVs | one `UVMap` on every mesh |
| Normals | smooth shading plus custom normals, 0 inward-facing torso faces |
| Height | head top 1.76 m; hair/hat 1.787-1.84, Maya's puff 1.875 (intended) |
| Textures | 8 sets × 4 maps (BaseColor, ORM, Normal, Normal_DX), all 1024² RGB, tintables near-neutral |
| Anims | FBX = blend to 0.002 mm, seamless loops (first = last frame) |
| Issues | 86 loose verts per body, a few zero-area faces, soles dip 9 mm under the floor (P3 below) |

Numeric clipping (`clip.py`, results in `p1/clip_*.json`):
- No bag ever crosses a trouser surface in A_Walk or A_Idle.
- The only prop collision is Dot's caddy with her calf in A_Clean.
- Long hair crosses the coat by up to about 19 mm on Ria.
- Sam's and Dot's front layers sit within about 1 mm of each other at rest, so any deformation makes them z-fight or
  cross. The renders show this more clearly than the numbers do.

---

## Fix list

### P1: must fix before showing Noble

1. **Sam: blazer, shirt and tie cut through each other.** The edge of the shirt V is jagged at rest. In A_Idle, green
   blazer shards come through the shirt and both lapels, and the blazer front opens a hole through the tie at the
   belly on every frame. Seen in `p1/counter_Sam_f-01_rest.png` (rest), `p1/counter_Sam_f000.png` and
   `p1/chest_Sam.png` (idle f0/40/104).
   Fix: delete the blazer torso faces hidden behind the V. Those are faces whose front projection (y, z) lies inside
   the V opening polygon and whose x > 0, so only the shirt exists there. Offset the tie +5 mm along the shirt normal.
   Give shirt and tie the blazer's weights with a Data Transfer modifier (vertex groups, nearest face interpolated,
   then apply) so all three layers deform identically. Re-check with `clip.py Sam 0.0005`: no blazer/atlas flips in
   A_Idle.
2. **Dot: the smock pokes through the apron bib, and the straps float.** The smock placket, a button and teal shards
   show through the bib in every pose. The apron straps end about 5 cm above the top of the bib, so they hang
   disconnected. Seen in `p1/bib_Dot.png`, `p1/counter_Dot_f000.png` and `p1/counter_Dot_f-01_rest.png`.
   Fix: delete the smock front faces covered by the bib, including the placket and buttons below the bib top. Offset
   the bib +5 mm and copy the smock's weights onto it (Data Transfer, nearest face interpolated). Extend each strap
   down to its bib corner and merge the end ring into the bib top edge, or cover the joint with a 1.5 cm button.
3. **All: balloon shoulders and tube sleeves.** The sleeve caps stand above the shoulder line as spheres. Deltoid
   width at z 1.36-1.47 (rest) is 0.515 m on the women and 0.57 m on the men. Sleeves are constant-radius tubes
   (upper arm about 5 cm radius, forearm 4.1 cm, no elbow or wrist taper). From the counter this reads as a puffer
   jacket with a small head on top. Seen in `p1/counter_cast.png`, `p1/headtest_June.png` and every
   `p1/walk_back_*.png`.
   Fix (in `body.py`):
   - Smooth-union the sleeve SDF into the torso with k = 3-4 cm.
   - Clamp the sleeve cap so its top sits at or below the torso's shoulder line (z ≈ 1.44 at y = 0.18). The torso
     should form the shoulder; the sleeve should not.
   - Narrow the torso shoulder half-width by 2.5 cm (women) and 1.5 cm (men).
   - Taper sleeves: 100% radius at the deltoid, 85% above the elbow, a soft 92% bulge at the forearm, 75% at the
     wrist.
   - Joints stay on the skeleton.
4. **All: heads read small.** The heads are real size (chin about 1.53 to crown 1.76 = 0.23 m, cranium 0.155-0.17 m
   wide). The brief asks for about 1.1-1.15x, and #3 makes it worse.
   Fix: scale the head, hair cap, brows, eyes, glasses, earrings and hat 1.12x about (0, 0, 1.55), blended by the
   `head` weight so the neck stays continuous: `v = pivot + (v - pivot) * (1 + 0.12 * w_head)`. Re-fit the hair and
   hat afterwards. Crown stays at or below 1.80 m (hair or hat at or below 1.85 m).
   Test: `p1/headtest_June.png`, made by the reviewer with exactly this formula; the right half is clearly better
   balanced.
5. **All: chin and jaw appeal.** Every face narrows to a long, pointed V chin, which reads sly or smug rather than
   warm, especially with the shared closed smirk (`p1/counter_cast.png`).
   Fix (in the `head.py` SDF):
   - Widen the jaw by 1 cm per side at the jaw angle.
   - Shorten the chin by 0.8 cm and round it (chin radius ×1.5).
   - Lift the mouth corners into a relaxed neutral, not a smirk.
   - Keep the 1.15x eyes.
6. **Ben: the mouth reads as a wound.** The beard shell covers the lips. Only a small patch of skin and the dark
   mouth line show through a hole under the nose, which reads as a nostril or a sore (`p1/counter_Ben_f000.png`,
   `p1/counter_Ben_f045.png`).
   Fix: cut the beard opening around the lips as on Sam (about 4.5 cm wide, lips fully visible). Add a moustache shell
   that sits 3 mm above the upper lip and joins the beard at the mouth corners.
7. **Cal: the hat reads salmon or terracotta, and as a bowler.** The atlas swatch is exactly `925134` (UVs verified by
   `hatuv.py`), so the value itself is too light and saturated for "brown" under warm light
   (`p1/counter_Cal_f000.png`, `p1/walk_side_Cal.png`).
   Fix:
   - Set the crown swatch to about `6B3D2A` (same hue, about 25% darker, 10% less saturated).
   - Keep the band and brim at `AF6C3F`, so the band reads lighter than the crown as the brief asks.
   - Shape: lower the crown 1.5 cm, add a centre dent and two front pinches, and give the brim a slight front snap,
     so it reads as a fedora.
   - Tell the coordinator, so they can decide whether the HUD swatch should follow.
8. **Ben, Cal, Sam (all collared): you can see into the body at the back of the neck.** The collar band has an open
   back with jagged inner "teeth" visible. Ben's collar ring floats off the neck with a light gap in the side view.
   Visible on every walk-away. Seen in `p1/neckback_Sam.png`, `p1/neck_Ben.png`, `p1/walk_back_Ben.png`,
   `p1/walk_back_Cal.png` and `p1/walk_back_Sam.png`.
   Fix:
   - Close the neck hole with a 1.5 cm facing strip that bridges the collar's inner edge to the neck skin.
   - Shrink the collar ring until the gap to the neck is 3 mm or less.
   - Weight the facing 50/50 `neck`/`spine_03`, blended to the collar's weights.
9. **Coats, jackets and apron split at the centre back when walking.** The hem steps (one half lower) and opens
   between the legs. On Ria the yellow top shows through the gap. Dot's apron skirt swings out sideways like a board.
   Seen in `p1/walk_back_Ria.png`, `p1/walk_back_June.png`, `p1/walk_back_Sam.png`, `p1/walk_side_Ria.png` (yellow at
   the hip, f0/f25) and `p1/walk_side_Dot.png`.
   Fix:
   - Make every hem a continuous ring with no seam at the centre back or centre front.
   - For hem vertices below z = 1.0: `w_pelvis = 0.6` and `thigh_l`/`thigh_r = 0.4 * smoothstep` over y from -6 to
     +6 cm. That gives 0.2/0.2 at the centre line, so the two sides can't tear apart.
   - Dot's apron skirt: 0.7 pelvis / 0.15 + 0.15 thighs, and lift the hem 3 cm.
   - End Ria's inner top 8 cm above the coat hem, or delete its hidden lower part.
10. **Walk at game speed (anim).** The game drives a 1.92 m cycle at 3.6-4.4 m/s, so A_Walk plays 1.9-2.3x fast:
    3.75-4.6 steps per second, which is a cartoon speed-walk. Nobody walks at 4 m/s, and no stride length fixes that
    on a 0.85 m leg.
    Anim-side fix: author **A_Hurry**, a light "late check-in" jog.
    - 1.40 m per step, so a 2.80 m cycle over 30 frames. At 4 m/s it plays 1.43x, about 2.9 steps per second, a
      normal jog cadence.
    - Stance 38% with about 10% flight. Swing knee peaks at 80 deg. Pelvis bob 4-5 cm. Forward lean 8-10 deg.
    - Free arm pumps with the elbow at 70-80 deg. The bag arm keeps the elbow at about 20 deg, and the bag swings
      ±8 deg with a 3-frame lag.
    - Head stabilised.

    The game only needs the cycle length constant changed from 1.92 to 2.80 for guests; flag this to the
    coordinator. Keep A_Walk for Dot and for any slower moments. If the coordinator would rather slow guests to
    2.0-2.4 m/s, A_Walk is good as it is (`p1/walk_side_*.png` at authored speed looks right: heel-toe roll, arm
    counter-swing, bag steady).

### P2: should fix

11. **Hair is faceted and planky.** June's and Ria's crowns are stepped planks. Maya's curls are faceted rocks. Ben's
    and Sam's tufts are clay lumps. All of them hug the skull, which also shrinks the head. Seen in
    `p1/counter_June_f000.png`, `p1/counter_Ria_f000.png` and `p1/counter_Maya_f000.png`.
    Fix:
    - Give each clump at least 6 sides and add one Catmull-Clark level to the hair parts, then decimate (planar
      first) back to budget.
    - Merge the crown planks into one smooth cap with 3-4 large sculpted locks and a clean parting.
    - Maya: subdivide the curl blobs once and cluster them into about 25 larger curls.
    - Offset the whole hair cap +1-1.5 cm from the skull for volume.
12. **Dark hair renders grey or ashy** (Maya `2C2324`, Ria `28202A`, Ben `272629`). Fix in `texgen.py`:
    - Hair ORM roughness 0.62 average (now 0.70) with less contrast.
    - Hair normal strength ×0.5.
    - BaseColor darkened 25% toward the roots (V gradient).
    - ORM AO 0.6 at the roots.
13. **Fabric reads as felt or fleece.** The high-frequency twill normal at 1 m tiling looks fuzzy at 1.5 m, and the
    roughness is flat at 0.85 with no seams (sleeves in `p1/counter_cast.png`).
    Fix:
    - Halve the `fabric_twill` and `fabric_cotton` normal intensity.
    - Twill roughness 0.72-0.78.
    - Add a ±4% low-frequency value variation in BaseColor.
    - Add 3 mm modelled seam grooves at the shoulder, side and armhole on jackets so the form reads.
14. **Faces: per-character variation, and Dot should look older.** All seven use the same 3,438-face head with the
    same eye spacing. Only hair, colour and accessories separate them. Add 4 head-SDF presets:
    - Ben and Sam: broad jaw and wider nose.
    - June: round cheeks.
    - Maya: fuller lips and a wider nose.
    - Ria: narrow face, high brows.
    - Dot: nasolabial creases, slightly heavier upper lids, softer jaw, and a grey streak at the temple through a
      lighter hair-texture band.
15. **Dot's A_Clean doesn't read as cleaning from the doorway.** The 6-8 cm circles are invisible at 4 m. The 23-41 deg
    knee bend plus the 31 deg lean reads as leaning on the furniture (`p1/cleanfar_Dot.png`, `p1/clean_Dot.png`).
    Fix in `clean.py`:
    - Back-and-forth wipes 35-40 cm wide, 3 strokes per loop, driven from the shoulder and elbow, with the torso
      yawing ±8 deg after the hand.
    - Lean 20 deg and knees 10-20 deg.
    - Add a rag: a folded 18×15 cm cloth (`fabric_cotton__F2E6CF`, about 60 tris) in Dot's body mesh, 100% `hand_l`,
      held in the left hand. It also reads as "housekeeper" when she walks.
16. **Dot's wiping hand sinks about 2 cm into a 0.875 m surface** (`p1/cleanwrist_Dot.png`). The wrist and forearm
    twist deform well and nothing collapses. Fix: raise the wrist target from 0.93 to 0.955 m. Otherwise, document
    the surface top as 0.85 m for level design.
17. **Dot's caddy cuts into her right calf in A_Clean** (about 2 cm, f6-18, `p1/caddyleg_Dot.png`). Fix: move the
    caddy grip target 6 cm outward (-Y) and 4 cm forward in `clean.py`.
18. **Ria's long hair pushes into the coat** at the upper back and shoulder in A_Walk and A_Idle (up to 19 mm, 37-50
    verts, `p1/clip_*.json`). Fix:
    - Lift the strands 1.5 cm off the coat at z 1.38-1.50.
    - Weight the lower third of each strand 60% `spine_03` / 40% `neck`, so the hair follows the back during the
      idle head turn.
19. **Dot's apron waist tie** floats 1-2 cm off the smock at the sides (`p1/bib_Dot.png`). Fix: shrink the ring onto
    the smock surface (+3 mm) and copy the smock's weights onto it.

### P3: nice to have

20. **Soles dip 9 mm under the floor** in A_Walk around toe-off on every character, and at Dot's toe tap. The shoe toe
    extends past the `ball_*` tail that the IK keeps at 0.025. Fix: use the real shoe tip (ball tail +3 cm) as the
    toe pivot in `walk.py`/`idle.py`, or clamp so that the lowest shoe vertex is ≥ 0. It is invisible at game speed.
21. **86 face-less (loose) vertices** sit in every Body mesh at the eye area (x 0.057, |y| 0.03-0.05, z 1.64-1.67).
    They render in neither Blender nor Unreal. Delete verts with no linked faces before export; if they were meant
    to be lash lines, turn them into geometry.
22. **Zero-area faces**: Dot_Prop 25, June_Prop 7, Ben_Body 6, Dot_Body 4, Maya_Prop 2, Cal_Prop 2, Sam_Body 1. They
    cause Unreal degenerate-tangent warnings and possible shading specks. Run
    `bmesh.ops.dissolve_degenerate(dist=1e-5)` before export.
23. **Cal's camera sticks out about 15 cm from the chest** on the rigid `spine_03` and reads as a protruding tube from
    the side (`p1/walk_side_Cal.png`). Pull it in to 6-8 cm off the chest and tilt it 10 deg down.
24. **Back of the head and neck read as a "lollipop"** (Sam, Ben, Cal from behind, `p1/walk_back_Sam.png`): a thin
    0.10-0.115 m neck under a helmet of hair. Mostly solved by #4 and #11. Also add nape hair that tapers into the
    collar, and widen the male neck 1 cm.

## What is already good (keep it)
- The shared rig is clean. Weights hold at the elbows, knees, shoulders and wrist, including Dot's 90 deg pronation.
- Foot planting is exact. Loops are seamless. The FBX files match the source.
- Colour identity and bag variety work at walking distance. Silhouettes are distinct (`p1/walk_side_*.png`).
- The idle is calm and alive: weight shift, breath and head turn (`p1/counter_Ria_f045.png`). The A_IdleStaff
  hand-on-hip sits correctly on SK_Dot (`p1/idlestaff_Dot.png`).
- Eyes read at 1.5 m: catchlights, iris colours and brows are visible.
