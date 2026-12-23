"""Fixed briefs for the generator (`generate.py --briefs [--only Opal,Gus]`): people the game already names.
A brief pins the listed attributes; the seed fills everything else through gen_pools.sample_guest, so textures, slots, checks
and output layout are the ones of the G guests. Pure Python, no bpy.
Keys: sex age group want | phenotype / targets (merged over the sampled ones; target None = drop) | any other key of a sampled
spec (hair_hex, skin_tone, beard, ...) replaces it. garments = [(role, asset, {label: 'HEX' | None (delete) |
('swatch', char_atlas swatch) | ('same', label)})]. role_kind 'clerk': no bag, clips from anim_clerk.py, no A_Hurry."""
import copy
import gen_pools as P

BASE_SEED = 660900
HAIR = {k: v for sex in 'mf' for k, *v in P.HAIR[sex]}
SHOE = {s[0].split('/')[0]: s for sex in 'mf' for s in P.SHOES[sex]}
GLASS = {g[1]: g for g in P.GLASSES}
BAG = {b['src']: b for b in P.BAGS}
FRIENDLY = {'mouth-angles-up': 1.0, 'eyebrows-angle-down': .5, 'eyebrows-trans-down': None}

HAIR['short03'] = (dict(gain=.9, detail=.7), {})
HAIR['cortu_shaggy_green_hair'] = (dict(gain=.85, detail=.7), dict(long=True))


def smile(k=.6, brows=.5, squint=.25, part=0.0, inner=0.0, wide=.4, **more):
    """a friendly face: cheeks pulled up into the smile, brows lifted, eyes slightly narrowed by it"""
    d = {'mouth-corner-puller': k, 'mouth-angles-up': .5, 'eyebrows-angle-down': None, 'eyebrows-trans-down': None, 'mouth-part-later': part or None}
    for s in ('left', 'right'): d.update({f'eyebrows-{s}-up': brows, f'eye-{s}-slit': squint or None, f'eye-{s}-opened-up': wide or None, f'eyebrows-{s}-inner-up': inner or None})
    return dict(d, **more)


