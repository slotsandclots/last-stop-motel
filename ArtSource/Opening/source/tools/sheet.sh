# sheet.sh prefix cols
cd /tmp/own/tk; n=$(ls $1[0-9][0-9].jpg | wc -l); ffmpeg -v error -y -start_number 0 -i $1%02d.jpg -frames:v 1 -vf "tile=$2x$(( (n+$2-1)/$2 ))" $1m.jpg
