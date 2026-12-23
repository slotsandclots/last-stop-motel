"""compare.png: rows Ben/June; left = current phase-1 counter view, right = MPFB test at the same framing."""
from PIL import Image, ImageDraw, ImageFont
P1 = '/home/claude/art/phase1/characters'; NEW = '/home/claude/art/mpfb_test'
W, H, top = 640, 800, 44
im = Image.new('RGB', (2 * W + 12, 2 * (H + top) + 12), (245, 238, 228)); d = ImageDraw.Draw(im)
try: f = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 22)
except Exception: f = ImageFont.load_default()
for r, n in enumerate(['Ben', 'June']):
    y = r * (H + top + 12)
    for c, (path, lab) in enumerate([(f'{P1}/{n}/counter.png', f'{n} - current (phase 1, script-built)'),
                                     (f'{NEW}/{n}/counter.png', f'{n} - MPFB 2 + CC0 test')]):
        x = c * (W + 12)
        d.text((x + 10, y + 10), lab, fill=(60, 40, 30), font=f)
        im.paste(Image.open(path).convert('RGB').resize((W, H)), (x, y + top))
im.save(f'{NEW}/compare.png'); print(im.size)
