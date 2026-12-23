"""Phase 2 cast (MPFB 2 + CC0). Ben is the reference build (copied from scripts/mpfb/chars.py), the rest follow the
Phase 1 brief (phase1/CAST.md, scripts/chars/characters.py). Asset paths are relative to the MPFB data dir.
MPFB age macro: 0.5 = 25 y, 1.0 = 90 y (linear between)."""
import sys, copy
sys.path.insert(0, '/home/claude/art/scripts/mpfb')
from chars import CHARS as _C0

def age(y): return round(.5 + (y - 25) / 65 * .5, 3)

HEAD_BASE = {'head-scale-vert-incr': .35, 'head-scale-horiz-incr': .35, 'head-scale-depth-incr': .3}   # stylised: bigger heads (as Ben)

CHARS = {'Ben': dict(copy.deepcopy(_C0['Ben']), match_region='head')}
CHARS['June'] = dict(
    phenotype=dict(gender=0.0, age=age(30), muscle=0.5, weight=0.55, height=0.56, proportions=0.6, cupsize=0.5,
                   race=dict(african=0.1, asian=0.15, caucasian=0.75)),
    targets=dict(HEAD_BASE, **{'l-eye-scale-incr': .25, 'r-eye-scale-incr': .25, 'mouth-angles-up': 1.0,
             'l-eye-height2-decr': .3, 'r-eye-height2-decr': .3, 'head-round': .25, 'nose-scale-horiz-decr': .15,
             'nose-point-width-decr': .2, 'mouth-lowerlip-volume-incr': .25, 'mouth-upperlip-volume-incr': .15,
             'l-cheek-volume-incr': .25, 'r-cheek-volume-incr': .25, 'nose-point-up': .3}),
    skin='toigo_light_skin_female_bronze/toigo_light_skin_female_bronze.mhmat', skin_hex='CD895F',
    iris_hex='6B5A2E', brow_hex='3A2722', iris_scale=1.2,
    eyebrows='eyebrow011/eyebrow011.mhclo', eyelashes='eyelashes02/eyelashes02.mhclo',
    hair='long01/long01.mhclo', hair_hex='472E2A', hair_gain=.75, hair_detail=.7,
    hair_push=['jacket'], hair_gap=.018, hair_push_zmax=1.5,
    dec_hands=.3, earrings=dict(hex='D4A64A', r=.0065, t=.0013, style='hoop'),
    clothes=[
        dict(role='outfit', mhclo='female_casualsuit01/female_casualsuit01.mhclo', recolour='june_outfit', rough=.85),
        dict(role='jacket', mhclo='male_casualsuit05/male_casualsuit05.mhclo', recolour='june_jacket', rough=.85),
        dict(role='shoes', mhclo='shoes05/shoes05.mhclo', recolour='june_shoes', rough=.7),
    ])
CHARS['Maya'] = dict(
    phenotype=dict(gender=0.0, age=age(27), muscle=0.5, weight=0.62, height=0.42, proportions=0.6, cupsize=0.6,
                   race=dict(african=0.85, asian=0.0, caucasian=0.15)),
    targets=dict(HEAD_BASE, **{'l-eye-scale-incr': .3, 'r-eye-scale-incr': .3, 'mouth-angles-up': 1.0,
             'nose-scale-horiz-incr': .35, 'nose-flaring-incr': .3, 'mouth-lowerlip-volume-incr': .55,
             'mouth-upperlip-volume-incr': .45, 'mouth-scale-horiz-incr': .2, 'l-cheek-bones-incr': .4,
             'r-cheek-bones-incr': .4, 'chin-width-decr': .2, 'head-oval': .4}),
    skin='young_african_female/young_african_female.mhmat', skin_hex='89513B', skin_sat=1.05,
    iris_hex='3A2416', brow_hex='1E1716', iris_scale=1.2,
    eyebrows='eyebrow010/eyebrow010.mhclo', eyelashes='eyelashes02/eyelashes02.mhclo',
    hair='afro01/afro01.mhclo', hair_hex='2C2324', hair_gain=.8, hair_detail=.8, hair_curl=dict(flatten=(40, 14), keep=.55, curl=.30, gain=.95), hair_jitter=dict(turn=11, shift=.009, sink=(.003, .009)), hair_scale=1.14,
    dec_hands=.3, earrings=dict(hex='D4A64A', r=.005, t=.0016, style='drop'),
    clothes=[
        dict(role='outfit', mhclo='female_casualsuit01/female_casualsuit01.mhclo', recolour='maya_outfit', rough=.85),
        dict(role='jacket', mhclo='toigo_fisherman_sweater/toigo_fisherman_sweater.mhclo', recolour='maya_sweater', rough=.9),
        dict(role='shoes', mhclo='shoes05/shoes05.mhclo', recolour='maya_shoes', rough=.7),
    ])
