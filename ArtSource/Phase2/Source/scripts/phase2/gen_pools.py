"""Generated guests: asset pools, colour palette and sampling rules (pure Python, no bpy).
Every asset here is CC0 (MakeHuman packs, see generated/ASSETS.md). Never add the CC-BY hairs o4saken_long01,
elvs_reverse_french_braid_bun or the CC-BY culturalibre_heroine_boots_4.

How to add an asset: put it in the right pool below (with a label rule for multi-colour garments, see genshared.py
RULES), run generate.py again; the shared neutral textures for new assets are made on demand."""
import random, math, copy

FORBIDDEN = {'o4saken_long01', 'elvs_reverse_french_braid_bun', 'culturalibre_heroine_boots_4'}


def age_macro(y): return round(.5 + (y - 25) / 65 * .5, 3)


HEAD_BASE = {'head-scale-vert-incr': .35, 'head-scale-horiz-incr': .35, 'head-scale-depth-incr': .3}   # stylised heads (as the cast)

# ---------------------------------------------------------------- Route 66 roadside palette (sRGB hex = intended mean colour)
# class: sat = saturated accent (at most one large garment per guest), mid = muted colour, neu = neutral
PAL = {
    'teal': ('2F7F86', 'sat'), 'teal_muted': ('4F7C78', 'mid'), 'teal_dark': ('2C5558', 'neu'),
    'rust': ('A4522F', 'sat'), 'rust_muted': ('8C5A45', 'mid'), 'brick': ('7E3A2E', 'mid'),
    'mustard': ('C9962E', 'sat'), 'mustard_muted': ('B09A5E', 'mid'),
    'faded_red': ('A4473E', 'sat'), 'dusty_pink': ('BA8577', 'mid'), 'plum': ('5E4462', 'mid'),
    'denim': ('3E5270', 'neu'), 'denim_dark': ('2E3848', 'neu'), 'denim_light': ('62789A', 'mid'),
    'olive': ('5E6340', 'mid'), 'sage': ('8E9C7C', 'mid'), 'khaki': ('9A8A62', 'neu'), 'sand': ('C8B08A', 'neu'),
    'cream': ('E6DAC0', 'neu'), 'white': ('E4E0D6', 'neu'), 'sky': ('A9BCCF', 'mid'),
    'grey': ('707276', 'neu'), 'charcoal': ('36373C', 'neu'), 'navy': ('2B344A', 'neu'), 'brown': ('5A4032', 'neu'),
    'black': ('2A2A2C', 'neu'),
}
ROLE_COLOURS = {
    'top':     ['cream', 'white', 'sand', 'teal', 'teal_muted', 'rust', 'mustard', 'faded_red', 'olive', 'sage', 'denim_light',
                'grey', 'navy', 'mustard_muted', 'sky', 'brick'],
    'top_f':   ['cream', 'white', 'teal', 'teal_muted', 'rust', 'mustard', 'faded_red', 'sage', 'dusty_pink', 'plum', 'sky', 'navy',
                'mustard_muted'],
    'shirt':   ['white', 'cream', 'sand', 'sky', 'sage'],
    'jacket':  ['teal', 'teal_muted', 'rust', 'rust_muted', 'mustard_muted', 'olive', 'brown', 'navy', 'khaki', 'faded_red', 'charcoal'],
    'bottom':  ['denim', 'denim_dark', 'denim_light', 'charcoal', 'khaki', 'brown', 'sand', 'navy'],
    'suit':    ['charcoal', 'navy', 'brown', 'olive', 'khaki', 'grey', 'teal_dark', 'rust_muted'],
    'skirt':   ['charcoal', 'navy', 'brown', 'khaki', 'olive', 'denim', 'rust_muted', 'teal_dark'],
    'dress':   ['teal', 'teal_muted', 'rust', 'mustard', 'faded_red', 'olive', 'sage', 'dusty_pink', 'navy', 'plum', 'denim_light'],
    'overall': ['denim', 'denim_dark', 'khaki', 'olive'],
    'sweater': ['mustard', 'rust', 'teal', 'cream', 'sage', 'olive', 'faded_red', 'dusty_pink', 'teal_muted', 'brick'],
}
TIE_SWATCHES = ['tie_burgundy', 'tie_mustard', 'rust_dark', 'canvas_navy', 'plum_dark']     # char_atlas swatches
SHOE_COLOURS = {'leather': ['5A3D2B', '6A4630', '2A2624', '8A5A3C', '4A2C26', '3A302C'],
                'sneaker': ['E6D9BF', 'E4E0D6', '9DAA8A', 'C8B08A', '707276'], 'flat': ['2A2624', '6A4630', '8A3624', '5E4462', '2C5558', 'C8B08A']}
