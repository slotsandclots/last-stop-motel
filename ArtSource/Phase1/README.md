# Phase 1 art: guests and Dot

Seven skinned characters (June, Ben, Maya, Ria, Cal, Sam, Dot) on one shared skeleton, and five shared animations.
Made in Blender 5.3 with Python (scripts/). Import into Unreal with Tools/ImportCharacters.py after Tools/ImportArt.py.

- characters/<Name>/SK_<Name>.fbx: mesh + skeleton, faces +X, feet at 0, cm after import. <Name>.blend is the source.
- anims/A_Idle, A_Hurry (guests walking, 2.80 m per loop), A_Walk (Dot, 1.92 m per loop), A_IdleStaff, A_Clean.
- textures/: BaseColor (sRGB), ORM (AO, roughness, metallic), Normal (OpenGL), Normal_DX (Unreal).
- Material slots are named <material> or <material>__<HEX>; the import makes MI_<slot> with Tint = HEX.
- CAST.md and ANIMS.md: budgets, contact frames, known issues. review/: renders and the review notes.
