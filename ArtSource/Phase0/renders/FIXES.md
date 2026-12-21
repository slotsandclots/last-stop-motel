# Phase 0 review fixes: Room 101 + front desk

Date: 2026-12-20. Fix pass against `../review/REVIEW.md`, following the art lead's decisions. Final renders are in this folder: 1600x900, Cycles CPU, 64 spp, denoised, AgX. Script: `scripts/review/final.py`. Tech check: `techcheck.json` (all 29 slots re-import with the root at the origin and pass the 5 cm fit check, and every hard surface is exact). Assembled-scene overlaps are in `scene_analysis.json`.

| # | Item | Status | What changed |
|---|---|---|---|
| P1-1 | TV/clipboard vs window | **done (lead option: window closed)** | No opening is cut. TV, clipboard and fit_boxes.json are unchanged. Lighting now comes from closed, glowing blinds (10 nits by day, 1.5 at night) plus a new rect light, `L_R101_WindowBlinds` (150 cd, 5200 K). This is updated in LIGHTING.md §2/§6/§7, lights.json and lookdev.py (`build_blinds`). Room_TV has a new wall bracket. **Open:** the bracket back sits at X 14.05, the 5 cm tolerance limit, so 4 cm of air remains to the wall face at X 10. Closing it needs the fit box min X moved from 19 to 10, which is a layout/spec call. |
| P1-2 | Key floats; keytag colour | done | key.py ray-casts the shipped register: the fob and split ring now rest on the page (dropped 1.22 cm, measured gap 0) and the blade tip touches. keytag_101 orange is about 10% lower in value (#F2683D to #D85E37, mean #D75A35). |
| P1-3 | Laundry doesn't read dirty | done | linen_used is now dingy (mean #CDBF9F) with mottled grime and readable stains: a coffee double-ring plus a drip, a yellowed sweat patch, a lipstick smear and a grey water mark. AO is darker. laundry.py adds two crumpled, dented pillows on the heap. |
| P2-4 | Trash liner reads as a lid | done | The bag mouth is open: the rubbish surface sits 5 cm down inside the bag, and the hem folds over the rim with 4 soft sags. 8 crumpled wads (subdivided, ridged creases, smooth shaded), a paper cup and a crumpled tissue. 5.95k tris. |
| P2-5 | Takeout reads as a book | done (partial angle) | Clamshell lid opened 42°. A 70° lid would stand 11 cm above the 14 cm-tall fit box, so 42° is the most the 5 cm tolerance allows. The box is 3 cm shallower so the lid can open further. 11 fries inside, 2 leaning out, 4 on the carpet, a ketchup smear, and two grease stains on takeout_print. |
| P2-6 | TV style | done | Rebuilt as a period set: beige rounded cabinet, walnut bezel (4 cm), teal accent strip, brass brand plaque, teal knobs, grille and LED. The flat recessed glass uses the new unique material `screen_tv` (dark teal-grey with a faint warm reflection gradient). |
| P2-7 | Cartoon wood grain | done | wood_walnut and wood_oak: grain contrast is 65% of before, swirl warp is 60%, and latewood strength drifts along the grain to break long stripes. Normal and AO are softer, and the mean colours are unchanged. |
| P2-8 | Orange-peel laminate_teal | done | The low-frequency relief is removed and the normal strength goes from 0.25 to 0.06, so the desk top is flat. Specks are kept. |
| P2-9 | Unlit vanity bulbs | done | The globes use their own slot, the new library material `bulb_frosted`, driven by the same Glow parameter as the shade (60 nits on). lookdev `lamp_glow` lights it. |
| P2-10 | Soap/towels float | done | SoapPair dropped 1 cm and TowelStack 0.5 cm. Both now rest at Z 91.0 (measured gap 0). |
| P2-11 | Orange, moody lighting | done | Interior PPV exposure goes EV100 4.0 to 3.6 and WB 5000 to 4500. Ceiling is 240 cd at 3000 K. Fill is 70 cd at 4300 K, day only. Back-wall look-dev paint is #2F5D6E, so teals stay teal. Sun yaw goes 12 to 40, so the register and key are no longer in the sun patch (the bell keeps a glint). Night: ceiling 100 cd, fill off, EV 3.4, WB 4300. |
| P3-12 | Nightstand/headboard clash | done | Narrowed 3 cm on its +Y side inside the existing box. The pivot and fit box are unchanged, the mesh now ends at Y 212.5 (headboard 213), and the top is still at Z 76. |
| P3-13 | Mattress band; watermelon arches | done | The bedspread drop is 4.5 cm longer (hem at Z 47, fit overflow 4.9 cm). The arch rings are now gold outer, cream, sunset orange, cream and a teal core, so they read as a sunrise. The fabric_bedspread mean is #C8713F. |
| P3-14 | Stale/blank previews | done | Nightstand, Lamp_Base and Lamp_Shade are rebuilt and re-previewed. Vanity_Mirror is previewed in a checker room. Bed_Frame, Headboard, WallPrint, TowelShelf and Mouse are re-previewed with the new textures. |
| P3-15 | UV outliers | done | Vanity basin is box-projected (33x to 0.85). The takeout tab had default 0-1 UVs (64x to 0.96). Counter brass n-gons with a hole are triangulated (5x to 1.05). Clipboard/register are unique textures and left as they are. |
| P3-16 | Draw calls | deferred | Not in this pass (lead). Room_TV now has 8 slots. |
| P3-17 | TowelStack/SoapPair budgets | deferred | Not in this pass (lead). |
| P3-18 | Monitor reflection blob | done (look-dev only) | Lights with specular 0 are hidden from glossy rays in lookdev, which matches UE Specular Scale 0. |
| P3-19 | Visible abundance | deferred | Phase 1 scope (lead). |
| P3-20 | Towel shelf layout | deferred | Not in this pass (lead). |

## New library materials (artkit MATERIALS, STYLE.md)
- `bulb_frosted` (tiling, FFF4DE, rough 0.35): vanity globes, with a Glow parameter like lampshade_fabric.
- `screen_tv` (unique, 0-1 UVs): the Room_TV glass.

The UE side needs a material instance for each of these.

## Textures rebuilt
- tiling.py: wood_walnut, wood_oak, laminate_teal, fabric_bedspread, linen_used, bulb_frosted
- unique.py: keytag_101, takeout_print, screen_tv
- `renders/material_sheet.png` redrawn (38 materials)

## Props re-exported (FBX + .blend + preview)
Room_TV, Lobby_Desk_Key, Room_Bed_Laundry, Room_TrashLiner (and TrashBin, same script, unchanged), Room_TakeoutCarton, Room_Vanity, Room_Vanity_Mirror, Room_SoapPair, Room_TowelStack, Room_Nightstand, Room_Bed_CleanCovers, Room_Lamp_Base/Shade (unchanged geometry), Lobby_Desk_Counter (triangulation only).

## Renders
- `room101_doorway_clean.png`
- `room101_doorway_dirty.png`
- `room101_bed.png`
- `room101_vanity.png`
- `desk_guest.png`
- `desk_staff.png`
- `room101_night.png` (night preset)
- Extra: `room101_front_wall_dirty.png`. It shows the TV, bracket, blinds, clipboard, trash, takeout and soda.

## Check notes
- `techcheck.json`: 29/29 slots pass `check_fit` (5 cm). The largest overflows are Room_TV and the bedspread drop at 5.0 / 4.9 cm, and TakeoutCarton at 4.7 cm.
- Hard surfaces are exact: vanity counter Z 95.0, mirror plane X 486.0, shelf tops Z 91/150/194, desk top Z 107.5, screen X 236.5 (70 x 42 cm). The nightstand top is Z 76.0. `tv_back_X_cm` is 14.05.
  - `screen_plane_materials` reports the larger beige plane at X 232.6, exactly as in the review's run. Lobby_Desk_Computer is unchanged.
- Contacts measured by ray cast:
  - key, towels and soap: 0 gap
  - laundry: 0.45 cm (unchanged)
- `scene_analysis.json` reports some new "depth" numbers that come from the inside/outside heuristic, not from real penetration:
  - Towels and soap now sit exactly on the shelf (mesh min Z 91.0 = shelf top), and the heuristic reports them 23-25 cm "inside".
  - The longer bedspread drop hugs the mattress foot within 0.6 cm, and the heuristic flags frame vertices as "inside" the covers shell (11.2 cm).
  - The nightstand/headboard clash is gone.