HAT_COLOURS = ['4A2C20', '36373C', 'C8B08A', '5E6340', '2B344A', '9A8A62', '7E3A2E']

# ---------------------------------------------------------------- garments: base material per asset, label rule, parts
# parts: label -> (colour role, recolour params); genshared neutralises each label region of the source texture to light grey;
# genbuild puts each label's faces on its own slot gen_outfit_<asset>__<HEX>. A look may kill a label (faces deleted).
JEANS = dict(detail=.6, lowfreq=.6, lf_radius=24, maxr=1.3)
TEE = dict(detail=.35, lowfreq=1.0, lf_radius=24, maxr=1.15)
SHIRT = dict(detail=.35, lowfreq=.4, lf_radius=6, maxr=1.3)
CLOTH = dict(detail=.8, lowfreq=.3, lf_radius=12, maxr=1.6)
KNIT = dict(detail=.9, lowfreq=0, lf_radius=12, maxr=1.8)
GARMENTS = {
    'male_casualsuit01': dict(mhclo='male_casualsuit01/male_casualsuit01.mhclo', rule='zsplit', parts={0: SHIRT, 1: JEANS}),
    'male_casualsuit02': dict(mhclo='male_casualsuit02/male_casualsuit02.mhclo', rule='zsplit', parts={0: TEE, 1: JEANS}),
    'male_casualsuit03': dict(mhclo='male_casualsuit03/male_casualsuit03.mhclo', rule='zsplit', parts={0: dict(detail=.85, lowfreq=0, lf_radius=6, maxr=1.6), 1: JEANS}),
    'male_casualsuit05': dict(mhclo='male_casualsuit05/male_casualsuit05.mhclo', rule='suit05', parts={0: dict(detail=1.0, lowfreq=0, lf_radius=6, maxr=1.8), 1: SHIRT, 2: JEANS}),
    'male_casualsuit06': dict(mhclo='male_casualsuit06/male_casualsuit06.mhclo', rule='zsplit', parts={0: TEE, 1: JEANS}),
    'toigo_male_suit_tie_and_jacket': dict(mhclo='toigo_male_suit_tie_and_jacket/toigo_male_suit_tie_and_jacket.mhclo', rule='suit_tie',
                                           parts={0: CLOTH, 1: SHIRT, 2: dict(detail=.35, lowfreq=.4, lf_radius=6, maxr=1.3), 3: dict(detail=.7, lowfreq=.3, lf_radius=12, maxr=1.5)}),
    'male_worksuit01': dict(mhclo='male_worksuit01/male_worksuit01.mhclo', rule='worksuit', parts={0: dict(detail=.6, lowfreq=.6, lf_radius=24, maxr=1.4), 1: TEE}),
    'toigo_fisherman_sweater': dict(mhclo='toigo_fisherman_sweater/toigo_fisherman_sweater.mhclo', rule='whole', parts={0: KNIT}),
    'female_casualsuit01': dict(mhclo='female_casualsuit01/female_casualsuit01.mhclo', rule='june', parts={0: TEE, 1: JEANS}),
    'female_elegantsuit01': dict(mhclo='female_elegantsuit01/female_elegantsuit01.mhclo', rule='zsplit_island', parts={0: dict(detail=.7, lowfreq=.2, lf_radius=6, maxr=1.5), 1: CLOTH}),
    'toigo_female_suit': dict(mhclo='toigo_female_suit/toigo_female_suit.mhclo', rule='white_shirt', parts={0: CLOTH, 1: SHIRT}),
    'toigo_shift_dress': dict(mhclo='toigo_shift_dress/toigo_shift_dress.mhclo', rule='whole', parts={0: CLOTH}),
    'toigo_halter_dress_knee_length': dict(mhclo='toigo_halter_dress_knee_length/toigo_halter_dress_knee_length.mhclo', rule='whole', parts={0: dict(detail=.7, lowfreq=.5, lf_radius=8, maxr=1.5)}),
}
GARMENTS['toigo_camisole_dress_with_full_skirt'] = dict(mhclo='toigo_camisole_dress_with_full_skirt/toigo_camisole_dress_with_full_skirt.mhclo', rule='whole', parts={0: dict(detail=.10, lowfreq=.0, lf_radius=8, maxr=1.08)})
# brief-only variants (never in LOOKS, so the G guests don't draw them): the suit with its sleeves labelled as shirt
GARMENTS['clerk_waistcoat'] = dict(GARMENTS['toigo_male_suit_tie_and_jacket'], rule='waistcoat')
HAT_BASE = {'toigo_maga_hat': 'trucker_cap'}          # texture base name (genshared paints the slogan out of the cap)
def hat_base(mhclo): a = mhclo.split('/')[0]; return f'gen_hat_{HAT_BASE.get(a, a)}'


