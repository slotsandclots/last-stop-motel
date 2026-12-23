cd /tmp; J="$1"; shift; for n in "$@"; do echo $n; done | xargs -P2 -I{} sh -c "/home/claude/bvenv/bin/python -I /tmp/av.py \$(ls /home/claude/art/phase2/generated/build/{}/work/char.blend /home/claude/art/phase2/build/{}/work/char.blend 2>/dev/null|head -1) /tmp/ig/a_{}.jpg \"$J\" >/tmp/av_{}.log 2>&1"
python3 - "$@" <<'P'
import sys
from PIL import Image
N=sys.argv[1:];I=[Image.open(f'/tmp/ig/a_{n}.jpg') for n in N];s=min(1,1200/I[0].width);I=[i.resize((int(i.width*s),int(i.height*s))) for i in I];W=max(i.width for i in I);H=max(i.height for i in I);r=(len(I)+1)//2;q=Image.new('RGB',(2*W,r*H));[q.paste(m,(W*(i%2),H*(i//2))) for i,m in enumerate(I)];q.save('/tmp/ig/a4.jpg',quality=90)
P
