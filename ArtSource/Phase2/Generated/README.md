# Generated guests (normal motel guests)

The named cast (Ben, June, Maya, Ria, Cal, Sam, Dot) stays hand-made in `phase2/<Name>/`. Normal guests come from a seeded generator that reuses the same MPFB 2 + CC0 pipeline (prep / anim / bag / export / measure / verify / checks) with a generator-specific build step and shared textures.

## Run

```
cd /home/claude/art/scripts/phase2
/home/claude/bvenv/bin/python -I generate.py --seed 66 --count 12 --jobs 3      # this set
/home/claude/bvenv/bin/python -I generate.py --seed 67 --count 30 --jobs 3      # more guests: new seed and/or count
/home/claude/bvenv/bin/python -I generate.py --seed 66 --count 12 --only G04    # rebuild one guest
/home/claude/bvenv/bin/python -I genreview.py lineup|counters|mixed|faces [Gnn...] # review renders -> review/
```

A guest takes ~20 s (3 in parallel, CPU only); new shared textures ~5 s each. Everything is deterministic from the seed: guest i gets sub-seed `seed*1000+i`; a guest that fails QA, or repeats another guest's look in the same main colour, is resampled with `+100000` per attempt (recorded in `look.json`). `build/state.json` remembers attempts; delete it for a clean run.

## Output

- `Gnn/SK_Gnn.fbx`, `Gnn/anims/A_Idle.fbx` (holding the bag), `Gnn/anims/A_Hurry.fbx` (foot-locked, CYCLE ~2.94 m as the cast), `Gnn/GAITS.md`, `Gnn/look.json` (seed, sub-seed, sex, age, height, assets, colours, slots, QA), `Gnn/Gnn.blend` (preview, textures referenced from `_Shared`). Same rig, facing (+X), Root/Armature and FBX settings as the cast. No per-guest textures.
- `_Shared/textures/<base>_{BaseColor,ORM,Normal_DX}.png`: one neutral set per source asset + variant. 47 sets now.
- `build/` (not for the repo): specs, logs, work files, shared-texture metadata (`shared_meta/`: region means and garment face labels).

## Slots and tints (Unreal)

Slot name `<base>__<HEX>`: MI parent per base texture set, **Tint = sRGB->linear(HEX) multiplied with BaseColor**. HEX = target colour / measured mean of that region of the neutral base (so the tinted region averages to the target colour). `gen_eyes_*__FFFFFF` are pre-coloured (tint white). Bases ending `_hair` or `_browlash` are **masked + two-sided** (the scalp cap shell `Gnn_scalp` also uses the hair slot, on an opaque texel). `char_atlas` and the bag fabrics (`leather__HEX`, `fabric_twill__HEX`, ...) are the Phase 1 library sets with the Phase 1 tint convention. Multi-colour garments are split per face label into several slots on the same base (jacket / shirt / jeans ...); ties go to a `char_atlas` swatch. Guests have 7-10 slots.

## Pools and rules (`gen_pools.py`)

- Sex alternates, ages stratified 20-35 / 36-54 / 55-72, ethnicity groups (caucasian, african, asian, mixed) cycled; MPFB race macros, skin tone, hair and iris colours per group; greys from 48+ (always from 58).
- Face: the cast's stylised head base + one head shape + 9 random signed targets (nose, mouth, chin, cheeks, brows, ears ...) within natural ranges, group tendencies, age targets from 45, weight targets; `face_ok` rejects specs with more than 3 strong offsets or too much total offset.
- Skin source by sex / age band / light-dark family; men: 30 % painted beard (not with grey hair), 25 % stubble.
- Hair per sex (with age / group limits); men 50+: 30 % bald, 55 % of short cuts receding.
- Looks per sex/age (`LOOKS`), colours from the Route 66 palette `PAL` by role (`ROLE_COLOURS`) with rules: at most one saturated large garment, no repeated colour, at most one muted colour (mostly), never two pale large garments.
- Shoes per sex (no sneakers with dresses / suits), glasses 20 % (45 % over 45), hats ~17 % (hair cut under the hat), earrings 45 % of women, one of the Phase 1 guest bags recoloured.

## Adding assets

1. Only CC0 (check `/home/claude/mpfbx/packs/<pack>/packs/<pack>.json`); never the three CC-BY assets above.
2. Hair / brows / shoes / hats / glasses: add the asset to its pool in `gen_pools.py` (glasses need a lens rule from `recolour.py`/`recolour2.py`, shoes a sock-patch UV rect if they have one).
3. Garments: add to `GARMENTS` with a label rule (`whole`, `zsplit` (above/below pelvis), `june` (UV), `suit05`, `suit_tie`, `worksuit`, `white_shirt`; new rules go in `genshared.rule_labels`) and recolour parameters per label, then use it in a `LOOKS` entry mapping each label to a colour role, `None` (delete faces), `tie` (char_atlas swatch) or `('same', label)`. Check `build/debug/labels_<base>.png` after the first run.
4. Skins: add to `SKINS`. Run `generate.py`; missing shared sets are made on demand, existing ones are kept (delete `build/shared_meta/<base>.json` to remake one).

## QA (per guest, `build/state.json`, `look.json`)