# looks: garments [(role, asset, {label: colour role | None (=delete faces) | 'tie'(char_atlas swatch) | ('same', label)})]
LOOKS = {
    'm': [
        dict(id='shirt_jeans', g=[('outfit', 'male_casualsuit01', {0: 'top', 1: 'bottom'})], ages=(20, 72), w=1.2),
        dict(id='longsleeve_jeans', g=[('outfit', 'male_casualsuit02', {0: 'top', 1: 'bottom'})], ages=(20, 48), w=.8),
        dict(id='plaid_jeans', g=[('outfit', 'male_casualsuit03', {0: 'top', 1: 'bottom'})], ages=(20, 72), w=1.0, maxweight=.55),   # clips on heavier bodies (G04/G10 rejects at .56-.68)
        dict(id='jacket_jeans', g=[('outfit', 'male_casualsuit05', {0: 'jacket', 1: 'shirt', 2: 'bottom'})], ages=(24, 72), w=1.0),
        dict(id='tee_jeans', g=[('outfit', 'male_casualsuit06', {0: 'top', 1: 'bottom'})], ages=(20, 50), w=.9),
        dict(id='suit_tie', g=[('outfit', 'toigo_male_suit_tie_and_jacket', {0: 'suit', 1: 'shirt', 2: 'tie', 3: ('same', 0)})], ages=(28, 72), w=1.0),
        dict(id='overalls', g=[('outfit', 'male_worksuit01', {0: 'overall', 1: 'top'})], ages=(28, 72), w=.7),
        dict(id='sweater_jeans', g=[('outfit', 'male_casualsuit06', {0: None, 1: 'bottom'}), ('jacket', 'toigo_fisherman_sweater', {0: 'sweater'})], ages=(20, 72), w=.8),
    ],
    'f': [
        dict(id='tee_jeans', g=[('outfit', 'female_casualsuit01', {0: 'top_f', 1: 'bottom'})], ages=(20, 50), w=1.0),
        dict(id='blouse_skirt', g=[('outfit', 'female_elegantsuit01', {0: 'top_f', 1: 'skirt'})], ages=(24, 72), w=1.0),
        dict(id='skirt_suit', g=[('outfit', 'toigo_female_suit', {0: 'suit', 1: 'shirt'})], ages=(28, 72), w=.8),
        dict(id='shift_dress', g=[('outfit', 'toigo_shift_dress', {0: 'dress'})], ages=(20, 72), w=1.0),
        dict(id='halter_dress', g=[('outfit', 'toigo_halter_dress_knee_length', {0: 'dress'})], ages=(20, 45), w=.7),
        dict(id='sweater_jeans', g=[('outfit', 'female_casualsuit01', {0: None, 1: 'bottom'}), ('jacket', 'toigo_fisherman_sweater', {0: 'sweater'})], ages=(20, 72), w=1.0),
    ]}
DRESSY = {'blouse_skirt', 'skirt_suit', 'shift_dress', 'halter_dress'}

