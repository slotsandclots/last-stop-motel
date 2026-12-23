#!/bin/bash
# Phase 2 character pipeline: build -> prep -> anim -> bag -> tex -> face -> export -> measure -> verify
# usage: run_char.sh <Name> [first_step]
set -e
P=/home/claude/bvenv/bin/python; S=/home/claude/art/scripts/phase2; N=$1; FIRST=${2:-build}
mkdir -p /home/claude/art/phase2/build/logs; cd /tmp
go=0
for s in build prep anim bag tex face export measure verify; do
  [ "$s" = "$FIRST" ] && go=1
  [ $go = 1 ] || continue
  echo "== $N $s"
  $P -I $S/$s.py $N > /home/claude/art/phase2/build/logs/${N}_$s.log 2>&1 || { echo "FAILED $N $s"; tail -20 /home/claude/art/phase2/build/logs/${N}_$s.log; exit 1; }
done
grep -h "VERIFY" /home/claude/art/phase2/build/logs/${N}_verify.log
