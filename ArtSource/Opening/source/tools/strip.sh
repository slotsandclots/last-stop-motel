# strip.sh name res cols opts... -- views : renders in 3 processes
cd /tmp/own; n=$1; r=$2; c=$3; shift 3; o=(); while [ "$1" != -- ]; do o+=("$1"); shift; done; shift; a=("$@"); rm -f tk/$n*.jpg; k=$(( (${#a[@]}+2)/3 ))
for p in 0 1 2; do s=("${a[@]:p*k:k}"); [ ${#s[@]} -gt 0 ] && /tmp/bv/bin/python see.py tk/owner.blend tk/${n}p$p $r "${o[@]}" "${s[@]}" >/dev/null 2>&1 & done; wait
i=0; for p in 0 1 2; do for f in tk/${n}p$p??.jpg; do [ -f $f ] && mv $f $(printf tk/$n%02d.jpg $i) && i=$((i+1)); done; done; bash sheet.sh $n $c
