# Last Stop Motel: Phase 1 cast (character artist notes)

Seven rigged characters on the shared `charkit` skeleton (24 bones, root + 22 deform + `prop_r`), all in the same
relaxed A-pose rest, facing +X, feet on z=0. Each `characters/<Name>/` folder holds `SK_<Name>.fbx` (exported via
`charkit.export_character`), `<Name>.blend`, `counter.png` (player-eye view across the 107.5 cm counter, camera at
x=+1.6 m, z=1.65 m, 48 mm), `full.png` (3/4 front + back) and `stats.json`.
Review images: `review/cast_lineup.png`, `review/cast_counter.png`, `review/posed.png` (pre-fix), and the review-fix
renders in `review/fix1/` (before/after pairs are `*_ba.png`).

Every FBX has **2 meshes**: `<Name>_Body` (person + clothes + hair) and `<Name>_Prop` (bag/caddy, 100% `prop_r`).
Only the Armature modifier is present, so nothing else is applied at export. `check_rig` reports **OK** for every mesh,
with max 4 influences and every vertex weighted. I also re-imported all 7 FBXs: 24 bones, 2 meshes, 6 materials and
0 unweighted vertices each.

## Per character

| Name | Tris total (body + prop), re-imported FBX after review fix 1 | Slots (6 max) | Bones used by rigid parts | Height (head top, without hair, after the 1.12x head) / top of hair or hat |
|---|---|---|---|---|
| June | 17,706 (16,154 + 1,552) | skin__CD895F, hair__472E2A, char_atlas, fabric_twill__BA4D32, fabric_cotton__E3B47B (collar + duffel), denim__354455 | head (eyes, lids, lashes, lips, brows, ears, hoop earrings), spine_02 (pocket buttons), prop_r (duffel) | 1.785 / 1.813 |
| Ben | 18,740 (17,368 + 1,372) | skin__B77455, hair__272629, char_atlas, fabric_twill__217578, denim__303C4D, plastic_char__D9A12B (tool case) | head (+ glasses), spine_02 (buttons), prop_r | 1.785 / 1.824 |
| Maya | 18,806 (17,682 + 1,124) | skin__89513B, hair__2C2324, char_atlas, fabric_twill__BE7634, denim__354455, fabric_twill__3F5A4A (weekender) | head (+ drop earrings), prop_r | 1.785 / 1.876 (curly puff) |
| Ria | 17,514 (16,590 + 924) | skin__AD6D48, hair__28202A, char_atlas, fabric_twill__84628A (long coat), denim__2E3848, leather__8A5A3C (tote) | head (+ tortoise glasses, drop earrings), prop_r | 1.785 / 1.808 |
| Cal | 18,954 (17,870 + 1,084) | skin__E3AE86, hair__814324, char_atlas, fabric_twill__445B83, denim__3A4658, fabric_twill__2E3034 (camera case) | head (+ fedora crown/brim/band), spine_03 (camera body + lens), prop_r | 1.785 / 1.846 (hat) |
| Sam | 19,854 (18,546 + 1,308) | skin__E3AD8B, hair__56413A, char_atlas, fabric_twill__3B6955 (blazer), fabric_twill__4A4D52 (grey suit trousers), leather__904D30 (suitcase) | head (+ wire glasses), spine_01 (blazer button), prop_r | 1.785 / 1.833 |
| Dot | 19,070 (17,376 + 1,694) | skin__C98B62, hair__3A2A24, char_atlas, fabric_twill__2F7F86 (smock), fabric_twill__33343A (slacks), fabric_cotton__F2E6CF (apron) | head (+ headscarf shell, rolled edge, knot, drop earrings), spine_02 (smock button), hand_l (cleaning cloth), prop_r (caddy) | 1.785 / 1.815 |

Weighted (not rigid) and following the body: clothes, collars, pockets, straps (camera strap, apron straps and ties),
the tie, all hair, beards and the headscarf tails. Hair is limited to head / neck / spine_03 / spine_02, so long hair
follows the upper back and never the arms.

Other bags and trims by character: June has a tan canvas duffel with brown leather straps. Ben has a mustard hard-shell
tool case with black bumpers. Maya has a green weekender with a cognac base. Ria has a cognac leather tote with gold
rivets. Cal has a dark padded camera case. Sam has the brown suitcase with tan corners and brass latches. Dot carries
the caddy: a blue tub with a centre handle, a cream spray bottle with a red trigger, a cloth and a brush. She also
holds a folded cream cleaning cloth in her left hand.

## Materials and the one addition to charkit
Six slots per character is not enough for skin, hair, eyes, jacket, trousers, shoes, soles, bag, frames, metal and the
other small trims. So I added **one material to `CHAR_MATERIALS`: `char_atlas`** (untinted, own 0-1 UVs; roughness and
metal come from its ORM). Nothing else in charkit changed.
- Its top 256 px hold 4 eye cells: dark brown, warm brown, hazel and blue-grey irises, each with sclera, limbal ring,
  pupil and 2 catchlights. Eyeballs use these, so the `eye` material is **not used**.
