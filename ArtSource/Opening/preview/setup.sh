#!/bin/bash
# Lays out the working folders the opening's scripts expect (/tmp/own, /tmp/op, /tmp/cmu, /tmp/old and a few more)
# from this repository. Linux or WSL. Run "git lfs pull" first, from anywhere inside the repository.
set -e
R=$(cd "$(dirname "$0")/../../.." && pwd); A=$R/ArtSource/Opening; S=$A/source; P=$A/preview; SH=$R/ArtSource/Phase2/Generated/_Shared/textures
# Blender working folder
mkdir -p /tmp/own/tk /tmp/own/lfs_pending/ArtSource/Opening/{anims,textures}
cp $S/*.py $S/tools/*.py $S/tools/*.sh /tmp/own/
cp $S/*.blend /tmp/own/tk/; cp $A/textures/opening_* /tmp/own/tk/; cp $S/originals/*.png /tmp/own/
# Motion capture takes, in the layout mocap.py reads
mkdir -p /tmp/cmu/w; cp $S/mocap.py $S/tools/{find,m,sheet,turn}.py /tmp/cmu/w/
for f in $S/mocap/*.bvh; do b=$(basename $f); n=$(printf %03d ${b%%_*}); mkdir -p /tmp/cmu/r/data/$n; cp $f /tmp/cmu/r/data/$n/; done
# Shared character pieces
mkdir -p /tmp/vip/phase2 /home/claude/art/scripts/phase2 /tmp/p2/phase2/generated/{G01,Dale,_Shared/textures}
cp $S/vipkit.py /tmp/vip/phase2/; cp $S/rig.py /home/claude/art/scripts/phase2/
cp $S/originals/G01.blend /tmp/p2/phase2/generated/G01/; cp $S/originals/Dale.blend /tmp/p2/phase2/generated/Dale/
cp $SH/* /tmp/p2/phase2/generated/_Shared/textures/; cp $A/textures/gen_* /tmp/p2/phase2/generated/_Shared/textures/
# The blends in this folder link textures relative to themselves; put the same relative layout next to the copies
mkdir -p /tmp/own/textures /tmp/Phase2/Generated/_Shared; cp $A/textures/* /tmp/own/textures/; ln -sfn /tmp/p2/phase2/generated/_Shared/textures /tmp/Phase2/Generated/_Shared/textures
# Preview renderer
mkdir -p /tmp/op/js; cp -r $P/{page.html,shoot.js,dump.cpp,mix.py,zz.py,stub,models,voice} $P/*.sh /tmp/op/; cp $P/package*.json /tmp/op/js/
(cd /tmp/op/js && npm ci --silent)
# The preview compiles the motel's set-building code against small stand-ins for Unreal. They only cover the game as it
# was at 104cc43, so the current opening code is laid over that version.
if [ ! -e /tmp/old ]; then
    git -C $R worktree add --detach /tmp/old 104cc43
    git -C /tmp/old apply $P/preview_source.patch
    # The stand-ins can't compile the Phase 3 surfaces, so this one file is older still. That is why the preview's walls are plain.
    git -C $R show af7b312:Source/LastStopMotel/ArtSlots.cpp >/tmp/old/Source/LastStopMotel/ArtSlots.cpp
fi
echo ready