SHOES = {   # (mhclo, kind, sock-kill UV rect or None, roughness)
    'm': [('shoes01/shoes01.mhclo', 'leather', (.83, .74, 1, 1), .55), ('shoes04/shoes04.mhclo', 'leather', (.83, .74, 1, 1), .45),
          ('toigo_ankle_boots_male/toigo_ankle_boots_male.mhclo', 'leather', None, .55), ('shoes02/shoes02.mhclo', 'sneaker', (.83, 0, 1, .2), .7)],
    'f': [('shoes05/shoes05.mhclo', 'sneaker', (.75, 0, 1, .17), .7), ('toigo_ballet_flats/toigo_ballet_flats.mhclo', 'flat', None, .45),
          ('toigo_ankle_boots_female/toigo_ankle_boots_female.mhclo', 'leather', None, .55), ('shoes02/shoes02.mhclo', 'sneaker', (.83, 0, 1, .2), .7)]}
HATS = {'m': ['fedora01/fedora01.mhclo', 'fedora_cocked/fedora_cocked.mhclo', 'jujube_newsboy_cap/jujube_newsboy_cap.mhclo'],
        'f': ['aethelraed_unraed_cloche_hat/aethelraed_unraed_cloche_hat.mhclo']}
GLASSES = [('spamrakuen_sagerfrogs_glasses_02/spamrakuen_sagerfrogs_glasses_02.mhclo', 'glasses_wire', 'frame_wire'),
           ('toigo_round_glasses_leopard/toigo_round_glasses_leopard.mhclo', 'glasses_tort', 'frame_tort'),
           ('frankyaye_glasses_library_male/frankyaye_glasses_library_male.mhclo', 'glasses', 'frame_dark')]

# hair: (asset, params). long = may touch the shoulders (pushed out of the clothes); hat_ok = can go under a hat
HAIR = {
    'm': [('culturalibre_hair_02', dict(gain=.85, detail=.7), dict(hat_ok=True)),
          ('short02', dict(gain=.9, detail=.7), dict(hat_ok=True)),
          ('short04', dict(gain=.9, detail=.7, scalp_reach=.045), dict(hat_ok=True)),
          ('short01', dict(gain=.9, detail=.7), dict(hat_ok=True)),
          ('culturalibre_hair_05', dict(gain=.85, detail=.7), dict(hat_ok=True)),
          ('afro01', dict(gain=.8, detail=.5, scale=.96), dict(hat_ok=False, only=('african', 'mixed'))),
          ],
    'f': [('long01', dict(gain=.75, detail=.7), dict(long=True, hat_ok=True, maxage=55)),
          ('bob01', dict(gain=.8, detail=.7), dict(hat_ok=True)),
          ('culturalibre_hair_01', dict(gain=.8, detail=.7), dict(long=True, hat_ok=True, maxage=60)),
          ('ponytail01', dict(gain=.8, detail=.7), dict(hat_ok=False, maxage=50)),
          ('toigo_curled_under_bob', dict(gain=.8, detail=.7), dict(hat_ok=True)),
          ('toigo_inverted_bob', dict(gain=.8, detail=.7), dict(hat_ok=True)),
          ('rehmanpolanski_hair_bun_brown', dict(gain=.9, detail=.6), dict(hat_ok=False, minage=40)),
          ('afro01', dict(gain=.8, detail=.5, scale=1.1), dict(hat_ok=False, only=('african', 'mixed'), maxage=60)),
          ('short02', dict(gain=.9, detail=.7), dict(hat_ok=True, minage=50)),
          ]}
BROWS = {'m': ['eyebrow001', 'eyebrow012', 'eyebrow003'], 'f': ['eyebrow009', 'eyebrow010', 'eyebrow011', 'eyebrow002']}
LASHES = {'m': 'eyelashes01', 'f': 'eyelashes02'}
IRIS = {'brown_dark': '3A2416', 'brown': '5A3A22', 'hazel': '6B5A2E', 'blue_grey': '5D7385', 'green': '5E6B45'}

