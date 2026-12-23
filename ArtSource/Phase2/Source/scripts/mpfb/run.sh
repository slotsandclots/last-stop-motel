#!/bin/bash
# build + retarget for one character: run.sh Name
set -e
P=/home/claude/bvenv/bin/python; S=/home/claude/art/scripts/mpfb; W=/home/claude/art/mpfb_test/work
cd /tmp
$P -I $S/build.py $1 2>&1 | grep -E "Error|Trace|tris_total|line [0-9]" || true
$P -I $S/retarget.py $W/$1_base.blend $W/$1.blend Idle=Idle_Loop Walk=Walk_Loop 2>&1 | grep -E "Error|Trace|baked|line [0-9]" || true