CHARS['Ria'] = dict(
    phenotype=dict(gender=0.0, age=age(36), muscle=0.45, weight=0.38, height=0.63, proportions=0.75, cupsize=0.4,
                   race=dict(african=0.05, asian=0.45, caucasian=0.5)),
    targets=dict(HEAD_BASE, **{'l-eye-scale-incr': .2, 'r-eye-scale-incr': .2, 'mouth-angles-up': .6,
             'head-oval': .5, 'head-scale-horiz-decr': .1, 'chin-prominent-incr': .3, 'chin-width-decr': .3,
             'nose-scale-vert-incr': .2, 'nose-hump-incr': .25, 'nose-point-width-decr': .3,
             'l-cheek-bones-incr': .5, 'r-cheek-bones-incr': .5, 'eyebrows-trans-up': .4,
             'mouth-lowerlip-volume-incr': .2, 'neck-scale-horiz-decr': .2}),
    skin='toigo_light_skin_female_bronze/toigo_light_skin_female_bronze.mhmat', skin_hex='AD6D48',
    iris_hex='3A2416', brow_hex='221A1C', iris_scale=1.15,
    eyebrows='eyebrow009/eyebrow009.mhclo', eyelashes='eyelashes03/eyelashes03.mhclo',
    hair='culturalibre_hair_01/culturalibre_hair_01.mhclo', hair_hex='28202A', hair_gain=.8, hair_detail=.7,
    hair_push=['outfit'], hair_gap=.012, hair_push_zmax=1.52,
    dec_hands=.3, dec_parts={'shoes': .25, 'glasses': .3, 'outfit': .65}, earrings=dict(hex='D4A64A', r=.0045, t=.0015, style='drop'),
    clothes=[
        dict(role='outfit', mhclo='toigo_female_double-breasted_suit/toigo_female_double-breasted_suit.mhclo', recolour='ria_outfit', rough=.85),
        dict(role='shoes', mhclo='toigo_ballet_flats/toigo_ballet_flats.mhclo', recolour='ria_shoes', rough=.5),
        dict(role='glasses', mhclo='toigo_round_glasses_leopard/toigo_round_glasses_leopard.mhclo', recolour='glasses_tort', alpha=True, rough=.3),
    ])
CHARS['Cal'] = dict(
    phenotype=dict(gender=1.0, age=age(26), muscle=0.5, weight=0.42, height=0.56, proportions=0.6,
                   race=dict(african=0.0, asian=0.0, caucasian=1.0)),
    targets=dict(HEAD_BASE, **{'l-eye-scale-incr': .25, 'r-eye-scale-incr': .25, 'mouth-angles-up': .8,
             'head-rectangular': .3, 'chin-height-incr': .3, 'chin-prominent-incr': .2, 'nose-scale-vert-incr': .25,
             'nose-point-up': .2, 'l-cheek-volume-decr': .3, 'r-cheek-volume-decr': .3, 'l-ear-flap-incr': .3,
             'r-ear-flap-incr': .3, 'neck-scale-horiz-decr': .1}),
    skin='toigo_light_skin_male_freckles/toigo_light_skin_male_freckles.mhmat', skin_hex='C98A62',
    iris_hex='5D7385', brow_hex='6E3A22', iris_scale=1.15,
    eyebrows='eyebrow006/eyebrow006.mhclo', eyelashes='eyelashes01/eyelashes01.mhclo',
    hair='short02/short02.mhclo', hair_hex='814324', hair_gain=.9, hair_detail=.7,
    hair_cut_under='hat', hat_hair_front=.02,
    dec_hands=.3,
    clothes=[
        dict(role='outfit', mhclo='male_casualsuit02/male_casualsuit02.mhclo', recolour='cal_outfit', rough=.85),
        dict(role='shoes', mhclo='shoes01/shoes01.mhclo', recolour='cal_shoes', rough=.6),
        dict(role='hat', mhclo='fedora01/fedora01.mhclo', recolour='cal_hat', rough=.8),
    ])
