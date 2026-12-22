# Phase 3: the motel's exterior

Made from scratch in Blender and numpy; no third-party assets.

- `textures/`: 14 tileable surfaces (asphalt, stucco, planks, rock and so on). They are neutral, and take the colour each placeholder already had. `surfaces.json` holds their real sizes.
- `props/`: 36 models, each built round the pivot of the placeholder it replaces, at the same size. `models.json` holds their bounds and material slots.
- `scripts/`: `surfaces.py`, `models.py` and `props.py` make the files; `scene.py` renders the site in Blender with the same layout as `MotelSite.cpp`.

Import with `Tools/ImportExterior.py`, then open and save the OpeningShift map. Without the import, the game keeps its placeholders.
