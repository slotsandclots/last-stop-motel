# Phase 2 characters: working sources

Everything used to make the people in `ArtSource/Phase2` (Ben, June, Maya, Ria, Cal, Sam, Dot) and `ArtSource/Phase2/Generated`
(all others). State of 2026-12-23, when the art was handed over. Unreal only reads the folders next to this one, never this one.

| Folder | What it is | Where the scripts expect it |
|---|---|---|
| `scripts/` | The pipeline. `phase2/` is current; `mpfb/`, `chars/`, `artkit.py`, `charkit.py` are used by it; the rest made older phases | `/home/claude/art/scripts` |
| `build/<Name>/work` | `char.blend` (the master: mesh, rig, all clips, face shapes), `prep.blend` (before animation), measurements | `/home/claude/art/phase2/build` |
| `generated_build/` | The same for generated people and VIPs, plus their `specs/`, `state*.json` and the final `<Name>/<Name>.blend` | `/home/claude/art/phase2/generated/build` (the final `.blend` goes in `generated/<Name>/`) |
| `random_batch/` | G01 to G12, random guests, not in the game. G01 is the base of the opening's owner: keep it out of the guest cast | `/home/claude/art/phase2/generated` |
| `mocap/cmu_takes_used.zip` | The 20 motion capture takes in use (BVH) | unzip into `/tmp/mc/r` (path at the top of `scripts/phase2/mocap.py`) |
| `tools/` | Small helpers: contact sheets of clips and faces, pop and speed numbers, rebuild loops. They expect to be in `/tmp` | `/tmp` |

Paths are absolute, from the Linux machine this was made on. Recreate that layout or search and replace `/home/claude/art`.

## What to install

- Python 3.13 with `bpy` 5.3.1, `numpy`, `pillow` in a venv (`/home/claude/bvenv`). Run scripts with `python -I`.
- MPFB 2.0.18 (the MakeHuman add-on for Blender) as an extension in `bl_ext.user_default.mpfb`.
- MakeHuman CC0 asset packs in `/home/claude/mpfbx/packs` (1.2 GB, too big to keep here): bodyparts05, dress01, eyebrows01,
  eyelashes01, glasses01, hair01, hats01, makehuman_system_assets, pants01, poses01, shirts01, shoes01, skins01, skins02,
  skirts01, suits01, system_clothes_materials01, system_hair_materials01, underwear04. They are on the MakeHuman community site.
  Only a rebuild from `genbuild` or `build` needs them all; `face` needs MPFB itself and the character's own assets; a change to
  clips needs only `prep.blend`.

## Steps

`run_char.sh <Name> [first step]` for the seven hand-made people, `generate.py --briefs --only <Name>` for the others:
build (or genbuild), prep, anim, bag, tex (or gentex), **face**, export, measure, verify, then checks and genqa for generated ones.
`tools/mkall.sh NAMES` reruns anim to face and `tools/rest.sh NAME` runs face to the checks, which is how the current set was made.
`face` was added to `run_char.sh` and `generate.py` at the handover; those two were not run end to end with it.

- **anim.py** makes the older clips, then calls **anim_cap.py**, which fits recorded movement: `still()` for A_Idle, A_IdleStaff
  and A_Talk, `walk()` for A_Brisk (2.3 m/s) and A_Walk (2.1 m/s), `desk_arm()` for the free arm. **cap_cast.py** says which take
  and seconds each person uses. **anim_vip.py** has the VIPs' held props, **anim_clerk.py** and **anim_crew.py** the staff's jobs.
- **face.py** adds shape keys from MakeHuman's own expression targets, and a teeth mesh: Blink, Jaw, Wide, Round, Smile, Frown,
  BrowUp, BrowDown on the face, LookL, LookR, LookU, LookD on the eyes. The game drives them (`FaceBook.h`, `ArtSlots.cpp`).
- **export.py** writes `SK_<Name>.fbx`, `anims/*.fbx` and the preview `.blend`. **vipkit.py** has the VIPs' hand-made pieces.

Buck, Bride and Groom have no moving face, no A_Talk and no recorded movement.

## Licences

- Bodies, clothes, hair and expression targets: MakeHuman and its community, CC0 only. Never use o4saken_long01,
  elvs_reverse_french_braid_bun, sonntag78_junglebook_hair or culturalibre_heroine_boots_4, which are not CC0.
- Movement: "The data used in this project was obtained from mocap.cs.cmu.edu. The database was created with funding from NSF
  EIA-0196217." Free to use in commercial products, but **not CC0**, and not to be resold as motion data. BVH conversion:
  github.com/una-dinosauria/cmu-mocap. Keep that credit; it is not shown in the game yet.

## State

All 22 rebuilt people passed export and `verify` in Blender. **None of this version has been imported or seen in Unreal.**
An independent look at these clips was started and not finished, so no reviewer has passed them.

Known faults: Marge's hips drop 7 cm on her walk (the others about 5). Lorenzo's fingers don't close on the newspaper, and there
is a notch at his nape. Pale flecks at Rusty's nape. Ghost's beard edge. Pip's tripod near the hip. Dale's and Handy's cap brims
have a ragged corner. Bags and props can touch clothes by a few centimetres in the talking clips (`tools/pen.py` measures it).
`measure.py` reads A_Brisk's ground distance too low; the game uses 2.3 m/s times the clip's length, which is right.
