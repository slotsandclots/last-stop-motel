#!/bin/bash
# Ben in-game build: prep -> anim -> bag -> tex (-> export.py, measure.py, verify.py, review.py)
set -e
P=/home/claude/bvenv/bin/python; S=/home/claude/art/scripts/mpfb_ingame
cd /tmp
for s in prep anim bag tex; do echo "== $s"; $P -I $S/$s.py 2>&1 | grep -vE "INFO|^\s*$|glTF|Read blend|Saved|WARNING|Vulkan|libEGL" || true; done
