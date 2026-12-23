"""Before/after composites: before on top, after below, same width. -> review/fix1/<name>_ba.png"""
from PIL import Image, ImageDraw, ImageFont
R = '/home/claude/art/phase1/review'; B = '/home/claude/art/backup_p1'
pairs = {
    'counter_cast': (f'{R}/p1/counter_cast.png', f'{R}/fix1/counter_cast.png'),
    'chest_Sam': (f'{R}/p1/chest_Sam.png', f'{R}/fix1/chest_Sam.png'),
    'bib_Dot': (f'{R}/p1/bib_Dot.png', f'{R}/fix1/bib_Dot.png'),
    'walk_back_Ria': (f'{R}/p1/walk_back_Ria.png', f'{R}/fix1/walk_back_Ria.png'),
    'walk_back_Sam': (f'{R}/p1/walk_back_Sam.png', f'{R}/fix1/walk_back_Sam.png'),
    'walk_back_Dot': (f'{R}/p1/walk_back_Dot.png', f'{R}/fix1/walk_back_Dot.png'),
    'walk_side_Ria': (f'{R}/p1/walk_side_Ria.png', f'{R}/fix1/walk_side_Ria.png'),
    'walk_side_Dot': (f'{R}/p1/walk_side_Dot.png', f'{R}/fix1/walk_side_Dot.png'),
    'cast_counter': (f'{B}/cast_counter.png', f'{R}/cast_counter.png'),
    'cast_lineup': (f'{B}/cast_lineup.png', f'{R}/cast_lineup.png'),
}
try: font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 22)
except Exception: font = ImageFont.load_default()
for name, (a, b) in pairs.items():
    ims = [Image.open(a).convert('RGB'), Image.open(b).convert('RGB')]
    W = min(1600, max(i.width for i in ims))
    ims = [i.resize((W, round(i.height * W / i.width)), Image.LANCZOS) for i in ims]
    bar = 34; H = sum(i.height for i in ims) + 2 * bar
    out = Image.new('RGB', (W, H), (24, 24, 24)); d = ImageDraw.Draw(out); y = 0
    for lab, im in zip(('BEFORE (review p1)', 'AFTER (review fix 1)'), ims):
        d.text((10, y + 5), lab, fill=(240, 220, 160), font=font); y += bar
        out.paste(im, (0, y)); y += im.height
    out.save(f'{R}/fix1/{name}_ba.png'); print(name, out.size)
