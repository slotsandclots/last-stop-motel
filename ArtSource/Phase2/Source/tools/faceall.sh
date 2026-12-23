S="$1"; shift; cd /tmp; P=/home/claude/bvenv/bin/python
for n in "$@"; do echo $n; done | xargs -P4 -I{} sh -c "$P -I /home/claude/art/scripts/phase2/face.py {} > /tmp/mk_{}_face.log 2>&1; grep -h 'FACE\|lift\|Error' /tmp/mk_{}_face.log"
for n in "$@"; do echo $n; done | xargs -P2 -I{} sh -c "$P -I /tmp/fv.py \$(ls /home/claude/art/phase2/generated/build/{}/work/char.blend /home/claude/art/phase2/build/{}/work/char.blend 2>/dev/null|head -1) /tmp/ig/f_{}.jpg \"$S\" >/tmp/fv_{}.log 2>&1"
$P - "$@" <<'P'
import sys
from PIL import Image
I=[Image.open(f'/tmp/ig/f_{n}.jpg') for n in sys.argv[1:]];k=int(sys.argv and 1);h=I[0].height;q=Image.new('RGB',(I[0].width,h*len(I)));[q.paste(m,(0,h*i)) for i,m in enumerate(I)];q.save('/tmp/ig/ff.jpg',quality=88)
P
