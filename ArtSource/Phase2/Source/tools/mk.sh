# mk.sh NAME : anim, bag, gentex, face on the work files
P=/home/claude/bvenv/bin/python; S=/home/claude/art/scripts/phase2; cd /tmp
for n in "$@"; do for s in anim bag ${TEXSTEP:-gentex} face; do $P -I $S/$s.py $n > /tmp/mk_${n}_$s.log 2>&1 || { echo FAIL $n $s; tail -8 /tmp/mk_${n}_$s.log; exit 1; }; done; grep -h "CMU\|FACE\|grounded" /tmp/mk_${n}_*.log; done
