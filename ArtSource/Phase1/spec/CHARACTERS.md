# Last Stop Motel: Phase 1 character brief (guests + Dot)

Style (locked by Noble): stylized-real "sun-faded Route 66". Real-world proportions, softened and slightly chunky, clean PBR,
readable at 2-4 m in under a second. Warm, grounded, a little humorous. Not toy-like, not chibi, not photoreal, never uncanny.
Benchmarks: TCG Card Shop Simulator and Waterpark Simulator customers (simple, friendly, clean stylized people with
clear silhouettes and flat-ish colour blocks), pushed one notch more grounded to match our Phase 0 props
(see /home/claude/art/phase0/final/*.png for the room and desk they will stand in).

## Where they appear in the game
- Guests stand at the front desk, across a counter whose top is 107.5 cm high, about 1.2-2 m from the player's eye
  (player eye ~165 cm). The player sees mostly chest-up: FACE, HAIR, SHOULDERS and HANDS matter most.
- They then walk along the outdoor walkway to a room door (seen from 3-15 m, full body, from behind and side).
- Dot (housekeeper) walks to a room, stands inside it "cleaning" for ~20 s, then walks back to the lobby.
- One guest is visible at a time. Performance budget per character: 12k-20k triangles total, max 6 material slots,
  textures at most 1024^2 for unique maps.

## Technical rules (all characters)
- Use /home/claude/art/scripts/charkit.py: build_armature() for the shared skeleton (do NOT change bone names, positions
  or hierarchy), cmat('<material>__<HEX>') for materials, limit_weights(), check_rig(), export_character().
- Faces Blender +X, feet on z=0, left = +Y. Height to top of head (without hair/hat) ~1.76 m; hair adds 2-6 cm.
  Optional overall scale variation is done in-game (0.94-1.04), not in the mesh.
- All 7 meshes are skinned to the same rest pose. Bodies may vary in girth/silhouette (clothes, belly, shoulders), but
  joints must sit at the skeleton's joints so the shared animations deform them cleanly.
- Max 4 influences per vertex, all vertices weighted, smooth weights at shoulders/hips/knees/elbows/neck.
  Rigid things (glasses, hat brim, earrings, buttons, suitcase, caddy) are 100% on one bone.
- Carried props: every guest carries a small travel bag/suitcase in the RIGHT hand (Blender -Y side), handle in the
  closed fist, bottom ~25-35 cm off the floor at rest; skinned 100% to bone 'prop_r'. Dot carries a cleaning caddy
  (blue tub 3E7CB1 + spray bottle F2E6CF with red C2493C trigger) the same way. Vary the bags per guest.
- Hands: simple but real (mitten with separate thumb, fingers suggested by 1-2 grooves), relaxed curl. Right hand
  closed around the handle.
- Eyes must read at 2 m: slightly larger than real (about 1.15x), real geometry (eyeball spheres with an 'eye' texture:
  sclera, iris, pupil, catchlight), modelled lids, brows as solid shapes in the hair material. Nose, lips and ears as
  soft modelled forms. No facial rig.
- Materials: only CHAR_MATERIALS in charkit.py (tint via '__HEX' suffix). You create their textures (tileable, 1 UV unit
  = 1 m for fabrics/denim/leather; skin, hair and eye may use their own 0-1 UVs) into /home/claude/art/phase1/textures as
  <name>_BaseColor.png (sRGB, near-neutral light grey/white for tintables so the tint gives the colour),
  <name>_ORM.png (R=AO, G=roughness, B=metallic), <name>_Normal.png (OpenGL) and <name>_Normal_DX.png (green flipped).
  You may borrow helpers from /home/claude/art/scripts/materials/texlib.py (numpy + Pillow, tiling noise), but write
  into the phase1 textures folder.

## The cast (colours are the game's current ones; keep them so the HUD and the old silhouettes still match)
Each person must be recognisable from the others by silhouette + colour alone.
1. **June Ellis** (Road trip). Rust jacket BA4D32 with a tan collar E3B47B, hair 472E2A long (past the shoulders), skin
   CD895F, small gold earrings. Bag: a soft canvas duffel. Easy-going.
2. **Ben Ortiz** (Field engineer). Teal work jacket 217578, hair 272629 short, skin B77455, glasses, a short beard.
   Bag: a hard-shell tool-style case. Practical, a bit tired.
3. **Maya Reed** (Weekend traveler). Orange jacket BE7634, hair 2C2324 voluminous curls/natural hair pulled up
   (the current placeholder has a row of curls across the top), skin 89513B. Bag: a small rolling-free weekender.
4. **Ria Shah** (Road trip). Plum jacket 84628A, hair 28202A long, skin AD6D48, glasses, earrings. Bag: a leather tote.
5. **Cal Bennett** (Photographer). Blue jacket 445B83, auburn hair 814324, skin E3AE86, a brown hat 925134 with a
   lighter band/brim AF6C3F, camera on a strap across the chest. Bag: a camera case.
6. **Sam Brooks** (Sales rep). Green blazer 3B6955 over a shirt and tie, hair 56413A, skin E3AD8B, glasses, a short beard.
   Bag: a classic brown suitcase 904D30 with tan corners D29450 (as on the placeholder).
7. **Dot** (housekeeper, the player's employee). Teal work smock 2F7F86, cream apron F2E6CF with a pocket, red
   headscarf C2493C knotted at the back, hair 3A2A24, skin C98B62, comfortable shoes. Carries the cleaning caddy.
   Warm, capable, a little older than the guests.
Trousers default to denim/twill in 354455 / 303C4D; shoes leather 452F28 with soles C9A37A. Vary these a little per
person (e.g. Sam: dark grey suit trousers; June: jeans; Dot: dark slacks).

## Animations (shared skeleton, in place, no root motion; 30 fps; loops start and end on the same pose)
- **A_Idle** (guests at the counter): 4 s loop. Weight shift, breathing, an occasional small head turn, bag hand still
  holding the bag (arm hangs, bag still). Calm, not fidgety.
- **A_Walk** (everyone): ONE cycle = two steps = 1.92 m of travel (the game moves them 3.6-4.4 m/s and drives the
  animation time from distance travelled, so stride length must be exactly 0.96 m per step). 30 frames per cycle.
  Frame 0: left foot forward contact... pick any phase, but document which frame is which contact in ANIMS.md.
  Right arm (bag) swings little (~6 deg), left arm swings freely (~20 deg), slight bob, hips/shoulders counter-rotate.
  Brisk, purposeful.
- **A_Clean** (Dot in a room): 3 s loop: wiping/tidying motion with the left hand at waist height, small steps or
  weight shifts, looking at the work. Right hand keeps the caddy.
- **A_IdleStaff** (Dot waiting in the lobby): 4 s loop, relaxed, caddy in right hand.
Export each with charkit.export_anim(arm, action, name).