- Below that is a 16×12 grid of 64 px colour swatches (each with its own roughness/metal) for soles, shoe uppers, frames,
  gold, zips, tie, hat, camera, caddy, scarf, inner tees and shirts. Small parts are UV-collapsed into the centre of a swatch.
- The layout is in `scripts/chars/palette.py`.

Because soles, shoes, inner tees/shirt, Dot's headscarf, Cal's hat and the bag trims live in the atlas, they are flat
colours with no tiling texture detail. This matches the "flat-ish colour blocks" in the brief.

`skin` is a 0-1 atlas but still tintable. u<0.75 is skin: the front-face projection carries faint cheek and nose blush
and slightly darker upper lids. On the right, a lip zone and a dark zone act as multipliers, so lips get the right tone
for every skin tint.

Lens material: not used. Glasses are frames only (no lens slot left).

## Textures (`phase1/textures`, 1024², each with _BaseColor / _ORM / _Normal (OpenGL) / _Normal_DX)
`skin`, `hair`, `fabric_twill`, `fabric_cotton`, `denim`, `leather`, `plastic_char`, `char_atlas`. Tintable ones
are near-neutral light grey. Fabrics, denim and leather tile at 1 UV = 1 m (world box projection). Skin, hair and
char_atlas use their own 0-1 UVs. Made by `scripts/chars/texgen.py` (uses texlib helpers, writes only to phase1).
Not created because not used: `eye`, `lens`, `metal_trim`, `rubber_sole`, `fabric_knit`.

## How they are built (scripts/chars/)
- `head.py`: a signed-distance face (cranium, brow, cheekbones, jaw, chin, nose with alae and nostrils, an eye mound
  with a cut aperture, neck) is ray-projected onto a structured capsule grid that is denser at the front. Separate
  eyeballs, modelled upper and lower lids, upper lashes, lip pillows plus a dark mouth line, brow ribbons and ears.
  Eyes are 1.15x real size, with the upper lid slightly lowered.
- `body.py`: the jacket torso, sleeves, trouser pelvis and legs are SDFs ray-projected from bone axes, so the edge rings
  follow the limbs and joints. Shoes are lofted; hands are a lofted mitten with 3 finger grooves plus a thumb, and the
  right hand is a closed fist around the bag handle.
- `clothes.py` / `wear.py`: open fronts on exact grid columns (clean straight edges), facings, collars (stand or fall),
  blazer V with lapels, zip and placket, patch/flap/welt pockets, buttons, rolled cuffs and hems.
- `hair.py` / `styles.py`: long hair (June, Ria) is one smooth SDF mass (crown ellipsoid, back curtain and side falls,
  with 8-11 shallow lock grooves and a parting) ray-projected along a medial axis, with UVs that run along the flow.
  Short hair is a thick cap plus 7-sided combed clumps. Maya's puff is about 25 larger curls plus a scrunchie. Ben's
  beard is a shell cut by a mask (open mouth window, stops under the jaw) plus a separate lofted moustache.
- `props.py`: bags and caddy, glasses, earrings. `rig.py`: weights. A watertight proxy of the whole body is meshed from
  the union SDF (numpy surface nets). Blender bone heat runs on it, weights move to every part by k-nearest IDW, then
  per-part rules apply (rigid bone, hair bones, left/right leg gating), then `limit_weights`. Since review fix 1,
  every cloth layer over the torso (shirt, tie, collar, placket, pockets, apron, straps) copies its weights from one
  hidden "ghost" torso surface (nearest face, barycentric), so the layers deform identically. Hems use a
  pelvis/thigh blend that is continuous across the centre line. The head is scaled 1.12x after skinning.
- `build.py <Name>` builds, skins, exports and renders one character. `build_all.sh` does all 7. `review.py` and
  `posed.py` make the review images. Settings for the whole cast are in `characters.py`.

## Known issues / limits
- No naked body under the clothes: the clothes are the body. Sleeves now blend into the torso (smooth union), but
  extreme poses (arm above 90°, deep squat) were not tested.
