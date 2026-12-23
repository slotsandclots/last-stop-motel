#!/bin/bash
# Build + export + render every character (sequential; each uses 4 render threads).
cd /home/claude/art/scripts/chars
for n in ${@:-June Ben Maya Ria Cal Sam Dot}; do
  /home/claude/bvenv/bin/python -I build.py $n > /tmp/build_$n.log 2>&1
  grep -h "tris\|check_rig\|done\|Error\|rror" /tmp/build_$n.log | grep -v CUEW | tail -4
done
