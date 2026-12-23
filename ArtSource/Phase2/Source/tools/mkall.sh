for n in "$@"; do case $n in Ben|June|Maya|Ria|Cal|Sam|Dot) echo "$n tex";; *) echo "$n gentex";; esac; done | xargs -P4 -L1 sh -c 'TEXSTEP=$1 /tmp/mk.sh $0' | grep "Brisk\|FAIL\|Error\|A_Walk"
