# Last Stop Motel: Phase 0 art source (Room 101 + front desk)

Style: stylized-real "sun-faded Route 66" (locked 2026-12-20). Made in Blender 5.3 from scripts. All original art, no paid assets. Fonts: Oswald and Barlow Condensed (SIL OFL, licences in ui/fonts).

- spec/: STYLE.md (style sheet) and fit_boxes.json (pivot and placeholder box for each of the 29 slots, Unreal cm).
- props/<Slot>/: SM_<Slot>.fbx (import this), <Slot>.blend (source) and preview.png. Pivot = the slot pivot in fit_boxes.json.
- textures/: <material>_BaseColor (sRGB), _ORM (linear: R AO, G roughness, B metallic), _Normal_DX (Unreal). The OpenGL normals Blender uses can be rebuilt with scripts/materials.
- lighting/: LIGHTING.md (light values, post-process, presets), lights.json, DefaultEngine.ini.proposed (proposal only, not applied).
- ui/: UI_STYLE.md, hud_styleframe.png, icons_sheet.png, fonts/.
- renders/: final look-dev renders, REVIEW.md (the independent review) and FIXES.md (what was fixed or deferred).
- scripts/: the Blender and Python scripts that build everything.

Import into Unreal: run Tools/ImportArt.py (see its header). It imports the textures, builds M_Motel_Master and one MI_ per material, imports every mesh into /Game/Art/Phase0/Meshes and checks each against its placeholder box (Saved/ArtImport.log). At runtime AMotelSite::Dress() (Source/LastStopMotel/ArtSlots.cpp) hangs each mesh on its placeholder and hides the placeholder, which keeps its tag and collision. Tick "Show Placeholders" on BP_RoadsideMotel to see the old shapes.
