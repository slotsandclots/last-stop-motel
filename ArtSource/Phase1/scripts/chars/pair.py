import sys
from PIL import Image
names = sys.argv[1:-1]; out = sys.argv[-1]
rows = []
for n in names:
    a = Image.open(f'/home/claude/art/phase1/characters/{n}/counter.png').resize((400, 500))
    b = Image.open(f'/home/claude/art/phase1/characters/{n}/full.png').resize((600, 500))
    im = Image.new('RGB', (1000, 500)); im.paste(a, (0, 0)); im.paste(b, (400, 0)); rows.append(im)
o = Image.new('RGB', (1000, 500 * len(rows)))
for i, r in enumerate(rows): o.paste(r, (0, 500 * i))
o.save(out)
