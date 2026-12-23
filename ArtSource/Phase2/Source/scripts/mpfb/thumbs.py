import sys, glob, os
from PIL import Image, ImageDraw
root, kind, out = sys.argv[1], sys.argv[2], sys.argv[3]
items = []
for p in sorted(glob.glob(f'{root}/*/{kind}/*/*.thumb')):
    pack = p.split('/')[-4]; name = p.split('/')[-2]
    items.append((pack, name, p))
W = 160; cols = 8
rows = (len(items) + cols - 1) // cols
im = Image.new('RGB', (cols * W, rows * (W + 24)), 'white'); d = ImageDraw.Draw(im)
for i, (pack, name, p) in enumerate(items):
    x, y = (i % cols) * W, (i // cols) * (W + 24)
    try:
        t = Image.open(p).convert('RGBA').resize((W, W)); bg = Image.new('RGBA', t.size, 'white'); bg.alpha_composite(t); im.paste(bg.convert('RGB'), (x, y))
    except Exception as e: pass
    d.text((x + 2, y + W), name[:26], fill='black'); d.text((x + 2, y + W + 11), pack[:26], fill='gray')
im.save(out); print(len(items))