BRIEFS = {
    'Opal': dict(who='Opal Finch, birdwatcher', sex='f', age=62, group='caucasian', phenotype=dict(weight=.52, height=.47),
                 targets=FRIENDLY, skin_tone='D9A27E', hair='toigo_curled_under_bob', hair_hex='B9B4A8', brow_hex='857D76', brow='eyebrow010', look='field_jacket',
                 garments=[('outfit', 'male_casualsuit05', {0: '6F7F3F', 1: ('swatch', 'cream'), 2: '9A8A62'})],
                 shoes=('toigo_ankle_boots_female', '5A3D2B'), glasses='glasses_wire', hat=('fedora01/fedora01.mhclo', 'D8C79A'), hat_brim=1.22, hat_lift=-.010, hat_hair_gap=.013,
                 bag=('Cal', '3F5A4A'), earrings=None),
    'Gus': dict(who='Gus Novak, touring accordionist', sex='m', age=50, group='caucasian', phenotype=dict(weight=.6, height=.5),
                targets=FRIENDLY, skin_tone='C98F6B', hair='short01', hair_hex='2B2422', brow_hex='2B2422', recede=0.0, beard='beard',
                look='blazer', garments=[('outfit', 'toigo_male_suit_tie_and_jacket', {0: '8E2F3C', 1: ('swatch', 'cream'), 2: ('swatch', 'tie_mustard'), 3: '36373C'})],
                shoes=('shoes04', '2A2624'), glasses=None, hat=('jujube_newsboy_cap/jujube_newsboy_cap.mhclo', '3A3F45'), hat_lift=-.014, hat_hair_gap=.001, bag=('Ben', '2E3034'), bag_off=(0.0, -.185, -.535)),
    'Lena': dict(who='Lena Marsh, antique picker', sex='f', age=42, group='mixed', phenotype=dict(weight=.48, height=.55),
                 targets=FRIENDLY, skin_tone='9C6244', undershirt=True, slim_neck='jacket', tuck=[('body', 'outfit'), ('body', 'jacket'), ('outfit', 'jacket')], hair='long01', hair_hex='6B3F2A', brow_hex='4A2C20', look='blouse_jeans',
                 garments=[('outfit', 'female_casualsuit01', {0: ('swatch', 'tee_cream'), 1: '3E5270'}), ('jacket', 'female_elegantsuit01', {0: '7A5C8E', 1: None})],
                 shoes=('toigo_ankle_boots_female', '6A4630'), glasses=None, hat=None, bag=('Sam', '8A5A3C'),
                 earrings=dict(hex='D4A64A', r=.0065, t=.0015, style='hoop')),
    'Dale': dict(who='Dale Pruitt, long-haul trucker', sex='m', age=55, group='caucasian', phenotype=dict(weight=.86, height=.6, muscle=.5),
                 targets=FRIENDLY, skin_tone='C98F6B', hair='short01', hair_hex='6B5A4B', brow_hex='5A4A3C', recede=0.0, beard='beardbrown',
                 look='shirt_jeans', garments=[('outfit', 'male_casualsuit01', {0: '8A3B2A', 1: '3E5270'})],
                 shoes=('shoes01', '5A3D2B'), glasses=None, hat_lift=.012, hat=('toigo_maga_hat/toigo_maga_hat.mhclo', '2F5D8A'), bag=('Sam', '3A2E2A')),
    'Vern': dict(who='Vern Whitlow, ghost enthusiast', sex='m', age=35, group='caucasian', phenotype=dict(weight=.3, height=.58, muscle=.36),
                 targets=FRIENDLY, skin_tone='CE9C76', slim_neck='outfit', tuck=[('body', 'outfit')], hair='culturalibre_hair_02', hair_hex='3A3330', brow_hex='3A3330', beard=None, look='striped_shirt',
                 garments=[('outfit', 'male_casualsuit03', {0: '4A4470', 1: '36373C'})],
                 shoes=('shoes02', 'E4E0D6'), glasses='glasses', hat=None, bag=('Cal', '2E3034')),
    'DotK': dict(who='Dot Kowalski, retired bookkeeper', sex='f', age=74, group='caucasian', phenotype=dict(weight=.52, height=.24),
                 targets=FRIENDLY, skin_tone='D9A583', hair='rehmanpolanski_hair_bun_brown', hair_hex='C9C4BC', brow_hex='8A837B', look='skirt_suit',
                 garments=[('outfit', 'toigo_female_suit', {0: 'A8577E', 1: 'E6DAC0'})],
                 shoes=('toigo_ballet_flats', '2A2624'), glasses='glasses_tort', hat=None, bag=('Ria', '5A3A2C'),
                 earrings=dict(hex='D4A64A', r=.0045, t=.0013, style='drop')),
    'Clerk': dict(who='front desk clerk', role_kind='clerk', sex='m', age=30, group='caucasian', phenotype=dict(weight=.46, height=.52),
                  targets=FRIENDLY, skin_tone='D9A37C', brow='eyebrow001', hair='short04', hair_hex='5A3B2A', brow_hex='4A3024', recede=0.0, beard=None, look='waistcoat',
                  garments=[('outfit', 'clerk_waistcoat', {0: '8E2F3A', 1: 'F4E9D2', 2: ('swatch', 'canvas_navy'), 3: '2B2F3A'})],
                  shoes=('shoes04', '2A2624'), glasses=None, hat=None),
    # the seven VIPs: generated base, then their own hand-modelled pieces (vipkit.py)
    'Rusty': dict(who='Rusty Dial, regional radio DJ', vip=True, sex='m', age=57, group='caucasian', phenotype=dict(weight=.84, height=.5, muscle=.45),
                  targets=smile(1.0, .6, 0, wide=.6), skin_tone='C98A62', hair='culturalibre_hair_05', hair_hex='8A4A22', brow_hex='6E3A1E', brow='eyebrow010', recede=0.0, beard=None, look='jacket_jeans',
                  garments=[('outfit', 'male_casualsuit05', {0: 'C8552B', 1: 'F0E4C8', 2: '3E5270'})],
                  shoes=('shoes02', 'E4E0D6'), glasses=None, hat=None, bag=('Ben', '2E3034')),
    'Marge': dict(who='Marge Pettibone, county fair pie champion', vip=True, sex='f', age=67, group='caucasian', phenotype=dict(weight=.74, height=.4),
                  targets=smile(.7, .5, .05, inner=.7), skin_tone='D69C7A', hair='short02', hair_hex='D8D2C8', brow_hex='7E7670', brow='eyebrow002', look='blouse_skirt',
                  garments=[('outfit', 'female_elegantsuit01', {0: '6F9CC4', 1: '3C4A66'})],
                  shoes=('toigo_ballet_flats', '6A4630'), glasses='glasses_tort', hat=None, bag=('Ria', '8A5A3C'), earrings=None),
    'Buck': dict(who='Buck the Jackalope, minor league mascot', vip=True, sex='m', age=30, group='caucasian', phenotype=dict(weight=.6, height=.5, muscle=.5),
                 targets=FRIENDLY, skin_tone='C98F6B', hair='short01', hair_hex='6B5A4B', brow_hex='5A4A3C', recede=0.0, beard=None, look='tee_jeans',
                 garments=[('outfit', 'male_casualsuit06', {0: 'A9794A', 1: '3E5270'})],
                 shoes=('shoes02', 'E4E0D6'), glasses=None, hat=None, bag=('Maya', '2F3B52')),
    'Saint': dict(who='The Gravel Saints (their singer), on a comeback tour', vip=True, sex='m', age=52, group='caucasian', phenotype=dict(weight=.36, height=.62, muscle=.45),
                  targets=smile(.7, .3, 0), skin_tone='A87350', hair='culturalibre_hair_01', hair_hex='5E5249', brow_hex='33261F', recede=0.0, beard='stubble', look='jacket_jeans',
                  garments=[('outfit', 'male_casualsuit05', {0: '6E4A30', 1: '8E8578', 2: '26262A'})],
                  shoes=('toigo_ankle_boots_male', '2A2624'), glasses=None, hat=None, bag=('Ben', '2E3034')),
    'Pip': dict(who='Pip Larkin, travel vlogger', vip=True, sex='f', age=24, group='mixed', phenotype=dict(weight=.42, height=.62),
                targets=smile(.9, .9, .05, part=.5), skin_tone='A66B47', hair='toigo_curled_under_bob', hair_hex='33262B', brow_hex='2C2022', brow='eyebrow010', look='sweater_jeans',
                garments=[('outfit', 'female_casualsuit01', {0: None, 1: '3E5270'}), ('jacket', 'toigo_fisherman_sweater', {0: 'E0B13A'})],
                shoes=('shoes05', 'E4E0D6'), glasses=None, hat=None, bag=('Cal', '2F3B52'), earrings=None),
    'Ghost': dict(who="Ghost O'Clock (its host), ghost-hunting TV", vip=True, sex='m', age=38, group='caucasian', phenotype=dict(weight=.45, height=.58, muscle=.45),
                  targets=smile(.8, .8, 0, wide=.7, inner=.4), skin_tone='C08C68', hair='short04', hair_hex='1F2226', brow_hex='1F2226', recede=0.0, beard='beard', look='jacket_jeans',
                  garments=[('outfit', 'male_casualsuit05', {0: '3C4A57', 1: '2A2A2C', 2: '26282C'})],
                  shoes=('shoes01', '2A2624'), glasses=None, hat=None, bag=('Ben', '2E3034')),
    'Lorenzo': dict(who='Lorenzo Dashwell, film star in hiding', vip=True, sex='m', age=44, group='caucasian', phenotype=dict(weight=.4, height=.62, muscle=.6),
                    targets=dict(smile(.45, .4, .2), **{'chin-prominent-incr': .35, 'l-cheek-bones-incr': .5, 'r-cheek-bones-incr': .5}), skin_tone='B07A50', hair='culturalibre_hair_02', hair_hex='3B2A20', brow_hex='2E211A', recede=0.0, beard=None, look='suit_tie',
                    garments=[('outfit', 'toigo_male_suit_tie_and_jacket', {0: '1F2A44', 1: 'F0ECE2', 2: ('swatch', 'canvas_navy'), 3: '1F2A44'})],
                    shoes=('shoes04', '3A302C'), glasses=None, hat=None, bag=('Maya', '5A4032')),
    # staff: the handyman (wrench in hand) and the stock runner (empty hands; the game holds the box in front)
    'Handy': dict(who='the handyman', vip=True, crew='handy', sex='m', age=54, group='caucasian', phenotype=dict(weight=.7, height=.5, muscle=.55),
                  targets=FRIENDLY, skin_tone='B9784F', hair='short04', hair_hex='6E5A4A', brow_hex='5A4A3C', brow='eyebrow010', recede=0.0, beard='stubble', look='overalls',
                  garments=[('outfit', 'male_worksuit01', {0: '35507A', 1: 'D9772B'})],
                  shoes=('toigo_ankle_boots_male', '4A3528'), glasses=None, hat=('toigo_maga_hat/toigo_maga_hat.mhclo', 'B23A26'), bag=('Ben', '2E3034')),
    'Runner': dict(who='the stock runner', vip=True, crew='runner', sex='m', age=23, group='african', phenotype=dict(weight=.38, height=.56, muscle=.55),
                   targets=dict(FRIENDLY, **{'eyebrows-angle-down': None, 'eyebrows-angle-up': 1.0}), skin_tone='8A5638', hair='short02', hair_hex='1F1A1C', brow_hex='1F1A1C', brow='eyebrow010', recede=0.0, beard=None, look='tee_jeans',
                   garments=[('outfit', 'male_casualsuit06', {0: '2C4A7A', 1: '4A4F57'})],
                   shoes=('shoes02', 'D23C32'), glasses=None, hat=None),
    # the wedding event's couple, standing in for the cardboard pair
    'Bride': dict(who='the bride', vip=True, sex='f', age=29, group='caucasian', phenotype=dict(weight=.5, height=.5, muscle=.42),
                  targets=smile(.75, .55, .25, part=.25), skin_tone='D9A27E', hair='toigo_curled_under_bob', hair_hex='6B3A22', brow_hex='4E2C1C', look='dress',
                  garments=[('outfit', 'toigo_camisole_dress_with_full_skirt', {0: 'F6F0E6'})],
                  shoes=('toigo_ballet_flats', 'B23A26'), glasses=None, hat=None, bag=('Ben', '2E3034')),
    'Groom': dict(who='the groom', vip=True, sex='m', age=31, group='african', phenotype=dict(weight=.55, height=.6, muscle=.55),
                  targets=smile(.7, .5, .25), skin_tone='7A4A32', hair='short02', hair_hex='1F1A1C', brow_hex='1F1A1C', brow='eyebrow010', recede=0.0, beard=None, look='suit_tie',
                  garments=[('outfit', 'toigo_male_suit_tie_and_jacket', {0: 'EFE4CE', 1: 'F6F1E8', 2: ('swatch', 'tie_burgundy'), 3: '26262C'})],
                  shoes=('shoes04', '2A2624'), glasses=None, hat=None, bag=('Ben', '2E3034')),
}


