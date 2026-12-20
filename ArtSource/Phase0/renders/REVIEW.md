# Phase 0 art review: Room 101 + front desk (independent art lead pass)

Date 2026-12-20. Reviewed all 29 slots (FBX + preview), the textures, and 8 Cycles look-dev renders (golden preset, 1280x720, 48 spp, denoised).

## Verdict

**Approved with fixes. Three P1 items must be fixed before import.** The set is technically clean: all 29 FBX re-import, sit at their pivots and fit their boxes within 5 cm. Every hard surface is exact, all materials come from the library and every mesh has UVs. The style is consistent across the two artists, who share one bevel language, one material library and the same ~1 UV/m texel density. Room 101 reads as "sun-faded Route 66" from the doorway in under a second: teal carpet and wall, terracotta spread, walnut furniture, brass and cream accents. Nothing in the room looks like a placeholder from player height. The weak spots are:
- the dirty state, which reads as "unmade" but not as "dirty"
- a few small hero-prop and contact details at the desk
- a layout conflict between the TV/clipboard and the window that the lighting plan opens up

The renders are warmer and moodier than the bright, clean benchmarks (TCG Card Shop Simulator, Waterpark Simulator). The props are not the cause; most of that comes from lighting and set density (see P2/P3).

## Renders (phase0/review/)
| File | State | What it shows |
|---|---|---|
| review_cam_room_doorway.png | clean | Room 101 from the door, eye 165 cm |
| review_dirty_room_doorway.png | dirty | Same camera: Laundry instead of CleanCovers, trash liner, soda can (the takeout carton is out of this camera's view, see next) |
| review_dirty_front_wall.png | dirty | Extra review camera beside the bed looking at the front wall: takeout carton, soda can, full bin, TV, clipboard |
| review_cam_bed.png, review_cam_vanity.png | clean | Named look-dev cameras |
| review_cam_review_shelf.png | chore | Towel shelf close-up: towels, soap pair, tray |
| review_cam_desk_guest.png, review_cam_desk_staff.png | clean | Front desk from both sides |

Data: `techcheck.json` (per-slot import/pivot/fit/tris/materials/UVs and hard-surface planes) and `scene_analysis.json` (assembled-scene overlaps, rest heights, wall clearances). Scripts: `/home/claude/art/scripts/review/` (techcheck.py, scene.py, contact.py, render_reverse.py, diag.py). Scene: `review_scene.blend`.

## Technical verification (script results)
- **Import/pivot:** 29/29 FBX re-import as one mesh object, root at the origin, rotation 0, scale 1.
- **Fit (K.check_fit, 5 cm):** 29/29 pass. The largest overflows are TrashLiner 4.3 cm (the bag lip over the rim, fill 1.19 in X/Y), Computer 4.0, Mouse 4.0 and Keyboard 3.5 (fill 1.19-1.22 in X), and Bed_Laundry/TakeoutCarton 3.0. None leave large gaps: Laundry Z fill 0.68 is allowed because it is a loose fit, and the Clipboard/Mirror thickness fills are fine.
- **Hard surfaces, all exact:**
  - vanity counter top Z 95.0 (0.69 m² plane)
  - mirror glass plane X 486.0 facing -X, glass Y 14.2-121.8, Z 109.7-218.3
  - towel shelf tops Z 91.0 / 150.0 / 194.0
  - desk top Z 107.5
  - screen plane X 236.5 facing +X, exactly 70 x 42 cm (Y -272..-202, Z 118..160), material screen_dark; the bezel sits 1.1 cm proud at X 237.6
  - nightstand top Z 76.0, mattress top Z 70.5; the lamp base, bell, register, computer, keyboard and mouse all rest at 0-1 mm
- **Tris:** all within the STYLE budgets: bedding 11-13k; Vanity 11.5k, Counter 8.8k, Headboard 6.8k. Slightly over the small-prop budget (3k): TowelStack 6.3k, SoapPair 4.0k, Bell 3.7k (hero), Mouse 3.0k.
- **Materials:** only library names, no strays. **UVs:** one channel on every mesh. Tiling materials are at ~1 UV/m (0.85-1.4). Unique textures use 0-1. The exceptions are noted under P3.
- **Assembled-scene overlaps:** no bad intersections. The CleanCovers wraps the mattress (expected) and sinks into it only 0.4 cm. The other contacts are all ≤0.3 cm: lamp base/shade, bin/liner, vanity/mirror, counter/computer. There is one real clash: the **Nightstand back corner sits 2.1 cm into the Headboard** (the spec boxes overlap 2.7 cm in Y, 213-215.5).
- **Gaps measured by ray cast:**
  - Key 1.3 cm above the register page
  - SoapPair 1.1 cm above the shelf
  - TowelStack 0.6 cm
  - Laundry 0.45 cm
  - Liner bottom 6.4 cm above the bin floor (hidden)
  - TV back 9 cm off the front wall's inner face (X 19 vs 10)
  - Clipboard 4.6 cm off the wall
  - WallPrint 1.5 cm off the look-dev back wall

## Fix list

### P1: must fix before it goes into the game
1. **Room_TV and Room_Clipboard vs the window (layout/spec, owner: level + art).** The TV fit box (Y 243-396, Z 107-197, X 19-29) hangs directly in front of the window opening (Y 215-405, Z 93-211) that LIGHTING.md §2 asks us to cut. The clipboard (Y 191-238) overlaps the right jamb. In `review_dirty_front_wall.png` the TV floats over the glass, 9 cm off the wall, and its edges let razor-thin sun slivers through. Those slivers draw hard stripes across the bed and laundry in the doorway and bed renders. **Fix:** move the TV off the window and update fit_boxes.json before Phase 1. Either option works:
   - wall-mount it on the front wall between the door and window with its back at X 10 and a 9 cm bracket
   - put it on a new low Room_Dresser slot under the sill (≤ Z 88)

   Then move the clipboard to Y ≤ 205, or keep the window closed and say so in LIGHTING.md. Whichever way you go, the TV mesh needs a wall bracket that reaches the wall plane.
2. **Lobby_Desk_Key floats 1.3 cm above the register.** This is the hero prop at the closest camera. Its fit box (Z 110.5-113.5) assumes the register is a full 3 cm tall, but the open pages under the key are at Z 108.2-108.9. **Fix:** in key.py, drop the mesh about 1.4 cm so the fob and blade rest on the page, with the blade tip touching. This stays within tolerance. Also deepen keytag_101's orange about 10% in value. In the staff render the sun patch on the desk washes the fob to pale pink and "101" barely reads.
3. **Room_Bed_Laundry does not read as *dirty*, only as *unmade*.** This breaks the STYLE.md hard rule. At 3 m, linen_used renders the same beige as the clean pillows and lamp shade. **Fix:**
   - linen_used_BaseColor: go one step greyer/yellower and lower value (about #CDBF9F). Add 3-5 readable stains, 10-25 cm across: a coffee ring, a yellowed patch, one lipstick-red smear. Make the folds dingier in AO.
   - laundry.py: add one or two crumpled pillows. They live in CleanCovers, so the dirty bed currently has none, and the bare-mattress-with-no-pillows look reads as "stripped", not "used".

### P2: should fix
4. **Room_TrashLiner** (dirty state): the bag top is a flat, closed black disc that reads as a lid, and the paper wads are faceted icospheres that look like placeholders. **Fix:** open the bag mouth and fold it over the rim with 3-4 soft sags. Heap 6-8 crumpled wads of varied size (subdivided, creased, with flat-shading artefacts removed). Add one or two other items, such as a paper cup or tissue, so it reads as overflowing trash.
5. **Room_TakeoutCarton:** on the floor at 3 m it reads as a white book or pizza box, and the fries in the preview are hidden. **Fix:** open the lid to about 70°, tip a few fries out onto the carpet, and add a grease stain to takeout_print or the box sides.
6. **Room_TV style:** a thin black modern flat panel with a chrome logo is the one prop that looks generic or stock, and it is out of period next to the beige monitor and brass lamp. It is also the biggest dark rectangle in the room. **Fix:** chunkier rounded bezel (3-4 cm) in plastic_beige or walnut with a teal or rust accent and a small brand plaque. Give the screen a faint warm reflection gradient rather than flat black, and keep it flat for the fit box.
7. **Wood grain (wood_walnut, wood_oak):** close up, the grain reads as cartoon swirls. This is visible on the towel shelf and mirror frame in `review_cam_vanity.png` and `review_cam_review_shelf.png`, and it is the loudest texture in an otherwise clean-PBR set. **Fix:** cut grain contrast about 35%, break the long stretched stripes on thin parts (mirror frame, shelf edges) and keep the colour. The benchmarks use calm wood.
8. **laminate_teal normal map:** at a glancing angle the desk top reads as hammered or orange-peel (`review_cam_desk_staff.png`). **Fix:** turn normal strength down to about 0.2, or use a flat normal with a subtle boomerang print in BaseColor if you want retro detail.
9. **Room_Vanity light-bar bulbs** use lampshade_fabric and render unlit, like ping-pong balls, under a lit vanity light. **Fix:** give the bulbs their own material slot driven by the same Glow parameter as the lamp shade, or a small emissive, so the vanity light reads as on.
10. **Room_SoapPair floats 1.1 cm** on the shelf (TowelStack 0.6 cm). **Fix:** drop the bottles 1 cm and the towels 0.5 cm.
11. **Lighting look-dev** (owner: lighting, not the prop artists):
    - The renders are very orange-monochrome: towel_teal goes sage and the cream walls go peach. Brighter and cleaner like the benchmarks would mean +0.3-0.5 EV indoors or a stronger L_R101_Fill, and checking WB 5000 vs about 5500 in PIE.
    - The sun patch on the counter burns out the key and register. Move or shorten it (desk sun at yaw 12), or accept it and rely on the key colour fix in P1-2.

### P3: nice to have
12. **Room_Nightstand vs Room_Bed_Headboard:** a 2.1 cm clash where the spec boxes overlap. Narrow the nightstand 3 cm on its +Y side (or move the pivot to Y 171) and update fit_boxes.json.
13. **Room_Bed_CleanCovers:**
    - A white mattress band about 10 cm tall shows between the bedspread hem and the frame along the whole near side. Extend the drop 4-5 cm (within tolerance) or give the mattress side a ticking colour.
    - The fabric_bedspread arch motif (teal outer ring on terracotta) reads as watermelon slices at 3 m. Swap the outer ring to cream or gold so it reads as a sunrise.
14. **Previews:** regenerate the stale previews for Room_Nightstand, Room_Lamp_Base and Room_Lamp_Shade, which were rendered before the textures existed. Room_Vanity_Mirror's preview is a blank grey frame; give it an HDRI or a checker so it shows something.
15. **UV outliers** (invisible with today's flat textures; fix before any detail maps):
    - Vanity ceramic_white is at 33x density (basin mapped 0-1)
    - TakeoutCarton paper_white is at 64x
    - Counter metal_brass is at 5x
    - Clipboard clipboard_sheet is at 4.4x and Register ledger_page at 6.3x (unique, fine)
16. **Draw calls:** Vanity has 10 material slots, Counter 9 and Clipboard 7. Consider merging the small metal and rubber bits into fewer slots.
17. **Budgets:** TowelStack 6.3k could drop to about 4k (the terry is in the normal map), and SoapPair to about 3k.
18. **Lighting look-dev only:** the L_Lobby_Monitor reflection blob on the screen (`review_cam_desk_staff.png`) appears because Cycles ignores specular 0. In UE, Specular Scale 0 removes it, and the screen becomes the live website anyway.
19. **Visible abundance (benchmark gap, Phase 1 scope):** the room and desk are clean but sparse next to the benchmarks. Suggested next slots:
    - room: curtains, wall AC unit, phone, ice bucket, luggage rack, "Do Not Disturb" hanger
    - desk: brochure rack, pen cup, key board with hooks and fobs, a small plant, "No Vacancy" sign

    The lobby look-dev shell still uses clay or panel stand-ins (sofa, key board).
20. **Spec layout note:** the towel shelf's middle board at Z 150 sticks 45 cm out into the vanity walkway at eye height. From the doorway its side panel hides half the mirror. Consider moving the shelf 30-40 cm toward -X or dropping the top shelf.

## Consistency, readability, states, palette
- **Two artists:** consistent. They share the same bevel softness, chunk factor, material library and texel density; brass, chrome and walnut match across the room and desk. The only visible difference is surface noise: the desk artist's towels and cloth have a strong terry normal, and the room artist's soft goods are smoother. That is acceptable.
- **Readability at 1.65 m eye height:** strong in Room 101. Bed, lamp (lit), nightstand, print, vanity and towel shelf all read instantly. The clipboard is legible. At the desk the bell and register read well; the key is too small and washed out (P1-2), and the monitor back dominates the guest view.
- **Clean vs dirty:** clean is good: the bright terracotta bed against a teal room. Dirty changes the silhouette well (heap on a bare mattress, overflowing bin, can and carton on the floor), but the materials don't yet say "dirty" (P1-3, P2-4, P2-5).
- **Palette:** faithful. Door teal (carpet and throw), deep teal (back wall and counter), terracotta (bedspread), walnut, rust (headboard vinyl), gold (soap, brass) and cream (vanity) are all present, and interactive props are a step brighter. Warm lighting pushes the teals toward green (P2-11).