# skin source per sex / age band / light|dark family (tint carries the actual tone; the source carries age detail)
SKINS = {
    ('m', 'young', 'light'): 'toigo_light_skin_male_bronze', ('m', 'young', 'dark'): 'young_african_male',
    ('m', 'mid', 'light'): 'middleage_caucasian_male', ('m', 'mid', 'dark'): 'middleage_african_male',
    ('m', 'old', 'light'): 'old_caucasian_male', ('m', 'old', 'dark'): 'old_african_male',
    ('f', 'young', 'light'): 'toigo_light_skin_female_bronze', ('f', 'young', 'dark'): 'young_african_female',
    ('f', 'mid', 'light'): 'middleage_caucasian_female', ('f', 'mid', 'dark'): 'middleage_african_female',
    ('f', 'old', 'light'): 'old_caucasian_female', ('f', 'old', 'dark'): 'old_african_female'}
# ethnicity groups: MPFB race macros + skin tones (face mean, sRGB) + family
GROUPS = {
    'caucasian': dict(race=lambda r: dict(caucasian=r.uniform(.8, 1.0), african=r.uniform(0, .08), asian=r.uniform(0, .1)),
                      tones=['D49A78', 'D29C78', 'CF9470', 'C98B62', 'C48562'], fam='light',
                      hair=['3A2722', '472E2A', '56413A', '6E4A35', '7A4A2E', '814324', '9C7A50', 'B8975F'],
                      iris=['brown', 'hazel', 'blue_grey', 'green', 'brown_dark']),
    'asian': dict(race=lambda r: dict(asian=r.uniform(.75, .95), caucasian=r.uniform(.05, .25), african=r.uniform(0, .05)),
                  tones=['D9A47C', 'CF9A70', 'C58C62', 'BC8458'], fam='light',
                  hair=['1E1716', '241C1C', '2C2324', '3A2722'], iris=['brown_dark', 'brown_dark', 'brown']),
    'mixed': dict(race=lambda r: dict(caucasian=r.uniform(.4, .65), african=r.uniform(.1, .35), asian=r.uniform(.05, .3)),
                  tones=['B97C55', 'AD6D48', 'A36A48', '9C6442'], fam='light',
                  hair=['1E1716', '2C2324', '3A2722', '472E2A', '56413A'], iris=['brown_dark', 'brown', 'hazel']),
    'african': dict(race=lambda r: dict(african=r.uniform(.8, .98), caucasian=r.uniform(.02, .2), asian=0.0),
                    tones=['8C553D', '7E4A34', '6E3F2C', '613726'], fam='dark',
                    hair=['1E1716', '241C1C', '2C2324'], iris=['brown_dark', 'brown_dark', 'brown']),
}
GREYS = ['6E6862', '857D76', '9A938C', 'B1ABA4', 'C9C4BE']
BAGS = [  # Phase 1 guest bag (prop in phase1/characters/<src>/<src>.blend) + recolour choices for its tinted library slot
    dict(src='Ben', lib='plastic_char', cols=['D9A12B', '2F7F86', 'A4473E', 'D8CDB4', '2E3034', '5E6340']),
    dict(src='June', lib='fabric_cotton', cols=['E3B47B', 'D8CDB4', '9DAA8A', 'BA8577', 'B09A5E']),
    dict(src='Maya', lib='fabric_twill', cols=['3F5A4A', '2F3B52', '8A3624', 'B88A30', '2E3034']),
    dict(src='Ria', lib='leather', cols=['8A5A3C', '5A3A2C', '6B4A2E', '3A2E2A', '904D30']),
    dict(src='Sam', lib='leather', cols=['904D30', '8A5A3C', '5A3A2C', '3A2E2A', '2F3B52']),
    dict(src='Cal', lib='fabric_twill', cols=['2E3034', '3F5A4A', '5E4462', '2F3B52']),
]
IDLE_FEET = {'m': {'l': (.04, .12), 'r': (-.11, -.12)}, 'f': {'l': (.05, .11), 'r': (-.09, -.11)}}
BAG_OFF = {'Ben': (0.0, -.165, -.535), 'June': (0.0, -.205, -.49), 'Maya': (0.0, -.175, -.49), 'Ria': (0.0, -.16, -.47),
           'Cal': (0.0, -.165, -.53), 'Sam': (0.0, -.20, -.52)}

