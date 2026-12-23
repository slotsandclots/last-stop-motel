# Art, animation and cinematics handover to Codex

Written 2026-12-23 by Claude for Codex (OpenAI), at the request of Noble, the project's owner.

From this date Codex owns all visual work on Last Stop Motel. Claude keeps the game's rules and systems. This document says what exists, where it is, how it works, what is unfinished, and what nobody has tested.

**How far to trust it.** Facts about files, code and branches were read from the repository or from Noble's PC (read only) on 2026-12-23. Things that were not checked are marked **unverified**. Quotes are Noble's own words. Anything called "Claude's choice" was never confirmed by Noble, so Codex is free to change it.

## Contents

0. [Start here](#0-start-here)
1. [Project and artistic direction](#1-project-and-artistic-direction)
2. [3D modelling and assets](#2-3d-modelling-and-assets)
3. [Characters and animation](#3-characters-and-animation)
4. [Cinematics](#4-cinematics)
5. [Unreal Engine integration](#5-unreal-engine-integration)
6. [External tools and resources](#6-external-tools-and-resources)
7. [Current development status](#7-current-development-status)
8. [Who owns what](#8-who-owns-what)
9. [Things that would otherwise be lost](#9-things-that-would-otherwise-be-lost)

---

## 0. Start here

### The five facts that matter most

1. **The scenery is built by C++ code, not placed in the editor.** Code makes boxes and cylinders, then hangs finished models over them and hides the boxes. A hidden box still does the clicking and the collision. **Never delete, rename or untag a placeholder.** See [5.3](#53-how-art-is-attached-to-the-game).
2. **`Content/Maps/OpeningShift.umap` stores the built scenery.** After changing any code that builds scenery, open and save the map again. It is binary and cannot be merged, so only one branch at a time may change it.
3. **Unmerged art exists on several branches, and some of it has never been imported into Unreal.** See the table below.
4. **Noble's PC blue-screened on 2026-12-22 during a playtest.** Noble then chose "Resume in the cloud only". Get Noble's go-ahead before building, importing, playtesting or rendering on the PC, and never run two Unreal projects at once.
5. **`main` is protected by Noble's standing rule.** Every change goes through a pull request. Free assets only.

### Branches and commits

All on `github.com/slotsandclots/last-stop-motel`.

| Branch | Commit | Pull request | What it is | State |
|---|---|---|---|---|
| `main` | `bcd1bd5` | - | Everything merged so far | Playtest 299 of 299 on the debug menu branch it was merged from |
| `slots/project-thread-i4m1vy` | see its pull request | this document | This document, and the ice machine model that existed only on the PC | Safe to merge at any time |
| `claude/project-thread-b9p5sn` | `946610f` | [#60](https://github.com/slotsandclots/last-stop-motel/pull/60) | **Newest opening cinematic** | Not compiled, imported or filmed in Unreal. **Do not merge yet** |
| `claude/project-thread-fy6via` | `91c591e` | [#64](https://github.com/slotsandclots/last-stop-motel/pull/64) | **Newest characters, faces and movement** | Not compiled or imported in Unreal. **Do not merge yet** |
| `claude/round-four` | `a6dff7c` | [#58](https://github.com/slotsandclots/last-stop-motel/pull/58) | Gameplay: night auditor, breakfast counter, swimming pool | Built; 331 of 331 twice, but the last commit (looks only) still needs one full playtest |
| `slots/project-thread-t9ad5b` | `507d968` | [#63](https://github.com/slotsandclots/last-stop-motel/pull/63) | 200 re-recorded voice lines | Voices approved by Noble from samples. Not built or played in Unreal |
| `claude/project-thread-ia63h8` | `c9b03b1` | none | An earlier import of eight characters (VIP walks, "round 3") | 289 of 289, but **superseded by #64**: its steps are too quick, up to 200 a minute |

`claude/project-thread-ulws63` is the same commit as `claude/round-four`. It is the branch left checked out in `F:\Last Stop Motel` on the PC.

**Conflicts**

- **#58 and #64 conflict in one place:** the `#include` lines in `MotelSite.h`. Keep all four lines (`FaceBook.h`, `Pool.h`, `Breakfast.h`, `NightDesk.h`).
- Every other pair of open pull requests merges with no text conflict.
- Clean merges can still break. #58 and #60 both edit `ShiftHUD.cpp` and `Opening.cpp`. #58 and #64 both edit `MotelSite.cpp`, `Travelers.cpp`, `PlayCheck.cpp` and `LogicChecks.cpp`. Build and playtest them joined.

**Old branches, kept but not needed.**

| Branch | Commit | Note |
|---|---|---|
| `claude/night`, `claude/breakfast`, `claude/pool` | `42364e8`, `3f5bee5`, `79c701a` | Contained in `claude/round-four` |
| `claude/mpfb-ben` | `50f13b3` | First MPFB test character |
| `claude/project-thread-t2f4wf`, `claude/project-thread-bpt39l` | `6253914`, `555efd7` | Old art pull requests, replaced by #37. They hold `RESOURCE_INDEX.md`, a list of free art sources that is not on `main` |
| `claude/motel-rating` | `7c7911c` | Gameplay |

All other branches are fully merged.

### Suggested first steps

1. Read this section and sections 5 and 8.
2. Get Noble's go-ahead to use the PC.
3. Install Git LFS, clone, and run `git lfs pull` (about 1.4 GB for `main`).
4. Wait for #58 and #63 to merge (Claude's), then merge `main` into #60 and #64. **#58 already changes the map**, so saving it earlier on #64 guarantees a conflict that cannot be merged.
5. Finish the two waiting imports ([7.2](#72-partly-complete)), one at a time, each followed by a playtest.
6. Film the opening and show Noble real Unreal footage.

---

## 1. Project and artistic direction

Last Stop Motel is a first-person management game. The player buys a run-down roadside motel on Route 66 and fixes it up by hand: checking guests in, cleaning rooms, repairing and expanding.

### 1.1 Visual style

- **"Stylized-real, sun-faded Route 66."** Confirmed by Noble on 2026-12-20. Real-world proportions, softened and slightly chunky, clean materials, warm and a little humorous. Not toy-like and not photoreal.
- **Benchmarks named by Noble:** TCG Card Shop Simulator (Steam 3070070) and Waterpark Simulator (Steam 3293260). They are benchmarks for quality, not games to copy.
- **Full style sheet:** `ArtSource/Phase0/spec/STYLE.md`. It covers bevels, triangle budgets, materials and pivots.

| Colour | Hex | Used for |
|---|---|---|
| Door teal | `#1D8283` | Doors, brand colour |
| Stucco terracotta | `#CD7342` | Walls |
| Cream | `#FFEECE` | Trim, text |
| Sunset gold | `#F7B451` | Highlights |
| Deep teal | `#1F6E73` | Uniforms, accents |
| Walnut | `#6B4130` | Wood |
| Rust | `#B93F29` | Warnings, accents |
| UI navy | `#08202A` | Panels |

Things the player can use sit one step brighter than the scenery around them.

### 1.2 Decisions Noble has made

| Date | Decision |
|---|---|
| 2026-12-20 | Style and palette above |
| 2026-12-20 | Art is made in-house. No hired artists |
| 2026-12-20 | `main` is protected; pull requests only |
| 2026-12-21 | **Free assets only**, no paid packs |
| 2026-12-21 | MetaHuman and Megascans were considered and dropped: "Let's just continue with Blender" |
| 2026-12-21 | Ordinary guests come from a generator. Unique and VIP guests are sculpted by hand |
| 2026-12-22 | On the reworked VIPs: "YES the after models look way better". Keep that look: hand-made hair, held props, own poses |
| 2026-12-22 | Opening: "keep the very first iteration of the scene with the motel in the shot for most of the time and then the fast montage of the fixing" |
| 2026-12-22 | Opening: "Deeper voice and improve the animations a lot more" |
| 2026-12-22 | "voices are perfect, I think modeling and animation is probably the biggest gaps" |
| 2026-12-22 | After the blue screen: "Resume in the cloud only" |

**Feedback worth remembering**

- Early characters were "way far away from TCG or Waterpark".
- The VIPs' first version was "a bit janky".
- On the opening: "movement still stiff", and "The hand was twisting wrong when he was holding his head".
- Noble prefers short cycles, with things on screen quickly, over long art phases.
- Noble's project rules ask for at least one independent reviewer at all times, debug menus so they can fine-tune things themselves, and temporary files cleaned off the PC when work ends.

**Claude's choices, not Noble's.** The teal pickup, the bearded owner in a red cap and denim, both spoken lines in the opening, the closed window in Room 101, and almost every individual prop design.

### 1.3 Technical constraints and performance

- Noble has not chosen a minimum graphics card or a visible time of day. Both are open questions.
- The lighting notes assume a GTX 1050 as the low end. That is an assumption.
- Lumen, virtual shadow maps, static lighting and distance fields are **off** in `Config/DefaultEngine.ini`.
- Triangle budgets: small prop 300 to 3,000; furniture 2,000 to 12,000; bedding up to 15,000; ordinary guest up to 30,000.
- Material slots: at most 10 on ordinary generated guests.
- **The VIPs and some staff are far over budget on #64**, because of their hand-made hair. Triangles and slots: Marge 131,338 and 20; Saint 131,086 and 15; Lorenzo 116,918 and 13; Rusty 107,657 and 12; Buck 90,775 and 12; Opal 89,955 and 12; Runner 80,168 and 13; Bride 78,987 and 14; Ghost 74,270 and 13. `main` is mostly the same. The import scripts set up no simpler versions for distance (no LODs) and no Nanite.
- `Play Demo.cmd` caps the game at 90 frames a second and the playtest at 60. **Speed is almost untested.** One rough test at the front desk (#37, 1920 × 1080, RTX 4090) gave 226 to 342 frames a second, with no measurable cost from the art. That was before the VIPs, the outdoor models and the opening. Nothing has been measured since, and never on a slower PC.
- PC used for all Unreal work: Ryzen 7 5800X3D, RTX 4090, 32 GB memory, Windows 11.

---

## 2. 3D modelling and assets

### 2.1 Where everything is

| Set | Source (Blender, FBX, textures) | In Unreal | Imported by |
|---|---|---|---|
| Room 101 and front desk, 29 props | `ArtSource/Phase0` | `Content/Art/Phase0` | `Tools/ImportArt.py` |
| First characters, replaced but still a fallback | `ArtSource/Phase1` | `Content/Art/Phase1` | `Tools/ImportCharacters.py` |
| Current characters | `ArtSource/Phase2` | `Content/Art/Phase2` | `Tools/ImportPhase2.py` |
| Outdoors, lobby and yard: 36 models, 14 surfaces | `ArtSource/Phase3` | `Content/Art/Phase3` | `Tools/ImportExterior.py` |
| Pickup, owner and opening props | `ArtSource/Opening` | `Content/Art/Opening` | `Tools/ImportOpening.py` |
| Ice machine from aRigStudio | `ArtSource/aRigStudio/Motel_IceMachine` | not imported | none |

Each folder has a README or notes beside its files.

### 2.2 Blender projects and scripts

- Props in Phase 0 have one `.blend` each, in `ArtSource/Phase0/props/<Slot>/`.
- Phase 1 and the seven hand-made Phase 2 characters have one `.blend` each in their own folder.
- Phase 3 has **no `.blend`**. Its models are written by `models.py` and `props.py`, which also produce a `.blend` when they run. The FBX files are in the repository.
- The opening's `.blend` files are in `ArtSource/Opening/source`.
- On #64, `ArtSource/Phase2/Source` holds the working `.blend` files for every character: `build/<Name>/work` for the hand-made ones, `generated_build/<Name>` for all others. `char.blend` is the master and `prep.blend` is the body before animation. `main` has only the seven hand-made ones.

Main scripts:

| Script | Makes |
|---|---|
| `ArtSource/Phase0/scripts/artkit.py` | Shared modelling kit, material library, FBX export |
| `ArtSource/Phase0/scripts/materials` | Textures |
| `ArtSource/Phase0/scripts/lighting/lookdev.py` | Lighting test scene |
| `ArtSource/Phase1/scripts/charkit.py` | First character kit and 24-bone skeleton |
| `ArtSource/Phase3/scripts/surfaces.py` | 14 tiling surfaces |
| `ArtSource/Phase3/scripts/models.py`, `props.py` | Outdoor, lobby and yard models |
| `ArtSource/Phase3/scripts/scene.py` | Blender render of the site, laid out like the game |
| `Tools/Art/motel_dressing.py` | Writes `Source/LastStopMotel/DressingData.h`, the small lived-in props |
| `Tools/Art/room_themes.py` | Writes `ThemeData.h` and `SuiteData.h`, the room themes and suites |
| `Tools/Art/preview_motel.py` | Preview picture |

**The scripts contain fixed paths.** They were written for a cloud machine and refer to folders such as `/home/claude/art/...`, `/home/claude/bvenv` and `/tmp/own`. Change those paths, or recreate the folders, before running anything.

They run in Blender's Python module (`bpy` 5.3). The installed Blender on the PC is 5.2. A `.blend` saved by 5.3 may not open correctly in 5.2 (**unverified**), so install 5.3 for this work.

### 2.3 Conventions

| Subject | Rule |
|---|---|
| Units | Blender in metres, Unreal in centimetres |
| Axes | Blender (x, y, z) = Unreal (X, -Y, Z) / 100 |
| Facing | Characters and props face +X. The motel's front faces -X |
| Origin | A prop's origin is the pivot of the placeholder it replaces. A character's origin is on the floor |
| Fit | `ArtSource/Phase0/spec/fit_boxes.json` gives each slot's box. Stay within 5 cm and fill at least about 80% |
| Export | FBX, one file per slot, named `SM_<Slot>.fbx`. Characters are `SK_<Name>.fbx` |
| Collision | None in the art. The placeholder keeps it |
| Texture scale | Tiling surfaces: 1 UV unit = 1 metre |
| Textures | `<material>_BaseColor` (sRGB), `<material>_ORM` (linear: ambient occlusion, roughness, metal), `<material>_Normal_DX`. Phase 3 surfaces use `<name>_D` and `<name>_NR` |
| Slot names | `<material>` or `<material>__<HEX>`, where the hex becomes the tint |

**Materials in Unreal**

- `M_Motel_Master` is the master for props and characters. Each slot becomes `MI_<slot>`, with a `Tint` and a `Glow` parameter.
- `M_Character_Masked` is used for slots ending in `_hair` or `_browlash`: two-sided cards cut out by transparency.
- Phase 3 surfaces have their own materials, `/Game/Art/Phase3/Materials/MI_<name>`. They follow the world, not the object, so they only suit parts that never move.

**Key dimensions.** Rooms repeat every 460 cm along Y, with an extra 320 cm gap between Room 104 and the new wing (`MotelPlan::RoomY`). The vanity top is at Z 95 and the front desk's top at Z 107.5. Layout numbers are in the `MotelPlan` namespace in `Growth.h`.

### 2.4 Adding or replacing a model

**Replacing a model that already has a slot**

1. Model it round the same pivot and size.
2. Export over the FBX in `ArtSource`.
3. Run the matching import script ([5.5](#55-importing-art)).
4. Check the script's log in `Saved/`. Each script compares sizes and lists problems.
5. Open and save the `OpeningShift` map, then playtest.

**Giving a plain shape its first model**

1. Find the `Build...` function that makes it.
2. Note `BuiltParts.Num()` before its boxes are made.
3. After them, call `Dress()` or `PlaceArt()` with a new slot name, the pivot and that number.
4. If the shape belongs to a group that moves or hides, pass that group, so the model does the same.
5. Name it `Site_<Something>` to load from Phase 3, or anything else to load from Phase 0.
6. List it in the right file. Phase 0 reads `ArtSource/Phase0/spec/fit_boxes.json` and takes files from `Phase0/props/<Slot>/`. Phase 3 reads `ArtSource/Phase3/models.json`, which also holds the expected size, and takes files from `Phase3/props/<Slot>/`. **A slot that is not listed is skipped without a warning.**
7. Import, save the map, playtest.

If the model is missing, the placeholder shows instead. A missing asset never breaks the game.

### 2.5 Finished, temporary, and needing replacement

| Item | State |
|---|---|
| Room 101 set, front desk | Finished, in game |
| Motel exterior, sign, desert, road fence | Finished, in game |
| Lobby furniture, coffee bar, benches, machines, bins, station wagon | In game |
| Pickup and roadside props in the opening | In game |
| **Swimming pool, breakfast counter, night desk** (#58) | **Plain shapes.** No models or slots yet. Water is a flat colour |
| **Car show cars** | **Plain blocks** |
| Weekend event tents, stalls and crates | Plain shapes |
| Gold stars, fame banner, notice boards, crates, parcels | Plain shapes |
| Suites and room themes | Mostly plain shapes and colours |
| Giant donut, neon sign, work boards (`Works.cpp`) | Plain shapes |
| Stockroom shelves and cases, cart and tools, carried box | Plain shapes |
| Lost and found, hall of fame, things that break down, closed wing's boards, refurbished pieces | Plain shapes |
| Snacks and cans in the machines, most small lived-in props | Plain shapes. Only 14 of the dressing placements have models |
| Bride and Groom | Models imported and used by `Events.cpp` |
| Ice machine from aRigStudio | Unused alternative. The game uses `Site_IceMachine` |
| First-person hands | **Do not exist** ([3.6](#36-first-person-hands-and-object-handling)) |
| Phase 1 characters | Obsolete, but still the fallback if a Phase 2 character is missing. Keep |

To see what is still plain, search the code for `Box(`, `Round(` and `Tube`. To see every placeholder in the editor, tick **Show Placeholders** on `BP_RoadsideMotel`.

### 2.6 Third-party assets and licences

| Source | Used for | Licence |
|---|---|---|
| MakeHuman community assets, through MPFB 2.0.18 | Bodies, skin, clothes, hair, eyes | CC0. The add-on's own code is GPL, which does not affect exported models |
| Quaternius Universal Animation Library 1 and 2 | Bases for idles and walks | CC0 |
| CMU Motion Capture Database | The owner's movement in the opening, and the newest character movement | Free for commercial use, **not CC0. Credit required** |
| Oswald, Barlow Condensed | UI style frame | SIL Open Font Licence, texts in `ArtSource/Phase0/ui/fonts` |
| Voices (Claude's area): Kokoro on `main`, Qwen3-TTS once #63 merges | Speech | Apache 2.0, both |
| Everything else | Props, buildings, surfaces | Made for this game |

- **Credit line that must appear in the game's credits:** "The data used in this project was obtained from mocap.cs.cmu.edu. The database was created with funding from NSF EIA-0196217." **The game does not show it yet.** Noble has not been told that the guests on #64 use this data too. The recordings must not be resold as motion data.
- **Do not use** these items from the MakeHuman packs. They are not CC0: `o4saken_long01`, `elvs_reverse_french_braid_bun`, `sonntag78_junglebook_hair`, `culturalibre_heroine_boots_4`.
- Dale's and Handy's cap comes from a MakeHuman asset named `toigo_maga_hat`. Its lettering was painted out. Keep it that way.
- Each hand-made character has an `ASSETS.md` listing every source. Generated ones share `ArtSource/Phase2/Generated/ASSETS.md`.
- Steam's content survey asks about AI-generated content. The voices will need declaring.

---

## 3. Characters and animation

### 3.1 The cast

| Group | Characters (their art id) |
|---|---|
| Hand-made guests | Ben, June, Maya, Ria, Cal, Sam |
| Housekeeper | Dot |
| Generated guests | Opal, Gus, Lena, Dale, Vern, DotK |
| Staff | Clerk, Handy (handyman), Runner (stock runner) |
| VIPs | Rusty, Marge, Buck, Saint, Pip, Ghost, Lorenzo |
| Wedding | Bride, Groom |
| Opening | Owner, built from generated guest G01 |

- The guest **Dot Kowalski** uses the id `DotK`. **Dot** is the housekeeper.
- The guest **The Gravel Saints** uses the id `Saint`.
- Keep G01 out of the guest cast, because he is the owner's base.
- Guests G01 to G12 were generated as a test and are not in the game.

### 3.2 How a character is made

1. **Body.** MPFB 2.0.18 in Blender builds a body from MakeHuman data.
2. **Look.** Scripts choose or shape the face, skin, clothes and hair, and recolour them to the palette. Ordinary guests are described by a short brief or a random seed.
3. **VIPs** also get hand-made hair, clothing details and a prop, using `vipkit.py`.
4. **Rig.** MPFB's `game_engine` skeleton: 53 bones, at most 4 influences per vertex.
5. **Movement** is baked to that skeleton as separate clips.
6. **Export** to FBX, then measure walk speed and foot contact into `GAITS.md`.
7. **Checks** cover size, facing, weights, triangles, slots, foot height and sliding.
8. **Import** with `Tools/ImportPhase2.py`.

| Script | Job |
|---|---|
| `generate.py` | Runs the whole chain for generated characters: `--briefs` for the named ones, or `--seed` and `--count` |
| `gen_briefs.py`, `gen_pools.py` | Who the named characters are; the pools of clothes, hair and colours |
| `genbuild.py`, `genshared.py` | Build a generated character; make shared textures |
| `build.py`, `prep.py`, `rig.py` | Build the hand-made cast |
| `vipkit.py` | VIP hair, clothing details and props |
| `anim.py`, `anim_clerk.py`, `anim_crew.py`, `anim_vip.py` | Hand-keyed and retargeted clips |
| `anim_cap.py`, `mocap.py` | Movement from motion capture |
| `cap_cast.py` | Which recording, and which seconds of it, each person uses |
| `face.py` | Moving faces |
| `export.py`, `measure.py`, `verify.py`, `checks.py` | Export and quality checks |

**Where they are:** `ArtSource/Phase2/Source/scripts/phase2`, on #64 only. `main` has none of them. **`ArtSource/Phase2/Source/README.md` is the full guide:** what to install, the steps, and the folder layout the scripts expect.

- One hand-made person: `run_char.sh <Name> [first step]`. One generated person: `generate.py --briefs --only <Name>`.
- `face` was added to both at the handover, and neither has been run from start to end with it. The current set was made with `Source/tools/mkall.sh` and `rest.sh`.
- Needed: Python 3.13, `bpy` 5.3.1, numpy, Pillow, MPFB 2.0.18, and the MakeHuman packs (1.2 GB, see [6.2](#62-files-outside-the-repository)). To change only clips, `prep.blend` is enough and the packs are not needed.

### 3.3 Skeleton rules

- Every Phase 2 character has **its own skeleton asset** (`SKEL_<Name>`) with the same 53 bones. Clips are therefore stored per character and are not shared.
- Phase 1 characters share one 24-bone skeleton. The two sets are not compatible.
- Bags and tools held in the right hand are skinned to `hand_r`. VIP left-hand props are separate objects in Blender, named `<Name>_HeldL` and skinned to `hand_l`. In Unreal they are part of the character's one mesh.
- The opening's owner has two extra bones, `toolbox` and `hammer`.

### 3.4 Clips

| Clip | Who | When |
|---|---|---|
| `A_Idle` | Guests | Standing |
| `A_Brisk` | Guests | Walking |
| `A_Talk` | Guests, on #64 | Gestures while speaking |
| `A_Hurry` | Guests | Older jog. Imported, not used by Phase 2 guests |
| `A_IdleStaff` | Staff | Standing |
| `A_Walk` | Staff | Walking |
| `A_Clean` | Dot | Cleaning |
| `A_Serve`, `A_Nap` | Clerk | Serving; asleep at the desk |
| `A_Fix` | Handy | Repairing |
| `A_Stock`, `A_Hold`, `A_Carry`, `A_Cheer`, `A_Phone` | Runner | Filling a shelf; holding a box; carrying; celebrating; ordering |
| `A_Drive`, `A_Arrive`, `A_Pry`, `A_Hammer`, `A_Ladder`, `A_Pull`, `A_Cheer` | Owner | The opening only |

Clips are 30 frames a second. Except for the opening's, they stay in place and loop, with the last frame repeating the first. The owner's clips play once, and `A_Arrive` really walks across the set. In Unreal they are at `<character's folder>/Anims/<clip>`.

### 3.5 Movement and walking speed

Gameplay code moves the character. The animation follows the distance covered.

| Who | Speed in the game | Speed the clip was made for |
|---|---|---|
| Guest arriving | 204 cm/s | 230 cm/s |
| Guest leaving | 265 cm/s | 230 cm/s |
| Housekeeper, handyman | 210 cm/s, in `WalkStaff()` | 210 cm/s |
| Stock runner, empty hands | 260 cm/s | 210 cm/s |
| Stock runner, carrying | 230 cm/s | 210 cm/s |

- `Stride()` in `ArtSlots.cpp` sets the clip's position from distance walked, so feet do not slide if one loop covers **clip length × design speed**.
- The design speeds are `GuestWalkSpeed` and `HousekeeperWalkSpeed` at the top of `ArtSlots.cpp`. **If you change a clip's stride, change its number too.**
- Walking speeds can be changed live in the debug menu (F8).
- **#64 slows guests to 175 cm/s arriving and 230 leaving**, to suit the recorded strides. This is Claude's choice, and walking speed is a gameplay value, so agree it with Claude if you change it again.
- On `main`, clips switch instantly, with no blending. #64 blends them over 0.28 seconds. A missing clip falls back to the idle.
- `CharacterYaw` in `MotelSite.h` turns every character, if an import ever comes in facing the wrong way.

### 3.6 First-person hands and object handling

**There is no hand model.** Chores open a close-up with its own camera. The player drags with the mouse, and the cloth, cup, bin liner, sheet or bulb follows the pointer.

- Rules and input: `HandWork.h`, `HandWork.cpp`. Positions use a 1280 × 720 reference picture.
- What moves on screen: `AMotelSite::UpdateTools()` in `HandWork.cpp`.
- What counts as done, the drag targets and the size of each target belong to gameplay. How it looks belongs to Codex.
- The player has no visible body.
- One thing is already held in view: the delivery box. It is `CarryRig` in `MotelPlayer.cpp`, plain shapes fixed to the camera. New hands must work with it.

A hand rig could be attached at the pointer's world position, which `FHandWork::Ray()` and `AtDepth()` already work out.

### 3.7 Newest character work, state on 2026-12-23

This is #64, branch `claude/project-thread-fy6via`, commit `91c591e`. **None of it has been compiled, imported or seen in Unreal.**

**What it adds**

- New walks, idles and talking gestures for 22 people, from CMU motion capture. Buck, the Bride and the Groom are unchanged.
- Faces that blink, glance, smile, look at the player and move the mouth with the recorded voice.
- Smooth blending between clips.

**How it works in the game**

| Part | Where |
|---|---|
| Blending, one clip at a time, with no animation blueprint | `MotelPoses.h`, `MotelPoses.cpp` |
| When to blink, where to look, mouth shapes worked out from the sound file | `FaceBook.h` |
| Putting that on the character, and playing `A_Talk` | `TickFace()` and `TickFaces()` in `ArtSlots.cpp` |
| When someone is speaking | `AMotelSound::Speaking()` |
| Importing the face shapes | `Tools/ImportPhase2.py` |

The game drives ten face shapes: Blink, Smile, BrowUp, Jaw, Wide, Round, LookL, LookR, LookU, LookD. A character without a `Blink` shape simply keeps a still face.

**To finish it**

1. Build. Look at `MotelPoses.cpp` first if it fails.
2. Remove the old Unreal copies of the changed characters in `Content/Art/Phase2`, because importing over a mesh keeps its old material slots. Git still has them. **Keep `Content/Art/Phase2/Materials/M_Character_Masked`**, because the opening uses it too. Generated characters list their slots in `look.json`; check the seven hand-made ones by eye.
3. Run `Tools/ImportPhase2.py` and read `Saved\Phase2Import.log`.
4. Open and save the `OpeningShift` map.
5. Run the playtest, then **play by hand with the sound on**. The automatic playtest is silent, so it never shows a moving mouth or `A_Talk`.
6. Look for eyes turning the wrong way, bags passing through legs, and grey faces.

**Checked so far:** export checks in Blender for all 22 people, 1,104 checks without Unreal, and an independent code review. Its maker looked at still pictures, not moving video. **An independent art review was started and cut off, so nobody else has passed these clips.**

**Known faults in this set**

- Marge's hips drop 7 cm as she walks. The others drop about 5.
- Lorenzo's fingers do not close on his newspaper, and there is a notch at the back of his neck.
- Pale flecks at the back of Rusty's neck. A visible edge to Ghost's beard. Pip's tripod sits too near the hip.
- Dale's and Handy's cap brims have a ragged corner.
- DotK's thumb still jumps slightly.
- Bags and props can touch clothes by a few centimetres while talking.

**What it replaces.** `main` has the characters from pull request 57. Everything made between that and #64 is obsolete, including `claude/project-thread-ia63h8`.

### 3.8 Known problems

- Honest estimate from review: the cast reaches about 60 to 65% of the benchmark games' look at counter distance. Faces are generic, and free clothing is limited.
- Hair was the weakest point of the VIPs until hand-made strands replaced the cards.
- Still worth checking in the game, from earlier rounds: steps a minute, Marge's basket, Opal's temples, Saint's headband.
- `Tools/ImportPhase2.py` reports one expected problem: Buck is 212.8 cm tall because of his antlers.
- Swimmers at the pool wear everyday clothes and stand still.
- In the older walk code (`WALK` in `anim_vip.py`), a positive lean tips a character **backwards**.

---

## 4. Cinematics

There is one cinematic that takes over the camera: the opening. There are two versions of it.

The five-star ending is a smaller set piece without its own camera. `Fame.cpp` stages the banner, fireworks and confetti, and `ShiftHUD.cpp` draws the story card. The debug menu can show it at any time.

| | On `main` | On #60 (newest) |
|---|---|---|
| Staging | Close-up of each repair | Motel in view, then a fast montage, as Noble asked |
| Owner's movement | Hand-keyed | Motion capture, plus hand-keyed parts |
| Tested in Unreal | Yes, 289 of 289 | **No. Never compiled, imported or filmed** |

The rest of this section describes #60.

### 4.1 How it works

It is **not** a Level Sequence. It runs in C++ on its own clock, inside the normal game level.

| File | Job |
|---|---|
| `Source/LastStopMotel/OpeningPlan.h` | Pure timing: every shot, camera, position, light, fade and caption |
| `Source/LastStopMotel/Opening.cpp` | Builds the set and moves it to match; dust, sparks, planks, bulbs |
| `Source/LastStopMotel/OpeningSound.h` | Makes the music and effects in code |
| `Source/LastStopMotel/ShiftHUD.cpp` | Black bars, captions, title |
| `Source/LastStopMotel/MotelPlayer.cpp` | `CalcCamera()` hands the view to the cinematic |
| `Tests/LogicChecks/OpeningChecks.inl` | Checks the timing without Unreal |

- It plays when a new game starts. It does not play when a save is loaded.
- **E** or a click skips it. **Esc** then **O** plays it again. The debug menu has a shortcut too.
- `PlayOpening()` hides everything gameplay has added to the motel and restores exactly that at the end.
- **Any new object that is visible outdoors or in the lobby must be added to `PlayOpening()`**, or it will appear in the run-down motel.

### 4.2 Shots

Total length 46.16 seconds.

| Starts (s) | Shot | What happens |
|---|---|---|
| 0 | Road | From across the road, the motel behind. The pickup comes down the highway |
| 6 | Turn in | The pickup turns into the lot and stops at 9.7 |
| 10.4 | Boots | Boots land, the camera tilts up, the door slams at 13.9 |
| 14 | Look | One slow push-in behind the owner. "Well. It looked better in the ad." at 16.95 |
| 20 | Sign | The broken sign flickers |
| 22.6 | Boards | A pan along the boarded rooms |
| 25.2 | For sale | The board, and a tumbleweed |
| 27.6 | Hero | Long lens on the owner. "All right. Let's fix this place up." at 29.5 |
| 32.4 | Walk in | From behind, following the owner to reception |
| 36 | Fixing up | One steady wide shot. Ten repairs, 0.44 s each, while a day and a night pass |
| 41.06 | Title | The camera glides into the owner's eyes, and the game begins |

- **Repair order:** sale board, entrance, Room 101, Room 102, Room 103, weeds, junk, gutter, letters, power.
- **Transitions:** straight cuts between shots, except from Fixing up to Title, which is one continuous move; a fade up from black at the start; one blink at 44.66 s as the camera reaches the owner's eyes.
- **Lighting:** `FOpeningPlan::Sun()` sets the sun, sky and moon for every moment. It ends on the game's normal daylight. A soft lamp lights the owner's face in the Hero shot only.
- **Camera:** every position and lens is in `FOpeningPlan::Camera()`, with a slight hand-held drift.

### 4.3 The clock is shared. Read this before changing any time

These must agree with each other:

1. The shot times in `OpeningPlan.h`
2. The owner's clips. `A_Arrive` starts at 10.4 s on the film's clock and is animated in the set's own space
3. Footstep, clap, door and thump times in `OpeningSound.h`
4. The mouth, which follows the two recorded lines through `SAY` in `act.py`

So changing a shot's time, or where the owner stands, means running `perform.py` and `export.py` again and updating the sound times.

The cameras also assume the building, sign, lot and player start stay where they are.

### 4.4 Source files

All in `ArtSource/Opening`, on #60's branch.

| File | Job |
|---|---|
| `source/perform.py` | Bakes all seven clips |
| `source/play.py` | The performance, built from motion capture takes |
| `source/cap.py`, `mocap.py` | Fit a recording to the owner and the set; read BVH files |
| `source/act.py` | Hand-keyed parts: driving, climbing out, repairs, face, mouth |
| `source/groom.py`, `shirt.py`, `vipkit.py` | Beard, hair, cap, shirt details |
| `source/plank.py`, `truck.py`, `props.py`, `bake.py` | Boards, pickup, props, texture baking |
| `source/see.py` | Test renders |
| `source/export.py` | FBX export |

Motion capture takes used: 69_12, 143_12, 40_10, 137_41, 80_43, 123_10, 79_69 and 137_28.

**The order things are built in**

- Owner: `owner.py` → `owner_rig.blend` → `face.py` → `owner_rig_face.blend` → `groom.py` and `shirt.py` → `owner_rig2.blend` → `act.py`, `play.py` and `perform.py` → `owner.blend` → `export.py` → FBX.
- Pickup: `truck.py` → `truck_raw.blend` → `bake.py` → `opening_truck.blend`.
- Boards: `plank.py`.

Also in the branch: the eight recordings in `source/mocap`, the starting characters G01 and Dale in `source/originals`, checking tools in `source/tools`, and two films in `preview/films`: `opening_cinematic_preview_v9.mp4` (the newest staging, not from Unreal) and `opening_cinematic_unreal_v5.mp4` (older staging, but real Unreal light).

**Important:** on this branch `ArtSource/Opening` holds the new owner and clips, but `Content/Art/Opening` still holds the **old** ones, because the import has not been run.

If a clip is missing, block shapes play the owner. If the planks are missing, plain boxes stand in.

### 4.5 Previewing, recording and testing

- **Watch it:** `Play Demo.cmd`, start a new game. Or Esc then O.
- **Test it:** `"Play Demo.cmd" -check` covers starting, skipping, restoring and ending, and takes three pictures.
- **Preview it without Unreal** (needs a full clone, because its setup uses older commits; newer game code may need the setup updated): `ArtSource/Opening/preview` on #60 draws the film in a browser from the real timing code. Its README explains the setup. On 2026-12-23 a fresh copy of the branch rebuilt the same clips, scene and sound, and three test frames matched.
- **Film it in Unreal:** 1280 × 720 at a fixed 24 frames a second, using Unreal's `-benchmark -fps=24 -dumpmovie`. The exact command last used on the PC was not written down. Blender turned the frames into an MP4, and the sound was laid over afterwards.
- **If a save exists**, use Esc then O. Do not delete Noble's save.
- **Look closely at:** the hand leaving the cap (18.8 to 19.4 s), the truck door (13.4 to 13.9 s), the clap (30.3 s), boards leaving the owner's hands (from 36 s), the sign's bulbs after the end, and any jump as play begins.
- **Judge light only from Unreal.** The Blender previews use different light and show older, plainer hills.

### 4.6 Outstanding work and known defects

**To finish #60**, once Noble allows the PC:

1. Build the branch.
2. Remove the old `SK_Owner`, `SKEL_Owner` and `Anims` from `Content/Art/Opening` first. The owner is a new mesh with new materials, and importing over the old one may keep its old slots without any warning (**not tested**). Git still has the old files.
3. Run `Tools/ImportOpening.py`, read `Saved\OpeningImport.log`, and check the owner's material slots.
4. Playtest. The opening is steps 171 to 177.
5. Film it, compare it with the preview, and have it reviewed.
6. Commit `Content/Art/Opening` with Git LFS, then merge.
7. Change "about 48 seconds" at the top of `README.md` to 46. The map does not need saving: the set is built when the film starts.

**Known defects**


- **Clip length mismatch.** The new `A_Arrive.fbx` is 25.8 seconds long, but `Tools/ImportOpening.py` still expects 22.4. The import will report this as a problem. The new length is the right one for the film, so change the number in the script.
- Repairs in the montage lack reach and strain.
- The toolbox is plain, and the sideburns are a little spiky.
- The lower lip can look like a thin pale ring from 30.4 to 31.2 s. It was reduced but not reviewed again.
- The owner is much denser than an ordinary guest (`SK_Owner.fbx` is about 20 MB). Check speed and shadows.
- The approved deep voice is heard in the opening only once #63 is merged. The mouth is already timed to it.
- Independent review scores for the last preview (v9): model 7 out of 10, animation 6.5. A last arm fix at 13.5 s was made after that review and checked only by its maker.
- Noble has not given an opinion on v9.
- **A fault already fixed, so do not undo it:** a wall vanished for a few frames near 33.4 s, because of occlusion culling. `PlayOpening()` turns `r.AllowOcclusionQueries` off during the film and `RestoreCulling()` turns it back on.
- The station wagon outside Room 104 is hidden by its position. If it moves, that test must move too.

---

## 5. Unreal Engine integration

### 5.1 Version

**Unreal Engine 5.9.0**, build 61469031 (`++UE5+Release-5.9`), at `C:\Users\P\Epic Games\UE_5.9`. It is a C++ project with one module, `LastStopMotel`. Plugins: Enhanced Input, and Python Script Plugin in the editor.

### 5.2 Key files

| File | What it does |
|---|---|
| `MotelSite.h`, `MotelSite.cpp` | The motel itself. `OnConstruction()` builds everything, light included |
| `ArtSlots.cpp` | **The heart of the art system.** Models, surfaces, characters, animation |
| `Dressing.cpp`, `DressingData.h` | Small props, and which lobby and yard models replace them |
| `CleaningStations.cpp`, `SupplyRoom.cpp`, `Deliveries.cpp` | Room fittings, stockroom, parcels |
| `Travelers.cpp`, `Staff.cpp`, `Clerk.cpp`, `StockRunner.cpp`, `Handyman.cpp` | Guests and staff |
| `Events.cpp`, `Suites.cpp`, `Works.cpp`, `Machines.cpp`, `Fame.cpp`, `GoldStars.cpp`, `Wing.cpp`, `Refurbish.cpp`, `Themes.cpp` | Things the player adds |
| `Pool.cpp`, `Breakfast.cpp`, `NightDesk.cpp` | On #58 only |
| `ShiftHUD.cpp`, `HudLayout.h` | The whole interface, drawn in code |
| `DebugMenu.cpp`, `Tuning.h` | F8 debug menu |
| `Opening.cpp`, `OpeningPlan.h`, `OpeningSound.h` | The opening |
| `PlayCheck.cpp`, `Staging.cpp` | Automatic playtest |

- **Blueprints:** `BP_RoadsideMotel`, `BP_Caretaker`, `BP_OpeningShift`. They are thin wrappers over the C++ classes.
- **Map:** `/Game/Maps/OpeningShift`, the only one.
- **Settings:** `Config/DefaultEngine.ini`. The PC's editor likes to add an Android section to this file. Keep it out of commits.

### 5.3 How art is attached to the game

- `Box()`, `Round()` and `Label()` make placeholder parts and record them in `BuiltParts`.
- `Dress(Slot, Pivot, From, Group)` looks for `/Game/Art/Phase0/Meshes/SM_<Slot>`, or `/Game/Art/Phase3/Meshes/SM_<Slot>` when the name starts with `Site_`. If found, it is hung there and every placeholder built since `From` is hidden.
- `PlaceArt()` does the same, with scale, turn and material.
- `Surface(Name, Hex)` gives a tinted Phase 3 surface.
- `SkinScenery()` runs last. It swaps flat colours for surfaces by looking up the **hex colour**. Changing a wall's hex can therefore remove its texture.
- `SetShade()` and `SetBoard()` recolour a lamp shade and a room's clipboard as things change.
- `DressFigure(Rig, Look, From, bStaff)` finds a character in `Phase2/<Look>`, then `Phase2/Generated/<Look>`, then Phase 1. If none exists, the block figure stays.
- `GuestLook()` turns a guest's name into an art id.

**Why placeholders must stay.** The player's look-trace hits the hidden box and reads `ComponentTags[0]`, such as `Desk`, `Door3` or `PoolSkim1`. Models have no collision. Some code also counts or moves a group's **direct children**, so attach art under the placeholder or group as `Dress()` does, and do not reorganise groups.

`Show...()` functions switch whole groups on and off at any time. Put new art inside the group it belongs to.

### 5.4 Lighting

- **In the game now** (`OnConstruction()`): one sun at pitch -29, yaw 37, strength 6, warm tint; sky atmosphere; sky light 1.4; haze 0.016 from 2,600 cm; and shadowless point lights made by `Glow()`.
- **Live controls:** the debug menu's **Look** page has sunlight, sun height and direction, sky, haze, indoor lights, bedside lamps and glow.
- **Proposed, not applied:** `ArtSource/Phase0/lighting/LIGHTING.md`, `lights.json` and `DefaultEngine.ini.proposed` hold a complete plan with a golden-hour and a night look. It changes the exposure, which means every glowing material must be scaled with it.
- If you change the sun's normal angle, also change `DayPitch` and `DayYaw` in `OpeningPlan.h`.

### 5.5 Importing art

Close the editor first. Run from the project folder, in this order, only the ones you need:

```
"C:\Users\P\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "F:\Last Stop Motel\LastStopMotel.uproject" -run=pythonscript -script="F:\Last Stop Motel\Tools\ImportArt.py" -AllowCommandletRendering
```

| Order | Script | Log in `Saved\` |
|---|---|---|
| 1 | `Tools\ImportArt.py` | `ArtImport.log` |
| 2 | `Tools\ImportCharacters.py` | `CharacterImport.log` |
| 3 | `Tools\ImportPhase2.py` | `Phase2Import.log` |
| 4 | `Tools\ImportExterior.py` | `ExteriorImport.log` |
| 5 | `Tools\ImportOpening.py` | `OpeningImport.log` |

- `-AllowCommandletRendering` is required.
- All except `ImportArt.py` use the classic FBX importer with a scale of 100. `ImportArt.py` leaves Unreal's default importer and scale.
- They are safe to run again.
- Afterwards open the `OpeningShift` map, save it, and commit `Content/` with Git LFS.
- `Tools/CreateMotel.py` was the one-time project setup. It does not need running again.

### 5.6 How the interface is drawn

- Everything is drawn in C++ by `ShiftHUD.cpp`, using **Unreal's built-in font**. There are no UMG widgets.
- `ArtSource/Phase0/ui` holds a style guide, a style frame, an icon sheet and two fonts. **None of it is used in the game yet.**
- Button positions and clickable areas are shared with gameplay through `HudLayout.h` and functions such as `FReception::Button()`. Moving a button on screen without moving its clickable area breaks it.

### 5.7 Building and testing

| Task | Command |
|---|---|
| Build | `Build Demo.cmd` |
| Play | `Play Demo.cmd` |
| Automatic playtest | `"Play Demo.cmd" -check`. Read `Saved\Playtest.log`; it must say `MOTEL CHECK PASSED` |
| Checks without Unreal | `Tests/LogicChecks/run.sh` (1,090 pass on `main`) and `Tools/LogicTests/run.sh` |

GitHub runs only `Tests/LogicChecks/run.sh` on each pull request. It compiles none of the `.cpp` files, so **a green check on GitHub does not mean the game builds**.

### 5.8 Troubleshooting

| Problem | Cause and answer |
|---|---|
| Boxes show instead of models | The import has not run, Git LFS files are only pointers (`git lfs pull`), or **Show Placeholders** is on |
| New model does not appear | The map was not saved again |
| A thing cannot be clicked | Its placeholder was deleted or untagged, or the art has collision |
| Feet slide | The clip's stride and its speed number disagree |
| Textures vanish from a wall | Its hex colour is no longer in `SkinScenery()` |
| Dark lettering looks pale | Text colours must be converted from sRGB, as `Label()` does |
| Playtest passes but skips steps | The last step number in `RunCheck`'s default case (`PlayCheck.cpp`) must rise with each step added: 195 on `main`, 213 on #58 |
| First build fails | Each `.cpp` includes its own header first. No parameter may share a class member's name |
| Map conflict | Take either copy, then save it again from the joined code |
| Pickup lingers after the opening | Intended. It stays until the player looks away (`TickParkedTruck`) |

---

## 6. External tools and resources

### 6.1 On Noble's PC

Read from folder names, not by running anything.

| Tool | Where or version |
|---|---|
| Unreal Engine | 5.9.0, `C:\Users\P\Epic Games\UE_5.9` |
| Blender | 5.2, `C:\Program Files\Blender Foundation\Blender 5.2` |
| Visual Studio with C++ | Installed, version not read. Windows SDK 10.0.26100.0 |
| Git, Git LFS, GitHub CLI, Node.js, .NET, VS Code | Installed |
| MPFB add-on | Downloaded. Whether it is installed in Blender is **unverified** |
| ffmpeg, Python | Not checked |

The character and prop scripts were run in the cloud, never on the PC. They used Python with `bpy` 5.3, numpy and Pillow.

### 6.2 Files outside the repository

**On the PC, in `F:\Last Stop Motel\Saved\`.** Git ignores this folder. **Do not delete these:**

| Folder | Contents |
|---|---|
| `ArtTransfer\mpfb\` | About 1.2 GB: MPFB 2.0.18, all the MakeHuman packs, the animation library, licence pages, `MPFB.md` |
| `ArtTransfer\cc0\` | About 950 MB: Quaternius packs, `INVENTORY.md` |
| `ArtTransfer\` (other files) | Old transfer packs. Already imported or superseded |
| `OpeningShots\` | Films and stills of the opening from Unreal |
| `Batch2`, `Batch3`, `Batch4`, `CrewShots`, `ExteriorShots`, `VipShots`, `VipShots2`, `VipShots3`, `SevenFeatures` | In-game pictures |
| `Playtest.log` and import logs | Results of the last runs |
| `DebugTuning.txt`, if present | Numbers Noble has tuned in the debug menu |

These folders hold the only copies of the MakeHuman and Quaternius packs that Codex can reach. Both are also free to download again.

**In Claude's own cloud storage.** Codex cannot open it. Everything needed from it was copied into the repository's branches. What stays there is only spare copies: older versions, experiments, full working folders, and the MakeHuman packs that are also on the PC. If something turns out to be missing, ask Noble to ask Claude for it.

### 6.3 Other projects

- **aRigStudio** (`F:\aRigStudio`) is Noble's own tool for characters and props. Its only link to this game is the ice machine in `ArtSource/aRigStudio/Motel_IceMachine`: a GLB, a preview sheet and `recipe.json`, about 8,200 triangles and 11 materials. It was found only on the PC and is now in the repository. To change it, edit the recipe and rebuild it in aRigStudio.
- **The Last Haul, Steel and Arcane, Whiteout Road** are separate games on the same drive. No shared files were found.

### 6.4 Reusable tools

- **Character generator:** one guest in about 20 seconds without a graphics card.
- **Motion capture fitting** (`cap.py`, `mocap.py`, `anim_cap.py`): any BVH recording onto the 53-bone skeleton.
- **Hair strands** (`vipkit.py`, `Kit.mane`).
- **Clip checkers** in `ArtSource/Phase2/Source/tools` and `ArtSource/Opening/source/tools`: contact sheets, sudden jumps, speeds, and overlaps.
- **Browser preview** of the opening (`ArtSource/Opening/preview`).
- **`artkit.py`:** bevelled props with library materials and correct export.
- **Import scripts** that check sizes and list faults.
- **Debug menu (F8):** add a number with `static inline` and one line in `FTuning`'s constructor in `Tuning.h`. Noble's tuned values are saved in `Saved\DebugTuning.txt`.

---

## 7. Current development status

### 7.1 Complete and merged

- Room 101, front desk, exterior, lobby and yard models
- 25 characters with walks, idles and staff actions
- The first version of the opening
- The debug menu, with a Look page

### 7.2 Partly complete

| Work | Done | Left to do |
|---|---|---|
| Opening (#60) | Code, models, clips, sound timing | Build, import, playtest, film, independent review, show Noble |
| Newest characters | See [3.7](#37-newest-character-work-state-on-2026-12-23) | Build, import, save the map, in-game pictures, review, playtest |
| Pool, breakfast, night desk (#58) | Gameplay, plain shapes | Real models, water material, swimwear, swimming movement |
| Lighting plan | Written, with test scenes | Applying it |
| UI style | Written, with a style frame | Applying it |

### 7.3 Tested and not tested

| Tested in Unreal | Not tested |
|---|---|
| `main`'s art, by an automatic playtest and still pictures | Any art **in motion, by eye**, apart from films of the opening |
| #58, except its last commit | #58's last commit: pool water colours, glint, pit floor, dirt heaps, crate price, self-serve card |
| Older staging of the opening | #60 in full |
| | The newest characters in full |
| | #63 in full |
| | Frame rate since #37, and slower PCs |
| | Debug menu changes surviving a restart |

### 7.4 Known visual bugs

- Lobby windows are nearly black by day, so breakfast looks gloomy.
- Air conditioner grilles and parking lines shimmer at a distance.
- VACANCY overlaps RECEPTION from the front, and "LUCKY" has low contrast.
- Small print on notice boards cannot be read from the lot.
- Tents hide two of the cardboard Bigfoots.
- The waffle and mugs stay full after guests eat, and the fruit overlaps in its bowl.

### 7.5 The recent crash

- On 2026-12-22 the PC blue-screened with **DPC_WATCHDOG_VIOLATION** during an automatic playtest of #58.
- `Saved\Playtest.log` stops at the events board, with no error line.
- **The cause is unknown.** Another Unreal project was probably building at the same time. No crash dump was examined.
- Until it is understood: one Unreal project at a time, and save first.

### 7.6 Next steps already agreed or expected

1. Characters and animation come first. Noble called them "the biggest gaps".
2. Finish the opening in the staging Noble asked for.
3. Replace the plain shapes from #58.
4. Consider a brighter, sunnier light.

Finish and merge in this order unless there is a reason not to: #58 (Claude), #63 (Claude), then #60 and #64 (Codex).

Two questions are open with Noble: the minimum graphics card, and whether time of day should be visible.

---

## 8. Who owns what

| Codex | Claude |
|---|---|
| Artistic direction, visual consistency | Gameplay logic |
| 3D models, characters, rigging, animation | Economics, progression |
| First-person hands and interaction animation | Management systems |
| Cinematics and camera work | Saving and loading |
| Lighting, materials, textures, visual effects | Other underlying systems |
| Environmental detail | What the interface says and does |
| How the interface looks | Tests of the rules |

**Voices and sound were not named by Noble.** Claude is treating them as its own until Noble says otherwise. The exception is the opening's sound timing, which must follow the picture.

### 8.1 Shared files

| File | Claude's part | Codex's part |
|---|---|---|
| `MotelSite.h` | Rules, state, function names | Component pointers, art helpers |
| `MotelSite.cpp`, `CleaningStations.cpp`, `SupplyRoom.cpp`, `Deliveries.cpp` | Positions, tags, collision, behaviour | What stands there |
| `Pool.cpp`, `Breakfast.cpp`, `NightDesk.cpp`, `Events.cpp`, `Suites.cpp`, `Works.cpp`, `Machines.cpp`, `Fame.cpp`, `GoldStars.cpp`, `Wing.cpp`, `Refurbish.cpp`, `Bulbs.cpp` | `Show...`, `...Use` and `...Prompt` functions | Shapes in the `Build...` functions |
| `Travelers.cpp`, `Staff.cpp`, `Clerk.cpp`, `StockRunner.cpp`, `Handyman.cpp` | Where people go, when, and how fast | Figure, clip, stride |
| `ShiftHUD.cpp`, `HudLayout.h`, `DebugMenu.*` | What is shown, button numbers, clickable areas | How it looks |
| `HandWork.*`, `MotelPlayer.cpp` | Drag targets, what counts as done | Hands, held objects, camera feel |
| `Opening.cpp`, `OpeningPlan.h` | The list of gameplay things hidden while it plays | Everything else |
| `PlayCheck.cpp`, `Staging.cpp` | Checks | Pictures |
| `Themes.cpp`, `Repairs.cpp`, `Upgrades.cpp`, `LostAndFound.cpp`, `HallOfFame.cpp` | Rules, positions, tags, what happens | Shapes and models |
| `MotelSound.*` | Sounds and voices | Mouth timing (`Speaking()`, on #64) |
| `OpeningSound.h` | The sounds | Their timing, which follows the picture |
| `Pool.h`, `Breakfast.h` | Rules | Layout numbers, changed together with Claude |
| `Content/Maps/OpeningShift.umap` | Both. **One branch at a time** | Both. **One branch at a time** |

**Codex only:** `ArtSlots.cpp`, `MotelPoses.*`, `FaceBook.h`, `ThemeData.h`, `SuiteData.h`, `OpeningChecks.inl`, `FaceChecks.inl`, `Dressing.cpp`, `DressingData.h`, `Tools/Import*.py`, `Tools/Art`, `Content/Art`, `ArtSource`.

**Claude only:** rules headers such as `Reception.h`, `Ledger.h`, `SaveState.h`, `NightDesk.h` and `Events.h`; the rest of `Tests/`; `Tools/LogicTests`; `Content/Voices`.

### 8.2 Working together

1. The agreed interface is `Dress`, `PlaceArt`, `Surface`, `DressFigure`, `Animate`, `Stride` and the component tags. Change their meaning only in a pull request that says so.
2. Claude will build new features from plain placeholder shapes and list them in the pull request. Codex replaces them.
3. If Codex needs a rule, a speed or a position changed, ask in the pull request. The same applies the other way.
4. Keep pull requests small in shared files, and merge `main` in before asking for review.
5. Say in the pull request when it saves the map again. The other side then waits.
6. Do not push to the other's branches.

**Handing over the open branches.** Codex takes over #60 and #64. Claude keeps #58 and #63.

---

## 9. Things that would otherwise be lost

- Room 101's window stays closed, because the TV and the clipboard sit in front of it in the game's layout. Glowing blinds are meant to give the daylight.
- `ShowGroup()` turns collision back on for a group's children. That is why the art ignores every collision channel as well as having collision off.
- Hidden placeholders use `SetHiddenInGame`, not `SetVisibility`, so that switching a group on never brings them back.
- Models carry real heights in Phase 2. The height table in `ArtSlots.cpp` is for Phase 1 only.
- The scenery's colours double as keys for its surfaces ([5.3](#53-how-art-is-attached-to-the-game)).
- An orange sun turns Unreal's sky brown and a moon turns it to daylight. `FOpeningPlan::Heaven()` corrects for that.
- In the opening, the pickup parks at (-1000, 90). Weekend events use (-1000, 250).
- Generated characters keep their faces between rebuilds only if `state_briefs.json` is kept (`ArtSource/Phase2/Source/generated_build`).
- `A_Talk` is timed so that a gesture starts at once, because most lines last two or three seconds.
- MakeHuman hair looked worst in Unreal. That is why VIP hair is built by hand.
- Noble was asked about deleting the old transfer files in `Saved\ArtTransfer` and has not answered. Keep them until then.
- If you rebuild a Phase 0 mesh, keep the slot names `lampshade_fabric` and `plastic_beige`. The room door needs `paint__Door`. The code looks for them by name.
- The art plan written at the start is at https://claude.ai/artifact/5xapETpBS6dtQYmHiRKTp7. It may need Noble's sign-in, and this document replaces it.
- Some older notes in the repository describe earlier states. Where they differ from this document, check the code.