CHARS['Sam'] = dict(
    phenotype=dict(gender=1.0, age=age(53), muscle=0.45, weight=0.88, height=0.53, proportions=0.45,
                   race=dict(african=0.0, asian=0.05, caucasian=0.95)),
    targets=dict(HEAD_BASE, **{'l-eye-scale-incr': .2, 'r-eye-scale-incr': .2, 'mouth-angles-up': .7,
             'head-fat-incr': .5, 'head-square': .4, 'nose-scale-horiz-incr': .3, 'nose-volume-incr': .3,
             'nose-point-width-incr': .3, 'neck-double-incr': .4, 'l-cheek-volume-incr': .4, 'r-cheek-volume-incr': .4,
             'l-eye-bag-incr': .5, 'r-eye-bag-incr': .5, 'forehead-scale-vert-incr': .3, 'head-age-incr': .6}),
    skin='toigo_light_skin_male_bronze/toigo_light_skin_male_bronze.mhmat', skin_hex='C68A66', forehead=dict(k=1.0, gain=.80),
    iris_hex='5A3A22', brow_hex='4A3A33', iris_scale=1.12,
    eyebrows='eyebrow001/eyebrow001.mhclo', eyelashes='eyelashes01/eyelashes01.mhclo',
    hair='short04/short04.mhclo', hair_hex='56413A', hair_gain=.9, hair_detail=.7, scalp_reach=.045, scalp_zmin=.06, scalp_tint=.7,
    beard=dict(hex='6E5A50', density=.8, mous=.016, neck=.075, throat=.03, blur=3.5, stubble=.3, stubble_r=18),
    dec_hands=.3, dec_parts={'outfit': .4},
    clothes=[
        dict(role='outfit', mhclo='toigo_male_suit_tie_and_jacket/toigo_male_suit_tie_and_jacket.mhclo', recolour='sam_outfit', rough=.8),
        dict(role='shoes', mhclo='shoes04/shoes04.mhclo', recolour='sam_shoes', rough=.45),
        dict(role='glasses', mhclo='spamrakuen_sagerfrogs_glasses_02/spamrakuen_sagerfrogs_glasses_02.mhclo', recolour='glasses_wire', alpha=True, rough=.3),
    ])
CHARS['Dot'] = dict(
    phenotype=dict(gender=0.0, age=age(62), muscle=0.45, weight=0.75, height=0.45, proportions=0.4, cupsize=0.6,
                   race=dict(african=0.25, asian=0.1, caucasian=0.65)),
    targets=dict(HEAD_BASE, **{'l-eye-scale-incr': .2, 'r-eye-scale-incr': .2, 'mouth-angles-up': 1.0,
             'head-round': .4, 'head-fat-incr': .4, 'mouth-laugh-lines-in': 0.0, 'mouth-laugh-lines-out': .6,
             'nose-scale-horiz-incr': .25, 'nose-point-width-incr': .3, 'l-cheek-volume-incr': .5,
             'r-cheek-volume-incr': .5, 'l-eye-bag-incr': .6, 'r-eye-bag-incr': .6, 'neck-double-incr': .3, 'head-age-incr': .7}),
    skin='middleage_caucasian_female/middleage_caucasian_female.mhmat', skin_hex='C98B62',
    iris_hex='4E3220', brow_hex='4A3A33', iris_scale=1.12,
    eyebrows='eyebrow002/eyebrow002.mhclo', eyelashes='eyelashes01/eyelashes01.mhclo',
    hair='rehmanpolanski_hair_bun_brown/rehmanpolanski_hair_bun_brown.mhclo', hair_hex='4A3A33', hair_gain=.9, hair_detail=.6,
    hair_grey=.35, hairline=dict(front=.058, burn=.012, nape=.018),
    scarf=dict(swatch='scarf_red', front=.074, temple=.058, grid=(96, 26), hem=.0028, min_off=.006,
               folds=dict(edge=.0042, band=.0016, rise=.055, n=15, amp=.0105)), scalp_hex='6A5F58',
    dec_hands=.3, earrings=dict(hex='D4A64A', r=.0045, t=.0015, style='drop'),
    clothes=[
        dict(role='outfit', mhclo='male_worksuit01/male_worksuit01.mhclo', recolour='dot_outfit', rough=.85, skirt=dict(top=.962, hem=.625, half=9)),
        dict(role='shoes', mhclo='shoes02/shoes02.mhclo', recolour='dot_shoes', rough=.7),
    ])

ORDER = ['Ben', 'June', 'Maya', 'Ria', 'Cal', 'Sam', 'Dot']
GUESTS = ['Ben', 'June', 'Maya', 'Ria', 'Cal', 'Sam']
