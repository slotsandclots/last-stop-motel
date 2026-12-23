"""Which recording each character moves with. take and seconds; flip = mirrored; rate = speed of the clip against the
recording; upright = degrees taken out of a stooped actor's back; n = longest stride in frames (shortened to fit the legs)."""
WATCH, SHIFT, STERN, CHEST = (dict(take='137_41', t=t) for t in ((8.7, 15.7), (35.1, 42.6), (29.9, 37.0), (4.7, 11.7)))
QUIET, LISTEN, HIP, OLD, LADY, CASUAL = (dict(take=k, t=t) for k, t in (('111_28', (5.5, 13.5)), ('18_08', (1.0, 8.5)), ('137_37', (26.7, 33.7)), ('137_32', (27.1, 34.1)), ('137_35', (8.1, 15.1)), ('137_28', (17.5, 25.0))))
TELL, ASK, POINT, OPEN = dict(take='19_08', t=(.8, 7.7)), dict(take='18_08', t=(6.7, 14.9)), dict(take='19_08', t=(3.0, 7.8)), dict(take='19_08', t=(9.8, 14.2))
def P(idle, talk, take, n=22, **k): return dict(idle=idle, talk=talk, walk=dict(take=take, n=n, **k.pop('w', {})), **k)
F = lambda c, **k: dict(c, flip=True, **k)
CAST = {
    # guests
    'Ben': P(QUIET, F(TELL), '08_08'), 'June': P(LADY, F(OPEN), '07_11'), 'Maya': P(dict(LISTEN, rate=.9), TELL, '08_10'),
    'Ria': P(F(LISTEN), F(ASK), '07_12'), 'Cal': P(CHEST, F(TELL, rate=.9), '08_01'), 'Sam': P(F(SHIFT), ASK, '07_10', 21),
    'Opal': P(F(QUIET, rate=.85), F(ASK, rate=.85), '07_10', 20), 'Gus': P(LISTEN, F(ASK, rate=.9), '08_06'), 'Lena': P(F(SHIFT), F(TELL), '07_12'),
    'Dale': P(WATCH, F(OPEN, rate=.9), '08_09'), 'Vern': P(F(CHEST), ASK, '08_02'), 'DotK': P(dict(QUIET, rate=.8), F(ASK, rate=.85), '07_09', 17, w=dict(least=15)),
    # VIPs (their left hand keeps what it holds)
    'Rusty': P(SHIFT, F(OPEN), '08_05'), 'Marge': P(F(LISTEN), F(TELL), '07_10', 20), 'Saint': P(dict(STERN, free=True), F(OPEN, rate=.85, free=True), '07_08', 22),
    'Pip': P(LADY, TELL, '07_11', 21), 'Ghost': P(F(QUIET), ASK, '08_09'), 'Lorenzo': P(WATCH, F(ASK), '08_08', 22),
    # staff: same clip names as before, walks made for 2.1 m/s
    'Dot': P(F(LISTEN), None, '07_10', 19, idle_name='A_IdleStaff', walk_name='A_Walk', speed=2.1, w=dict(least=17)),
    'Clerk': dict(idle=LISTEN, idle_name='A_IdleStaff'),
    'Handy': P(QUIET, None, '08_02', idle_name='A_IdleStaff', walk_name='A_Walk', speed=2.1),
    'Runner': P(F(QUIET), None, '08_10', idle_name='A_IdleStaff', walk_name='A_Walk', speed=2.1),
}
for c in CAST.values():
    if c.get('talk', 0) is None: del c['talk']
