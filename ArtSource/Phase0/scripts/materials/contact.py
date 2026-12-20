"""Review contact sheet: each texture tiled 2x2 (seam check) + full-res crop. python -I contact.py out.png kind names..."""
import sys
from PIL import Image, ImageDraw
TEX = '/home/claude/art/phase0/textures'
out, kind, names = sys.argv[1], sys.argv[2], sys.argv[3:]
T = 300; cols = 4
sheet = Image.new('RGB', (cols * (T * 2 + 10), ((len(names) + cols - 1) // cols) * (T + 24)), (40, 40, 40))
d = ImageDraw.Draw(sheet)
for i, n in enumerate(names):
    im = Image.open(f'{TEX}/{n}_{kind}.png').convert('RGB')
    w, h = im.size
    big = Image.new('RGB', (w * 2, h * 2))
    for x in (0, w):
        for y in (0, h): big.paste(im, (x, y))
    # 2x2 tiles = 2 m shown at T px, plus a crop of the centre seam at 1:1 (300 px = 29 cm)
    a = big.resize((T, T), Image.LANCZOS)
    b = big.crop((w - T // 2, h - T // 2, w + T // 2, h + T // 2))
    x0 = (i % cols) * (T * 2 + 10); y0 = (i // cols) * (T + 24)
    sheet.paste(a, (x0, y0 + 20)); sheet.paste(b, (x0 + T, y0 + 20)); d.text((x0 + 2, y0 + 4), n, fill=(255, 255, 255))
sheet.save(out)
