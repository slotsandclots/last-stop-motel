# ss.sh out cols res angle blend frames... : 4 processes, one sheet
o=$1;c=$2;r=$3;a=$4;b=$5;shift 5;f=("$@");n=${#f[@]};k=$(( (n+3)/4 )); k=$(( (k+c-1)/c*c ))
for p in 0 1 2 3; do s=("${f[@]:p*k:k}"); [ ${#s[@]} -gt 0 ] && OMP_NUM_THREADS=1 /tmp/bv/bin/python /tmp/own/seea.py /tmp/own/$b /tmp/own/$o.p$p.jpg $c $r $a "${s[@]}" >$o.p$p.log 2>&1 & done; wait
ls $o.p?.jpg | sed 's/^/-i /' | xargs echo | { read i; m=$(ls $o.p?.jpg | wc -l); [ $m = 1 ] && cp $o.p0.jpg $o || ffmpeg -v error -y $i -filter_complex "vstack=inputs=$m" $o; }; rm -f $o.p*
