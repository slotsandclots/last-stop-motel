# Last Stop Motel — Phase 0 style sheet (art director)

Style (locked by Noble, 2026-12-20): **stylized-real "sun-faded Route 66"**. Real-world proportions, softened and slightly chunky; clean PBR; readable at 3 m in under a second. Grounded, warm, a little humorous. Not toy-like, not photoreal.

## Shape rules
- Every hard edge gets a bevel: furniture 6-12 mm (2-3 segments), small props 2-4 mm. No razor edges, no 1-segment chamfers on hero props.
- Simplify: model the silhouette and the 2-3 details that say what the object is (drawer pulls, piping on a mattress, a pump on a soap bottle). Skip screws, fine stitching.
- Hero props (bell, key fob, sign plaques) may be 10-20% chunkier than real. Everything must still fit its fit box (spec/fit_boxes.json) within 5 cm, and must not leave large gaps either (fill at least ~80% of the box in its main dimensions).
- Soft goods (bedding, laundry, towels) get thickness, rounded folds and a slight sag. No paper-thin planes.
- Budget: small prop 300-3k tris, furniture 2k-12k tris, bedding up to 15k.

## Palette (keep; from the current game)
door teal #1D8283 · stucco terracotta #CD7342 · cream trim #FFEECE · sunset gold #F7B451 · deep teal #1F6E73 · walnut #6B4130 · rust #B93F29 · UI navy #08202A.
Interactive props sit one step brighter/more saturated than set dressing.

## Materials
Use only the named library materials in scripts/artkit.py (MATERIALS). Tiling materials use world-scale UVs: 1 UV unit = 1 m (cube projection / smart project scaled to real size). Unique textures (print_desert, clipboard_sheet, ledger_page, keytag_101, soda_label, takeout_print, plaque_front_desk, screen_tv) use 0-1 UVs. Added in the review pass: `screen_tv` (Room_TV glass) and `bulb_frosted` (vanity globes, a Glow slot like the lamp shade).
Materials: mid roughness, no photo noise, gentle hand-made wear on edges (wood, metal), clean interiors. Dirty-state props (laundry, trash, grime) must read as dirty at a glance.

## Pivots, axes, export
- One FBX per slot: props/<Slot>/SM_<Slot>.fbx, object origin = the slot pivot. Use artkit.export().
- Blender (x, y, z) = Unreal (X, -Y, Z)/100. Room front wall faces -X; things "facing into the room" from the back wall face -X.
- No collision meshes: gameplay keeps the placeholder proxies for collision.
- Keep the hard surfaces in the spec notes exact (vanity counter Z 95, mirror plane X 486, shelf tops, desk top Z 107.5).
