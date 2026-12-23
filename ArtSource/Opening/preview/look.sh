# look.sh name frames...  (4 parallel)
cd /tmp/op; n=$1; shift; rm -rf $n; a=("$@"); k=$(( (${#a[@]}+2)/3 )); for i in 0 1 2; do s=("${a[@]:i*k:k}"); [ ${#s[@]} -gt 0 ] && timeout 200 node shoot.js $n 960 540 "${s[@]}" | grep -v GL & done; wait
ls $n/*.jpg | sort | sed "s#^#file /tmp/op/#" > $n.txt; ffmpeg -v error -y -f concat -safe 0 -i $n.txt -vf "crop=960:404:0:68,scale=790:-1,tile=2x$(( (${#a[@]}+1)/2 ))" -frames:v 1 $n.jpg