# ---------------------------------------------------------------- face variation (signed: + -> '-incr' etc.)
FACE_SIGNED = [  # (incr, decr, max magnitude)
    ('nose-scale-horiz-incr', 'nose-scale-horiz-decr', .4), ('nose-scale-vert-incr', 'nose-scale-vert-decr', .35),
    ('nose-point-width-incr', 'nose-point-width-decr', .35), ('nose-volume-incr', 'nose-volume-decr', .3),
    ('nose-hump-incr', 'nose-hump-decr', .35), ('nose-flaring-incr', 'nose-flaring-decr', .3), ('nose-point-up', 'nose-point-down', .3),
    ('mouth-scale-horiz-incr', 'mouth-scale-horiz-decr', .3), ('mouth-lowerlip-volume-incr', 'mouth-lowerlip-volume-decr', .4),
    ('mouth-upperlip-volume-incr', 'mouth-upperlip-volume-decr', .35), ('chin-prominent-incr', 'chin-prominent-decr', .35),
    ('chin-width-incr', 'chin-width-decr', .35), ('chin-height-incr', 'chin-height-decr', .3),
    ('cheek-bones', None, .45), ('cheek-volume', None, .4), ('eyebrows-trans-up', 'eyebrows-trans-down', .3),
    ('forehead-scale-vert-incr', 'forehead-scale-vert-decr', .3), ('ear-flap', None, .3), ('ear-scale', None, .25),
    ('eye-height2', None, .3), ('eye-corner', None, .25), ('neck-scale-horiz-incr', 'neck-scale-horiz-decr', .2),
]
LR = {'cheek-bones': 'l-cheek-bones-{}', 'cheek-volume': 'l-cheek-volume-{}', 'ear-flap': 'l-ear-flap-{}', 'ear-scale': 'l-ear-scale-{}',
      'eye-height2': 'l-eye-height2-{}', 'eye-corner': None}
HEAD_SHAPES = ['head-oval', 'head-round', 'head-square', 'head-rectangular', 'head-diamond', 'head-invertedtriangular']


def face_targets(r, sex, age, weight, group):
    t = dict(HEAD_BASE)
    eye = r.uniform(.15, .3); t['l-eye-scale-incr'] = t['r-eye-scale-incr'] = round(eye, 3)
    t['mouth-angles-up'] = round(r.uniform(.55, 1.0), 3)
    t[r.choice(HEAD_SHAPES)] = round(r.uniform(.2, .5), 3)
    picks = r.sample(FACE_SIGNED, 9)
    for inc, dec, mx in picks:
        v = r.uniform(-mx, mx)
        if abs(v) < .06: continue
        if inc in LR:
            if inc == 'eye-corner':
                k = 'up' if v > 0 else 'down'
                for s in 'lr': t[f'{s}-eye-corner1-{k}'] = round(abs(v), 3)
                continue
            k = 'incr' if v > 0 else 'decr'
            for s in 'lr': t[LR[inc].format(k).replace('l-', f'{s}-', 1)] = round(abs(v), 3)
        else:
            t[inc if v > 0 else dec] = round(abs(v), 3)
    if group in ('african', 'mixed') and r.random() < .7:
        t['nose-scale-horiz-incr'] = round(max(t.get('nose-scale-horiz-incr', 0), r.uniform(.15, .35)), 3); t.pop('nose-scale-horiz-decr', None)
        t['mouth-lowerlip-volume-incr'] = round(max(t.get('mouth-lowerlip-volume-incr', 0), r.uniform(.2, .45)), 3); t.pop('mouth-lowerlip-volume-decr', None)
    if group == 'asian' and r.random() < .7:
        for s in 'lr': t[f'{s}-eye-epicanthus-in'] = round(r.uniform(.15, .4), 3)
    if age >= 45:
        k = (age - 45) / 27
        t['head-age-incr'] = round(.2 + .5 * k, 3)
        for s in 'lr': t[f'{s}-eye-bag-incr'] = round(.2 + .4 * k, 3)
        t['mouth-laugh-lines-out'] = round(.2 + .4 * k, 3)
    if weight > .7:
        t['head-fat-incr'] = round((weight - .7) * 2, 3); t['neck-double-incr'] = round((weight - .7) * 1.5, 3)
        for s in 'lr': t[f'{s}-cheek-volume-incr'] = max(t.get(f'{s}-cheek-volume-incr', 0), round((weight - .7) * 1.8, 3)); t.pop(f'{s}-cheek-volume-decr', None)
    return t