- Long coats, smocks and Dot's apron are skinned to pelvis + thighs with a continuous blend. They stretch between the
  legs instead of swinging like cloth (no cloth sim). At the deepest point of the stride a few vertices of the trouser
  front can still touch the coat or apron hem from inside (see "Review fixes", #9).
- Maya's puff rises about 9 cm above the skull (top 1.876 m). That is above the 1.85 m guideline, but it is on purpose
  for her silhouette ("pulled up curls").
- Cal's fedora crown is `5A3426`, darker than the brief's `925134` (see #7 below). The HUD swatch may need to follow.
- Ears are simple (bowl plus rim) and the feet have no toe definition. Lips have no teeth and there is no facial rig,
  as the brief says.
- The renders use a stand-in lobby (peach wall, teal counter, warm area lights), not the real Unreal lighting.

## Review fixes (review fix 1, against `review/REVIEW_P1.md`)
Status per review item. "Anim" items belong to the animator and are only listed. Before/after renders are in
`review/fix1/` (`*_ba.png` = before on top, after below). The checks are in `review/fix1/verify.json` (re-imported
FBX: 24 bones with the same names, parents, heads and directions as `SKELETON`; `check_rig` OK; 6 slots; 0 loose
vertices; 0 zero-area faces) and `review/fix1/clip_Sam_Ria_Dot.json` (layer flips in the real anims).
The backup of the pre-fix scripts, characters and textures is in `art/backup_p1/`.

| # | Item | Status | What was done / why not |
|---|---|---|---|
| 1 | Sam blazer / shirt / tie | **Fixed** | Blazer faces inside the V are deleted (a real hole). The shirt is its own layer 8 mm under the blazer, and the tie sits 4 mm off the shirt. Shirt, tie, collar, lapels and placket all copy their weights from one hidden torso surface (nearest face, barycentric), so the three layers deform identically. In A_Idle, no blazer shards show through the shirt or tie (`fix1/chest_Sam.png`). `clip.py` still counts 6-13 blazer-vs-atlas vertices at the inner shirt-collar edge behind the lapel (z 1.44; was 13-18 plus 11-21 hair/skin flips at the collar). These are hidden under the lapel and don't show in the chest or counter renders. |
| 2 | Dot bib / straps | **Fixed** | Smock faces covered by the apron are deleted (8 mm inside the bib outline, 1.6 cm inside the skirt). The bib sits 12 mm off the smock, is placed by rays from inside the body (so the skirt can't snap onto the smock hem), and uses the torso weights. The placket and button now start above the bib top (z 1.30/1.36). The straps start 3 cm behind the bib top, so they join it. `fix1/bib_Dot.png` shows A_IdleStaff / A_Clean. Residual: one small teal fleck at the bib's left edge in A_IdleStaff at close range. |
| 3 | Balloon shoulders, tube sleeves | **Fixed** | Torso shoulder half-width -2.5 cm (women) / -1.5 cm (men). Sleeve cap clamped below the shoulder line (z 1.44 at y .18) and smooth-unioned into the torso (k 3.5 cm). Sleeves taper 97/100% deltoid, 85% above the elbow, 92% forearm, 75% wrist. Joints stay on the skeleton. |
| 4 | Heads read small | **Fixed** | Everything on the head (cap, brows, eyes, lids, ears, hair, glasses, earrings, hat, scarf) is scaled 1.12x about (0, 0, 1.55) after skinning, blended by the `head` weight, so the neck stays continuous. The skeleton is untouched. Crown 1.785 m. Hair/hat top ≤ 1.85 m for everyone except Maya's puff (1.876 m, by design). |
| 5 | V chin, smirk | **Fixed** | Jaw +1 cm per side at the angle, rounder and wider. Chin shortened 0.8 cm with radius ×1.5. Rounder cheeks. Mouth corners lifted into a relaxed neutral or soft smile (no one-sided smirk), with a corner tuck. Eyes stay 1.15x, and the upper lid is opened a little so they look friendlier. |
| 6 | Ben mouth | **Fixed** | The beard shell is now cut by a mask with an open mouth window about 5 cm wide, so both lips are fully visible. The philtrum is cleared and the beard stops under the jaw. A separate lofted moustache sits about 3 mm above the upper lip and joins the beard at the corners. |
| 7 | Cal hat | **Fixed (colour differs from the review)** | Lower, tapered crown with a centre crease, two front pinches and a brim that snaps down at the front and up at the sides. It reads as a fedora. The crown swatch is `5A3426`, darker than the review's suggested `6B3D2A`, because `6B3D2A` still read salmon under the reviewer's warm top light. Band and brim stay `AF6C3F`. **Coordinator: decide whether the HUD swatch should follow.** |
| 8 | Open neck at the collar back | **Fixed** | The jacket top is now closed: a flat neckline at z ≈ 1.466 under the jaw, and the neck goes into it, with no hole to see into. Collar rings are rebuilt from the neckline with a gap of 3 mm or less to the neck. Hidden overlapping faces (torso inside the neck, neck below the jacket) are deleted. The striped "teeth" (overlapping neck rows) are fixed in `head.py`. I did this with a closed top, not the 1.5 cm facing strip the review asked for. |
| 9 | Hems split at the back when walking | **Fixed, small residual** | Torso and coat hems are one ring with no seam. Below the waist, the weights are pelvis 0.6 plus thighs blended by smoothstep across y ±6 cm (centre 50/50, so the halves can't tear apart), and the sides take a little more thigh. The apron skirt is 0.7 pelvis / 0.15 + 0.15 thighs. Open fronts show trouser fabric (not the yellow top) inside the opening below the waist. Trouser legs are tucked 7 mm in wherever a coat, smock or apron covers them at rest (hidden there), so the stepping thigh pokes through less. Walk-backs: `fix1/walk_back_*.png`. Residual: at the deepest point of the stride, `clip.py` still finds about 10 trouser-front vertices crossing the coat or apron hem at the thigh (z 0.61-0.82; Sam 9, Dot 9 apron + 5 smock, Ria 0). This doesn't show in the side or back walk renders. |
| 10 | Walk at game speed | Anim | Not mine (animator / game speed). |
| 11 | Faceted, planky hair | **Fixed** | Long hair (June, Ria) is rebuilt as one smooth sculpted mass with lock grooves and a clean parting. It sits 1-2 cm off the skull and is shaded along the flow. Short hair uses 7-sided clumps on a thicker cap. Maya has about 25 larger, rounder curls. I did not add the Catmull-Clark/decimate pass: the mass approach removed the planks and stays within budget. Residual: the hairline edge is slightly stepped at close range. |
| 12 | Dark hair reads ashy | **Fixed** | `texgen.py` hair: roughness 0.62 with calmer variation, normal ×0.5, BaseColor 25% darker at the roots (V gradient), AO 0.6 at the roots. |
| 13 | Fabric reads as felt | **Fixed** | `fabric_twill` and `fabric_cotton` normal halved, twill roughness 0.72-0.78, ±4% low-frequency value variation. Modelled 2.5 mm seam grooves at the side and the shoulder. There is no separate armhole groove, because the sleeve now blends into the torso. |
| 14 | Face variety, Dot older | **Fixed** | Per-character head presets: jaw width/out, chin, cheek roundness, eye spacing, nose width, lips, smile, lid height. Ben and Sam have broad jaws and wider noses. June has round cheeks. Maya has fuller lips and a wider nose. Ria has a narrow face and high brows. Dot has nasolabial creases, a soft jowl, heavier lids, a softer jaw and grey at the temples (small `hair_grey` locks under the scarf). |
| 15 | Dot A_Clean readability | Anim, plus the rag (mine) | Motion is for the animator. I added the character side: a folded cleaning cloth (about 9×20 cm, `fabric_cotton__F2E6CF`, about 280 tris, 100% `hand_l`) in Dot's left hand. It lies on the palm under the curled fingers and hangs past the fingertips (`fix1/walk_side_Dot.png`). |
| 16 | Wiping hand sinks | Anim | Not mine. |
| 17 | Caddy cuts the calf | Anim | Not mine. |
| 18 | Ria's hair into the coat | **Fixed** | The new hair mass is cut 1.5 cm off the body SDF and is fuller at the nape, so it falls over the stand-off collar. Below z 1.50→1.42, the hair is weighted 60% `spine_03` / 40% `neck`, rising to 90% `spine_03` further down (`hair_low_rule`). Hair-vs-coat flips went from 37-50 to 0 for Ria and from 16-21 to 0 for Sam. A ray probe from behind found no coat showing through the hair in any A_Walk or A_Idle frame (Ria, June). Ria still has an 8 mm hair-vs-scalp touch at the parting. |
| 19 | Dot's apron tie floats | **Fixed** | The waistband sits 2.5 mm off the smock and uses the torso weights. |
| 20 | Soles under the floor | Anim | Not mine (a toe pivot in walk/idle). |
| 21 | Loose verts | **Fixed** | `cleanup_mesh` deletes loose vertices before export (0 in every mesh). |
| 22 | Zero-area faces | **Fixed** | `bmesh.ops.dissolve_degenerate(dist=1e-5)` before export (0 in every mesh). |
| 23 | Cal's camera sticks out | **Fixed** | Camera body pulled in against the chest with a shorter lens (lens front about 7 cm off the chest, was about 15 cm), tilted 10° down, still rigid on `spine_03`. |
| 24 | "Lollipop" head/neck from behind | **Partly** | Solved mostly by #4 and #11. The male neck is 1 cm wider (Ben/Sam 0.063, Cal 0.060). The jacket top closes around the neck. I did not add separate nape hair that tapers into the collar. |

Other changes: `palette.py` gets a new atlas swatch `hair_grey` (`857D76`), and `hat_brown` is now `5A3426`.
Textures were regenerated: `hair`, `fabric_twill`, `fabric_cotton`, `char_atlas`. `charkit.py`, the skeleton and the
export settings are unchanged. `stats.json` `tris` counts are taken before the final cleanup pass; the table above
uses the re-imported FBX counts.
