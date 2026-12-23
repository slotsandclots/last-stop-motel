"""Per-character in-game settings for prep/anim/bag (Phase 2). Ben's values are the ones his shipped build used."""
BEN_HURRY = dict(N=22, CYCLE=2.94, duty=.26, land=.30, foot_y=.105, bob=.02, pelvis_z=.893, lift=.20, lean=12.0, toeoff=62, head_tilt=6.0)
CFG = {
    'Ben': dict(glasses_swatch='frame_dark', idle_feet={'l': (.04, .125), 'r': (-.12, -.125)}, bag_off=(0.0, -.165, -.535),
                hurry={}, scale_from_ben=False),
    'June': dict(bag_thin=.72, idle_feet={'l': (.05, .11), 'r': (-.09, -.11)}, bag_off=(0.0, -.205, -.49), hurry={}),
    'Maya': dict(bag_thin=.85, idle_feet={'l': (.05, .11), 'r': (-.09, -.11)}, bag_off=(0.0, -.175, -.49), hurry={}),
    'Ria': dict(glasses_swatch='frame_tort', idle_feet={'l': (.06, .10), 'r': (-.08, -.105)}, bag_off=(0.0, -.16, -.47), hurry={}),
    'Cal': dict(idle_feet={'l': (.04, .12), 'r': (-.11, -.12)}, bag_off=(0.0, -.165, -.53), hurry={},
                camera=dict(dz=.03)),
    'Sam': dict(glasses_swatch='frame_wire', idle_feet={'l': (.04, .13), 'r': (-.11, -.13)}, bag_off=(0.0, -.20, -.52), hurry={}),
    'Dot': dict(scarf_swatch=None, rag=dict(dz=-.028), idle_feet={'l': (.05, .12), 'r': (-.09, -.12)},
                bag_off=(0.0, -.19, -.47), clean_bag_off=(.12, -.30, -.44),
                walk_phase=.34, walk=dict(N=19, CYCLE=1.33, duty=.53, land=.385, foot_y=.085, bob=.016, lift=.085, lean=3.5, toeoff=54, toeoff_t0=.45, toeoff_pow=1.35, max_reach=.997, head_tilt=1.5, pelvis_drop=.022, bob_sign=1, heel=17)),
}
