# Previewing the opening without Unreal

Renders the whole 46.2 s film in a browser from the game's own `Opening.cpp`, `OpeningPlan.h` and `OpeningSound.h`, compiled against small stand-ins for Unreal (`stub/`). Use it to judge staging, timing, models and movement. Judge light and surfaces only in Unreal: here the sky is plain, and the hills and walls are an older version of the game.

Needs Linux or WSL, Git LFS, Node 22 with Playwright's Chromium, g++, ffmpeg, Python 3 with numpy and Pillow. To rebuild models or clips, also a Python 3.13 environment at `/tmp/bv` with `bpy` 5.3.1.

```
git lfs pull
ArtSource/Opening/preview/setup.sh                    # lays out /tmp/own, /tmp/op, /tmp/cmu and /tmp/old
cd /tmp/op
bash runO.sh && python3 mix.py                        # compile, write op.jsonl (1,108 frames of the scene) and the sound
node shoot.js stills 1280 720 326 742 990             # single frames; frame = seconds x 24
bash full4.sh full film.mp4 1107                      # the whole film, about 3 minutes
bash /tmp/own/go.sh                                   # rebuild the clips (perform.py), then export FBX to /tmp/own/lfs_pending and GLB to /tmp/op/models
```

- After changing `Opening*.cpp` or `.h`, copy them to `/tmp/old/Source/LastStopMotel` and run `runO.sh` again. `preview_source.patch` is what the current opening code changes on top of 104cc43.
- `page.html` is the renderer (three.js), `dump.cpp` steps the game code and writes each frame's parts, `mix.py` lays the owner's two lines from `voice/` over the sound, `zz.py` makes contact sheets.
- `films/`: preview v9 is the newest cut. `opening_cinematic_unreal_v5.mp4` is older staging, filmed in Unreal: use it to see the real light.
