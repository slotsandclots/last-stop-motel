# Opening cinematic: pickup and owner

`Tools/ImportOpening.py` imports this folder into `/Game/Art/Opening`. `Source/LastStopMotel/Opening.cpp` uses it, and falls back to plain shapes without it.

- `SM_Pickup*.fbx`, `SM_Cactus.fbx`: modelled and painted by `source/truck.py`, `props.py` and `bake.py` in Blender 5.3. No outside assets.
- `SK_Owner.fbx`: guest G01 from the character generator (MPFB, CC0 assets), with the trucker cap from Dale and two extra bones, `toolbox` and `hammer`.
- `anims/`: made by `source/act.py`. The walk and standing poses start from Quaternius' Universal Animation Library (CC0); the rest is keyed by hand. `A_Arrive` starts at 10.4 s on the cinematic's clock and is in the set's own space, so its timing and marks must match `OpeningPlan.h`.
