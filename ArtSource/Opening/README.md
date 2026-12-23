# Opening cinematic: pickup and owner

`Tools/ImportOpening.py` imports this folder into `/Game/Art/Opening`. `Source/LastStopMotel/Opening.cpp` uses it, and falls back to plain shapes without it.

- `SM_Pickup*.fbx`, `SM_Cactus.fbx`: modelled and painted by `source/truck.py`, `props.py` and `bake.py` in Blender 5.3. No outside assets.
- `SK_Owner.fbx`: guest G01 from the character generator (MPFB, CC0 assets), with the trucker cap from Dale and two extra bones, `toolbox` and `hammer`.
  `source/groom.py` and `shirt.py` then rebuild him up close with the VIP guests' strand tools (`vipkit.py`): beard, hair, brows, lashes, teeth, his own cap, and the shirt's pockets, buttons and cuffs.
- `SM_PlankA/B.fbx`: weathered boards for the doors and windows, from `source/plank.py`. `Opening.cpp` stretches them to each board's size.
- `anims/`: made by `source/perform.py`. `A_Arrive` starts at 10.4 s on the cinematic's clock and is in the set's own space, so its timing and marks must match `OpeningPlan.h`.
  - `play.py` is the performance: recordings of real people from the CMU motion capture database, fitted to the owner and the set by `cap.py` and read by `mocap.py`. Takes used: 69_12, 143_12, 40_10, 137_41, 80_43, 123_10, 79_69 and 137_28, from the BVH conversion at github.com/una-dinosauria/cmu-mocap.
  - `act.py` has what is still keyed by hand: driving, climbing out, the four time-lapse repairs, the face and the mouth. The mouth follows the two recorded lines (`SAY`). Some poses start from Quaternius' Universal Animation Library (CC0).
  - The scripts use working folders under `/tmp`. `preview/setup.sh` lays them out from this folder.
- `source/mocap/`: the eight recordings. `source/*.blend`: the owner and pickup at each stage (`owner_rig` > `owner_rig_face` > `owner_rig2` > `owner`, `truck_raw` > `opening_truck`), with textures linked from `textures/` and `Phase2/Generated/_Shared`. `source/originals/`: guests G01 and Dale and the unedited textures. `source/tools/`: checks and close-up renders used along the way, such as `fast.py`, which lists the quickest joint turns.
- `preview/`: renders the film without Unreal. See its README.

Credit for the recordings, which are free for commercial use but not CC0: "The data used in this project was obtained from mocap.cs.cmu.edu. The database was created with funding from NSF EIA-0196217."