Verify (FBX re-import: hierarchy, facing +X, right hand -Y, rest bones, soles z=0), tris <= 30k (garments decimated to fit, never hair), <= 10 slots, <= 4 influences, no unweighted vertices, A_Hurry CYCLE 2.935-2.955 m, lowest foot within 4 mm of the floor in every clip, bag verts inside body/legs <= 1 (1 = Cal's camera-bag strap vertex at the wrist, as on Cal), <= 12 hair card vertices more than 4 mm outside the hat above the brim band (cloche sides; not visible), rest-pose body/inner garment poking > 1.5 mm through a garment away from collars/cuffs/hems <= 30 verts, inward-facing area fraction (inverted shells) body < 15 %, garments < 12 %. Failing specs are resampled (up to `--attempts`).

## Guests (seed 66)

| Guest | Sex | Age | Group | Height m | Tris | Slots | A_Hurry CYCLE m | QA | Look |
|---|---|---|---|---|---|---|---|---|---|
| G01 | m | 49 | caucasian | 1.7312 | 26,912 | 9 | 2.94 | OK | shirt_jeans, short01 |
| G02 | f | 38 | asian | 1.6275 | 27,122 | 9 | 2.942 | OK | tee_jeans, long01 |
| G03 | f | 52 | african | 1.6873 | 27,071 | 9 | 2.944 | OK | blouse_skirt, short02 |
| G04 | m | 58 | asian | 1.6813 | 26,620 | 9 | 2.941 | OK | shirt_jeans, culturalibre_hair_02 |
| G05 | m | 24 | asian | 1.5775 | 26,454 | 9 | 2.949 | OK | sweater_jeans, short04 |
| G06 | f | 50 | african | 1.6777 | 26,258 | 9 | 2.948 | OK | skirt_suit, ponytail01 |
| G07 | m | 20 | caucasian | 1.7343 | 23,900 | 9 | 2.942 | OK | longsleeve_jeans, short02 |
| G08 | f | 69 | mixed | 1.6599 | 26,827 | 9 | 2.944 | OK | skirt_suit, rehmanpolanski_hair_bun_brown |
| G09 | f | 25 | mixed | 1.6546 | 26,444 | 9 | 2.942 | OK | sweater_jeans, toigo_inverted_bob |
| G10 | m | 66 | caucasian | 1.7129 | 26,616 | 10 | 2.94 | OK | jacket_jeans, short01 |
| G11 | m | 71 | mixed | 1.9102 | 26,242 | 10 | 2.948 | OK | jacket_jeans, short04 |
| G12 | f | 25 | african | 1.6684 | 26,828 | 9 | 2.949 | OK | tee_jeans, toigo_curled_under_bob |

## Named people from fixed briefs

`generate.py --briefs [--only Opal,Gus]` pins the attributes in `gen_briefs.py` and lets the seed fill the rest; same steps, checks, layout and shared textures, state in `build/state_briefs.json`. New ids also go in `p2ctx.BRIEF_IDS`. Review: `genreview.py briefs|clerk`. The clerk has no bag and no A_Hurry (`anim_clerk.py`: A_IdleStaff, A_Serve over a 1.05 m counter, A_Nap).

| Id | Who | Height m | Tris | Slots | A_Hurry CYCLE m | QA |
|---|---|---|---|---|---|---|
| Opal | Opal Finch, birdwatcher, f 62 | 1.6283 | 89,955 | 12 | 2.949 | FAIL |
| Gus | Gus Novak, touring accordionist, m 50 | 1.7512 | 26,892 | 10 | 2.94 | OK |
| Lena | Lena Marsh, antique picker, f 42 | 1.6806 | 25,959 | 9 | 2.948 | OK |
| Dale | Dale Pruitt, long-haul trucker, m 55 | 1.8935 | 26,827 | 10 | 2.94 | OK |
| Vern | Vern Whitlow, ghost enthusiast, m 35 | 1.8557 | 26,020 | 9 | 2.942 | FAIL |
| DotK | Dot Kowalski, retired bookkeeper, f 74 | 1.4461 | 25,932 | 9 | 2.943 | OK |
| Clerk | front desk clerk, m 30 | 1.7636 | 25,675 | 9 | n/a | OK |
| Rusty | Rusty Dial, regional radio DJ, m 57 | 1.7797 | 107,657 | 12 | 2.943 | FAIL |
| Marge | Marge Pettibone, county fair pie champion, f 67 | 1.5853 | 131,338 | 20 | 2.944 | FAIL |
| Buck | Buck the Jackalope, minor league mascot, m 30 | 2.1279 | 90,775 | 12 | 2.965 | FAIL |
| Saint | The Gravel Saints (their singer), on a comeback tour, m 52 | 1.9175 | 131,086 | 15 | 2.946 | FAIL |
| Pip | Pip Larkin, travel vlogger, f 24 | 1.8175 | 43,136 | 13 | 2.942 | OK |
| Ghost | Ghost O'Clock (its host), ghost-hunting TV, m 38 | 1.8493 | 74,270 | 13 | 2.94 | FAIL |
| Lorenzo | Lorenzo Dashwell, film star in hiding, m 44 | 1.9073 | 116,918 | 13 | 2.94 | FAIL |
| Handy | the handyman, m 54 | 1.7816 | 27,464 | 11 | n/a | FAIL |
| Runner | the stock runner, m 23 | 1.8938 | 80,168 | 13 | n/a | OK |
| Bride | the bride, f 29 | 1.648 | 78,987 | 14 | 2.944 | FAIL |
| Groom | the groom, m 31 | 1.9588 | 35,674 | 14 | 2.94 | FAIL |
