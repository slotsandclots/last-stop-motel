# full3.sh outdir mp4 last : whole film in 4 processes
cd /tmp/op; rm -rf $1; q=$(( ($3+4)/4 )); for p in 0 1 2 3; do b=$((p*q+q-1)); [ $b -gt $3 ] && b=$3; node shoot.js $1 1280 720 $((p*q))-$b >$1_$p.log 2>&1 & done; wait
ls $1 | wc -l; ffmpeg -v error -y -framerate 24 -start_number 0 -i $1/%05d.jpg -f s16le -ar 32000 -ac 1 -i mix.pcm -c:v libx264 -preset medium -crf 18 -pix_fmt yuv420p -c:a aac -b:a 160k -shortest -movflags +faststart $2; ls -la $2
