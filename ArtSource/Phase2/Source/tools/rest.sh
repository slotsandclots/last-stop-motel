cd /tmp; P=/home/claude/bvenv/bin/python; S=/home/claude/art/scripts/phase2; n=$1
case $n in Ben|June|Maya|Ria|Cal|Sam|Dot) st="face export measure verify";; *) st="face export measure verify checks genqa";; esac
for s in $st; do $P -I $S/$s.py $n > /tmp/mk_${n}_$s.log 2>&1 || { echo FAIL $n $s; tail -5 /tmp/mk_${n}_$s.log; exit 1; }; done; grep -h "VERIFY\|QA" /tmp/mk_${n}_*.log | tail -3