def face_ok(t):
    """Reject uncanny extremes: too many strong offsets at once, or strong opposite pulls on the same feature."""
    strong = [k for k, v in t.items() if v > .33 and k not in HEAD_BASE and not k.startswith(('l-eye-scale', 'r-eye-scale', 'mouth-angles', 'head-'))]
    big = sum(v for k, v in t.items() if k not in HEAD_BASE and not k.startswith(('mouth-angles', 'head-shape')))
    return len(strong) <= 3 and big < 6.5


def wchoice(r, items, weights):
    s = sum(weights); x = r.uniform(0, s)
    for it, w in zip(items, weights):
        x -= w
        if x <= 0: return it
    return items[-1]


LIGHT = {'cream', 'white', 'sand', 'sky'}


def pick_colours(r, roles):
    """roles: list of (key, colour role, large?) -> {key: palette name}. At most one saturated large garment, no repeats
    among large garments, shirt never the same as the jacket/suit, and a saturated top goes with neutral bottoms."""
    for _ in range(200):
        out = {k: r.choice(ROLE_COLOURS[role]) for k, role, large in roles}
        large = [out[k] for k, role, lg in roles if lg]
        if sum(PAL[c][1] == 'sat' for c in large) > 1: continue
        if len(set(large)) < len(large): continue
        if sum(PAL[c][1] == 'mid' for c in large) > 1 and r.random() < .7: continue
        if sum(c in LIGHT for c in large) > 1: continue                      # two pale large garments read washed out
        return out
    return out