def plan():
    return [(n, b['sex'], b['age'], b['group'], BASE_SEED + i + 1) for i, (n, b) in enumerate(BRIEFS.items())]


def sample(name, sub):
    b = copy.deepcopy(BRIEFS[name]); i = list(BRIEFS).index(name) + 1
    sp = P.sample_guest(sub, i, b['sex'], min(b['age'], 72), b['group'])          # the pools stop at 72
    sp['phenotype']['age'] = P.age_macro(b['age'])
    sp['phenotype'].update(b.pop('phenotype', {}))
    for k, v in b.pop('targets', {}).items():
        if v is None: sp['targets'].pop(k, None)
        else: sp['targets'][k] = v
    w = sp['phenotype']['weight']; t = sp['targets']                      # weight-driven face targets follow the pinned weight
    for k in ('head-fat-incr', 'neck-double-incr'): t.pop(k, None)
    if w > .7:
        t['head-fat-incr'] = round((w - .7) * 2, 3); t['neck-double-incr'] = round((w - .7) * 1.5, 3)
        for s in 'lr': t.pop(f'{s}-cheek-volume-decr', None); t[f'{s}-cheek-volume-incr'] = round((w - .7) * 1.8, 3)
    sp['hat'] = None
    for k in ('sex', 'age', 'group', 'who', 'role_kind'): sp[k] = b.pop(k, None)
    h = b.pop('hair'); prm, flags = HAIR[h]
    sp.update(hair=h, hair_params=prm, hair_long=bool(flags.get('long')))
    sp['garments'] = [dict(role=r, asset=a, parts={L: None if c is None else dict(colour=c, name='brief') if isinstance(c, str) else {c[0]: c[1]}
                                                   for L, c in parts.items()}) for r, a, parts in b.pop('garments')]
    s, col = b.pop('shoes'); s = SHOE[s]; sp['shoes'] = dict(mhclo=s[0], kind=s[1], kill=s[2], rough=s[3], colour=col)
    g = b.pop('glasses'); sp['glasses'] = dict(mhclo=GLASS[g][0], recolour=g, swatch=GLASS[g][2]) if g else None
    ht = b.pop('hat'); sp['hat'] = dict(mhclo=ht[0], colour=ht[1]) if ht else None
    bg = b.pop('bag', None); sp['bag'] = dict(src=bg[0], lib=BAG[bg[0]]['lib'], hex=bg[1]) if bg else None
    sp.update(b)
    return sp