def sample_guest(seed, idx, sex, age, group, want=()):
    """One guest spec. Deterministic: sub-seed = seed * 1000 + idx (+ 100000 * attempt, set by caller)."""
    r = random.Random(seed)
    G = GROUPS[group]
    band = 'young' if age < 36 else 'mid' if age < 55 else 'old'
    weight = min(.9, max(.3, r.gauss(.5 + (age - 20) / 52 * .2, .13)))
    ph = dict(gender=1.0 if sex == 'm' else 0.0, age=age_macro(age), muscle=round(r.uniform(.38, .6), 3), weight=round(weight, 3),
              height=round(min(.75, max(.25, r.gauss(.52, .1))), 3), proportions=round(r.uniform(.4, .7), 3),
              race={k: round(v, 3) for k, v in G['race'](r).items()})
    s = sum(ph['race'].values()); ph['race'] = {k: round(v / s, 3) for k, v in ph['race'].items()}
    if sex == 'f': ph['cupsize'] = round(r.uniform(.4, .65), 3)
    for _ in range(50):
        targets = face_targets(r, sex, age, weight, group)
        if face_ok(targets): break
    tone = r.choice(G['tones'])
    # skin source + beard
    skin_src = SKINS[(sex, band, G['fam'])]
    # hair colour
    if age >= 58 or (age >= 48 and r.random() < .5):
        hair_hex = r.choice(GREYS[1:] if age >= 60 else GREYS[:3]); grey = True
    else:
        hair_hex = r.choice(G['hair']); grey = False
    brow_hex = hair_hex if not grey else r.choice(['4A3A33', '5A4E46', '6E6862'])
    if group == 'caucasian' and not grey and hair_hex in ('814324', '9C7A50', 'B8975F'): brow_hex = {'814324': '6E3A22', '9C7A50': '6E5236', 'B8975F': '8A6E48'}[hair_hex]
    beard = None
    if sex == 'm':
        x = r.random()
        if not grey and x < .3: beard = 'beard'
        elif x < .55: beard = 'stubble'
    # hair style
    hat = None; hair = None; recede = 0.0
    if sex == 'm' and age >= 50 and r.random() < .3: hair = None                      # bald
    else:
        pool = [h for h in HAIR[sex] if (not h[2].get('only') or group in h[2]['only']) and age <= h[2].get('maxage', 99) and age >= h[2].get('minage', 0)]
        hair = r.choice(pool)
        if sex == 'm' and age >= 40 and hair[0] in ('short02', 'short04', 'short01') and r.random() < .55: recede = round(r.uniform(.4, 1.0), 2)
    # look
    looks = [l for l in LOOKS[sex] if l['ages'][0] <= age <= l['ages'][1] and weight <= l.get('maxweight', 1)]
    look = wchoice(r, looks, [l['w'] for l in looks])
    roles = []
    for role, asset, parts in look['g']:
        for lab, cr in parts.items():
            if isinstance(cr, str) and cr != 'tie': roles.append((f'{asset}:{lab}', cr, cr not in ('shirt',)))
    cols = pick_colours(r, roles)
    garments = []
    for role, asset, parts in look['g']:
        pm = {}
        for lab, cr in parts.items():
            if cr is None: pm[lab] = None
            elif cr == 'tie': pm[lab] = dict(swatch=r.choice(TIE_SWATCHES))
            elif isinstance(cr, tuple): pm[lab] = dict(same=cr[1])
            else: pm[lab] = dict(colour=PAL[cols[f'{asset}:{lab}']][0], name=cols[f'{asset}:{lab}'])
        garments.append(dict(role=role, asset=asset, parts=pm))
    shoes_pool = SHOES[sex] if look['id'] not in DRESSY else [s for s in SHOES[sex] if s[1] != 'sneaker']
    shoe = r.choice(shoes_pool)
    shoe_hex = r.choice(SHOE_COLOURS[shoe[1]])
    glasses = r.choice(GLASSES) if (r.random() < (.2 + .25 * (age > 45)) or 'glasses' in want) else None
    hat_ok = (hair is None or hair[2].get('hat_ok')) and look['id'] not in ('overalls',)
    if hat_ok and (r.random() < .17 or 'hat' in want):
        hat = dict(mhclo=r.choice(HATS[sex]), colour=r.choice(HAT_COLOURS))
    if look['id'] == 'overalls' and r.random() < .5 and (hair is None or hair[2].get('hat_ok')):
        hat = dict(mhclo='jujube_newsboy_cap/jujube_newsboy_cap.mhclo', colour=r.choice(HAT_COLOURS))
    # The cloche fits too low (brim over the eyes, hair flaps at the sides): drawn so other guests' rolls don't
    # change, then dropped until it has a better fit.
    if hat and 'cloche' in hat['mhclo']: hat = None
    if hat and glasses and 'cloche' in hat['mhclo']: glasses = None                 # the cloche brim sits on the frames
    bag = r.choice(BAGS); top = [g['parts'] for g in garments]
    bag_hex = r.choice(bag['cols'])
    earrings = None
    if sex == 'f' and r.random() < .45: earrings = dict(hex='D4A64A', r=r.choice([.0045, .0055, .0065]), t=r.choice([.0013, .0015]), style=r.choice(['hoop', 'drop']))
    iris = r.choice(G['iris'])
    return dict(sex=sex, age=age, group=group, band=band, phenotype=ph, targets=targets, skin_src=skin_src, skin_tone=tone, beard=beard,
                iris=iris, brow=r.choice(BROWS[sex]), lash=LASHES[sex], hair=(hair[0] if hair else None), hair_params=(hair[1] if hair else None),
                hair_long=bool(hair and hair[2].get('long')), hair_hex=hair_hex, brow_hex=brow_hex, recede=recede, look=look['id'],
                garments=garments, shoes=dict(mhclo=shoe[0], kind=shoe[1], kill=shoe[2], rough=shoe[3], colour=shoe_hex),
                glasses=(dict(mhclo=glasses[0], recolour=glasses[1], swatch=glasses[2]) if glasses else None), hat=hat,
                bag=dict(src=bag['src'], lib=bag['lib'], hex=bag_hex), earrings=earrings)


def plan(seed, count):
    """Balanced plan: alternating sexes, ages stratified over 20-72 (young/mid/old thirds), ethnicity groups cycled."""
    r = random.Random(seed)
    sexes = (['m', 'f'] * count)[:count]; r.shuffle(sexes)
    bands = [(20, 35), (36, 54), (55, 72)]
    ages = [r.randint(*bands[i % 3]) for i in range(count)]; r.shuffle(ages)
    groups = (['caucasian', 'african', 'asian', 'mixed'] * count)[:count]; r.shuffle(groups)
    return [(f'G{i + 1:02d}', sexes[i], ages[i], groups[i], seed * 1000 + i + 1) for i in range(count)]
