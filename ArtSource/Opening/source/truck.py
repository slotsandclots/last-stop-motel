import sys; sys.path.insert(0, '/tmp/own')
from kit import *
import random
reset()
for n in ('teal','cream','primer','chrome','rubber','steel','rust','wood','seat','dash','lens','red','grille','plate','board',
          'mattress','ladder','can','lidt','lido','rug','rugend','terra','cactus','soil','bed'): mat(n)
S = {'body': [], 'door': [], 'wheel': [], 'cargo': [], 'cactus': []}
def add(o, g='body'): S[g].append(o); return o
def both(o, g='body'): add(o, g); add(mirror(o), g)

# ---------------------------------------------------------------- cab
KEYS = [(48, 88, -56, 82), (54, 90, -57, 85), (100, 91, -57, 87), (117, 91, -57, 87), (122, 88, -56, 84.5), (150, 76, -55, 79), (176, 63, -52, 73),
        (183, 59, -50, 70.5), (189, 51, -44, 64), (194, 38, -33, 51), (197.4, 22, -19, 32), (198.6, 8, -6, 14)]
def cab(off, z0, z1, n=46):
    L = []
    for z in np.concatenate([np.linspace(z0, 120, n // 2, endpoint=False), np.linspace(120, z1, n)]):
        xf, xb, w = interp(KEYS, min(z + (off if z > 120 else 0), 198.6))[0]; xf -= off; xb += off; w -= off
        r = min(15 - off * .5, (xf - xb) * .45, w * .8) if z < 185 else min((xf - xb) * .45, w * .75)
        L.append([(p[0] + (xf + xb) / 2, p[1], z) for p in rrect((xf - xb) / 2, w, r, 7)])
    return L
shell = loft('cab', cab(0, 48, 198.6), 'teal', 32)
boolean(shell, loft('in', cab(4, 53, 194.4), 'dash'))
# windscreen, back window
boolean(shell, prism('ws', rpoly([(-66, 127), (66, 127), (61, 175), (-61, 175)], 9), 'x', 40, 130, 'chrome'))
boolean(shell, prism('rw', rpoly([(-46, 130), (46, 130), (43, 166), (-43, 166)], 12), 'x', -90, -30, 'chrome'))
DOOR = [(83, 53), (83, 117), (73, 124), (49, 180), (-36, 180), (-38, 117), (-38, 53)]
WIN = [(65, 124), (44, 173.5), (-29, 173.5), (-31, 124)]
def inset(poly, d):
    c = Vector(np.mean(poly, 0)); return [tuple(Vector(p) + (c - Vector(p)).normalized() * d) for p in poly]
for side in (1, -1):
    a, b = (40, 130) if side > 0 else (-130, -40)
    boolean(shell, prism('w', rpoly(WIN, 7), 'y', a, b, 'chrome'))
door = dup(shell, 'door')
boolean(door, prism('d', rpoly(DOOR, 5), 'y', 40, 130, 'teal'), 'INTERSECT')
boolean(shell, prism('d', rpoly(inset(DOOR, -1.0), 5.6), 'y', 40, 130, 'dash'))
# the passenger door stays shut: a groove marks it
def groove(poly, r, d, w):
    P = rpoly(poly, r); return P
ring = prism('g', rpoly(inset(DOOR, -.5), 5), 'y', -130, -82.2, 'dash'); boolean(ring, prism('g2', rpoly(inset(DOOR, .5), 5), 'y', -131, -60, 'dash'))
for p in ring.data.vertices: pass
boolean(shell, dup(ring))
bpy.data.objects.remove(ring)
door['smooth'] = 32
for o in (shell, door): pass
add(shell); add(door, 'door')
# two-tone roof and lower band are painted by height in the bake
# visor over the windscreen, gutters
vis = []
for t in np.linspace(-1, 1, 25):
    y = 66 * t; x = 66 - 7 * abs(t) ** 3
    vis.append([(x - 8, y, 180), (x + 10, y * 1.03, 174.5), (x + 11, y * 1.03, 173.2), (x - 7, y, 176.5)])
add(loft('visor', vis, 'cream', 40))
gut = [(xf, 73.2, 179.6) for xf in np.linspace(56, -44, 12)]
both(tube('gutter', gut, .9, 'chrome', 6))
# window rubber and chrome reveal
def ringtube(poly, r, axis, at, m, rad=.8, g='body', k=5):
    P = rpoly(poly, r, k)
    path = [((at(p), p[0], p[1]) if axis == 'x' else (p[0], at(p), p[1])) for p in P]
    return add(tube('trim', path, rad, m, 6, closed=True), g)
wx = lambda p: interp(KEYS, p[1])[0][0] - .2 - max(0, abs(p[0]) - 60) * .35
ringtube([(-66, 127), (66, 127), (61, 175), (-61, 175)], 9, 'x', wx, 'rubber', 1.3)
sy = lambda p: float(interp(KEYS, p[1])[0][2]) + .1
ringtube(WIN, 7, 'y', sy, 'chrome', .8, 'door')
ringtube(WIN, 7, 'y', lambda p: -sy(p), 'chrome', .8)
# door furniture
def handle(g, s):
    o = tube('h', [(-22, 88 * s, 108), (-22, 91 * s, 108), (-25, 92.2 * s, 108), (-37, 91.6 * s, 107.4)], [1.6, 1.5, 1.3, .9], 'chrome', 10); add(o, g)
    add(cyl('hb', (-22, 87.8 * s, 108), 2.6, 1.4, 'chrome', (90, 0, 0), 14), g)
    add(tube('arm', [(70, 86 * s, 120), (76, 98 * s, 122), (77, 101 * s, 128)], .8, 'chrome', 8), g)
    add(place(lathe('mir', [(0, -1.4), (6, -1.2), (8.2, 0), (8.6, .8), (7.8, 1.2), (0, 1)], 'chrome', 24), (77, 102 * s, 134), (0, -90, 6 * s)), g)
    add(box('panel', (20, 80.5 * s, 88), (92, 2, 44), 'seat', 1.4), g)
    add(box('rest', (10, 77.5 * s, 100), (40, 6, 5), 'dash', 2), g)
    add(tube('crank', [(30, 79 * s, 96), (30, 76 * s, 96), (38, 76 * s, 92)], .7, 'chrome', 6), g)
handle('door', 1); handle('body', -1)
# side spear along the hood and cab
for s, g in ((1, 'door'), (-1, 'body')): add(box('spear', (22, 87.6 * s, 112), (118, 1.4, 2.2), 'chrome', .6), g)
both(box('spear2', (-47, 87.2, 112), (13, 1.4, 2.2), 'chrome', .6))
# ---------------------------------------------------------------- interior
add(box('floor', (20, 0, 54), (140, 160, 3), 'rubber', .5))
add(box('cush', (-16, 0, 74), (54, 146, 17), 'seat', 6, (0, -4, 0), 4))
for i in range(0): add(tube('pipe', [(-40, -60 + i * 20, 83.6), (0, -60 + i * 20, 83.8), (10, -60 + i * 20, 80), (11.8, -60 + i * 20, 72)], .7, 'dash', 6))
add(box('sbase', (-14, 0, 62), (44, 140, 14), 'dash', 2))
add(box('back', (-42, 0, 103), (12, 146, 50), 'seat', 5, (0, -9, 0), 4))
dash = [[(x, y, z) for x, z in ((86, 126), (72, 126), (66, 122), (65, 112), (70, 104), (86, 102))] for y in np.linspace(-80, 80, 9)]
add(loft('dashb', dash, 'teal', 50))
add(box('cluster', (64.6, 42, 116), (3, 26, 10), 'dash', 1.4)); add(cyl('g1', (62.9, 47, 116), 4, 1, 'chrome', (0, 90, 0))); add(cyl('g2', (62.9, 37, 116), 4, 1, 'chrome', (0, 90, 0)))
add(box('radio', (64.6, 4, 115), (2, 24, 7), 'chrome', 1)); add(box('glove', (65, -42, 114), (2, 36, 11), 'teal', 1))
WC = Vector((33, 42, 118)); tilt = Euler((0, math.radians(-58), 0)).to_matrix()     # steering wheel, facing the driver
def onwheel(a, r): return WC + tilt @ Vector((r * math.cos(a), r * math.sin(a), 0))
add(tube('sw', [onwheel(a, 20) for a in np.linspace(0, 2 * math.pi, 40, endpoint=False)], 1.35, 'cream', 10, closed=True))
for a in (math.pi / 2 + .2, -math.pi / 2 - .2, math.pi): add(tube('spoke', [onwheel(a, 2), onwheel(a, 20)], .9, 'chrome', 8))
add(place(lathe('horn', [(0, 1.8), (3.6, 1.2), (5, -.5), (5, -2), (0, -2)], 'chrome', 20), WC, (0, -58, 0)))
add(tube('col', [WC - tilt @ Vector((0, 0, 2)) , WC + Vector((34, 0, -20))], 2.2, 'dash', 10))
add(tube('shift', [(40, 0, 55), (38, 0, 80), (30, 2, 98)], .9, 'chrome', 8)); add(ball('knob', (30, 2, 100), (5, 5, 5), 'cream', 12))
add(box('rear', (60, 0, 168), (2, 22, 6), 'chrome', 1)); add(tube('rearm', [(60, 0, 170), (62, 0, 177)], .6, 'chrome', 6))
# ---------------------------------------------------------------- hood, fenders, face
HOOD = [(86, 66, 124, 70), (110, 63, 123.4, 70), (160, 55, 121, 72), (200, 47, 117.4, 76), (220, 42, 113.6, 82), (231, 36, 108.5, 88), (237, 26, 103, 92), (239.4, 12, 99, 95)]
L = []
for x in np.concatenate([np.linspace(86, 215, 22, endpoint=False), np.linspace(215, 239.4, 14)]):
    hw, zt, zb = interp(HOOD, x)[0]; lp = []
    for a in np.linspace(0, math.pi, 33):
        c, s = math.cos(a), math.sin(a); lp.append((x, hw * math.copysign(abs(c) ** (2 / 3.4), c), zb + (zt - zb) * s ** (2 / 3.4)))
    L.append(lp)
add(loft('hood', L, 'teal', 40))
# centre crease, ornament
add(tube('crease', [(x, 0, interp(HOOD, x)[0][1] + .1) for x in np.linspace(92, 236, 24)], .8, 'chrome', 6))
add(tube('orn', [(236, 0, 103), (232, 0, 109), (222, 0, 115), (206, 0, 118.5)], [1.2, 1.9, 1.6, .5], 'chrome', 10))
for i in range(5): both(box('louvre', (130 + i * 9, 60.6 - i * 1.6, 101), (4.6, 1.6, 11), 'dash', .7, (0, 0, -9)))
# cowl vent
add(box('cowl', (84, 0, 121), (14, 124, 5), 'teal', 2)); add(box('vent', (87, 0, 123.7), (6, 50, 1), 'dash', .3))
for s in (30, -26): add(tube('wiper', [(89, s, 124), (84, s + 8, 131), (75, s + 28, 134)], .5, 'dash', 6))
FEND = [(86, 62, 14, 46), (94, 72, 16, 46), (104, 83, 18.4, 46), (118, 94, 21, 46), (140, 104.5, 24.5, 46), (168, 109, 27, 46), (196, 109, 27.5, 46), (218, 106, 26.5, 48), (232, 100, 23, 52), (240, 93, 17.5, 58), (244, 86, 11, 66), (245.6, 80, 5, 72)]
L = []
for x in np.concatenate([np.linspace(86, 215, 34, endpoint=False), np.linspace(215, 245.6, 16)]):
    zt, hw, zb = interp(FEND, x)[0]; cy = 68; lp = []
    for a in np.linspace(-.0, math.pi, 27):
        c, s = math.cos(a), math.sin(a); lp.append((x, cy + hw * math.copysign(abs(c) ** (2 / 2.7), c), zb + (zt - zb) * s ** (2 / 2.7)))
    L.append(lp)
fen = loft('fender', L, 'teal', 40)
boolean(fen, place(lathe('c', [(0, -30), (45, -30), (45, 40), (0, 40)], 'dash', 48), (166, 76, 37), (90, 0, 0)))
f2 = mirror(fen); f2.data.materials.clear(); f2.data.materials.append(MATS['primer']); f2.data.materials.append(MATS['dash']); add(fen); add(f2)
def archpath(cx, r, a0, a1, y): return [(p[0], y(p), p[2]) for p in arc((cx, 0, 37), r, a0, a1, 30)]
fy = lambda p: float(68 + interp(FEND, p[0])[0][1] * max(0, 1 - max(0, (p[2] - 46) / (interp(FEND, p[0])[0][0] - 46)) ** 2.7) ** (1 / 2.7)) - .3
both(tube('lip', archpath(166, 45.4, 12, 168, fy), 1.0, 'teal', 8))
# headlamps
for s in (1, -1):
    add(place(lathe('bucket', [(0, -16), (9, -14), (14, -7), (15.6, 0), (15.6, 2.4), (13.2, 3.4), (12.4, 2)], 'chrome', 32), (243, 69 * s, 88), (0, 90, 0)))
    add(place(lathe('lamp', [(12.8, 1.8), (10, 4), (6, 5.6), (0, 6.4)], 'lens', 28), (243, 69 * s, 88), (0, 90, 0)))
    add(cyl('park', (243.4, 62 * s, 68), 4.2, 4, 'lens', (0, 90, 0), 16)); add(place(lathe('pr', [(4.2, 0), (5.4, 0), (5.4, 2), (4.4, 2.6)], 'chrome', 18), (243.6, 62 * s, 68), (0, 90, 0)))
# grille
add(box('gback', (226, 0, 76), (10, 92, 40), 'grille', 2))
for i, z in enumerate((61, 68.5, 76, 83.5, 91)):
    hw = (43, 45, 46, 45, 42)[i]
    P = [(240.5 - 9 * (y / 46) ** 2 - abs(z - 78) * .1, y, z) for y in np.linspace(-hw, hw, 21)]
    add(loft('bar', [[(p[0] - 3, p[1], p[2] - 2), (p[0], p[1], p[2] - 1.5), (p[0] + 1.2, p[1], p[2] + .2), (p[0], p[1], p[2] + 1.7), (p[0] - 3, p[1], p[2] + 2)] for p in P], 'cream' if i % 2 == 0 else 'chrome', 50))
for y in (-30, -10, 10, 30): add(box('post', (234.5 - 9 * (y / 46) ** 2, y, 76), (2, 2.4, 34), 'grille', .5))
add(box('apron', (232, 0, 53), (18, 110, 9), 'teal', 3))
def bumper(x0, sx, z, m='chrome'):
    L = []
    for t in np.linspace(-1, 1, 33):
        y = 88 * t; x = x0 - sx * 13 * abs(t) ** 3.2; 
        L.append([(x + sx * a, y, z + b) for a, b in ((0, -7), (2.6, -6), (4, -2.2), (3.4, 0), (4, 2.2), (2.6, 6), (0, 7), (-1, 5), (.4, 0), (-1, -5))])
    add(loft('bumper', L, m, 50))
bumper(254, 1, 54); bumper(-256, -1, 54)
for s in (1, -1):
    for x0, sx in ((257, 1), (-259, -1)): add(box('guard', (x0, 34 * s, 56), (6, 6, 21), 'chrome', 2.4, seg=3))
    add(box('bracket', (240, 34 * s, 54), (24, 5, 5), 'dash', .5)); add(box('bracket', (-250, 34 * s, 54), (16, 5, 5), 'dash', .5))
add(box('plate', (259.4, 0, 56), (1, 32, 15), 'plate', .4)); add(box('plate', (-261.6, 0, 56), (1, 32, 15), 'plate', .4))
# running boards
for s in (1, -1):
    add(box('rboard', (-4, 88 * s, 46), (178, 19, 4), 'teal', 1.6))
    for i in range(6): add(box('rib', (-4, (81.5 + i * 2.7) * s, 48.3), (164, 1.3, .9), 'rubber', .3))
# ---------------------------------------------------------------- the bed
for s in (1, -1):
    add(box('side', (-156, 66 * s, 84), (186, 3, 44), 'teal', .8))
    add(tube('rail', [(-250, 67.5 * s, 107), (-64, 67.5 * s, 107)], 2.7, 'teal', 14))
    add(box('rib', (-156, 67.8 * s, 92), (184, 1.6, 3), 'teal', .7)); add(box('rib', (-156, 67.8 * s, 76), (184, 1.6, 3), 'teal', .7))
    for x in (-68, -246, -112, -194): add(box('stake', (x, 68.6 * s, 84), (7, 3.4, 45), 'teal', 1.2))
    add(box('step', (-88, 80 * s, 48), (26, 24, 3.4), 'dash', 1))
    add(place(lathe('tl', [(0, -5), (5, -4.5), (6.4, 0), (6.4, 1.4), (5.4, 2)], 'chrome', 22), (-249, 81 * s, 84), (0, -90, 0)))
    add(place(lathe('tll', [(5.5, 1.6), (4, 2.8), (0, 3.6)], 'red', 20), (-249, 81 * s, 84), (0, -90, 0)))
    add(tube('tls', [(-240, 81 * s, 80), (-238, 68 * s, 76)], 1.2, 'dash', 8)); add(tube('tls2', [(-244, 81 * s, 84), (-240, 81 * s, 80)], 1.2, 'dash', 8))
add(box('bulk', (-65, 0, 85), (3, 130, 46), 'teal', .8)); add(tube('rail', [(-65, -66, 108), (-65, 66, 108)], 2.4, 'teal', 12))
add(box('gate', (-248.4, 0, 85), (3.4, 128, 42), 'teal', 1)); add(box('gatei', (-250.6, 0, 85), (1.6, 108, 24), 'cream', .7)); add(tube('gtop', [(-248.4, -64, 107), (-248.4, 64, 107)], 2.2, 'teal', 12))
for s in (1, -1): add(tube('chain', [(-248, 65 * s, 105), (-243, 66 * s, 98), (-238, 67 * s, 104)], .7, 'chrome', 6))
for i in range(9): add(box('plank', (-156, -56 + i * 14, 66), (182, 12.6, 3.4), 'wood', .5))
for i in range(8): add(box('strip', (-156, -49 + i * 14, 67.4), (182, 1.8, 2), 'steel', .3))
for x in (-90, -156, -222): add(box('cross', (x, 0, 61), (6, 126, 7), 'dash', .6))
L = []
for x in np.linspace(-214, -90, 41):
    u = (x + 152) / 62; e = max(0, 1 - abs(u) ** 2.5) ** (1 / 2.5); zt = 44 + 54 * e; hw = 6 + 13 * e ** .6; lp = []
    for a in np.linspace(0, math.pi, 23):
        c, s = math.cos(a), math.sin(a); lp.append((x, 67 + (hw + 9) * (c * .5 + .5) ** .55 if False else 78 + hw * math.copysign(abs(c) ** (2 / 2.6), c), 43 + (zt - 43) * s ** (2 / 2.6)))
    L.append(lp)
rf = loft('rfender', L, 'teal', 40)
boolean(rf, place(lathe('c', [(0, -30), (44.5, -30), (44.5, 14), (0, 14)], 'dash', 48), (-152, 76, 37), (90, 0, 0)))
both(rf)
def ry(p):
    u = (p[0] + 152) / 62; e = max(0, 1 - abs(u) ** 2.5) ** (1 / 2.5); zt = 44 + 54 * e; hw = 6 + 13 * e ** .6
    return 78 + hw * max(0, 1 - max(0, (p[2] - 43) / max(1, zt - 43)) ** 2.6) ** (1 / 2.6) - .3
both(tube('lip', archpath(-152, 45, 10, 170, ry), 1.0, 'teal', 8))
# underneath
for s in (1, -1): add(box('frame', (-4, 36 * s, 47), (480, 8, 12), 'dash', 1))
for x in (166, -152): add(tube('axle', [(x, -64, 37), (x, 64, 37)], 4, 'dash', 12))
add(ball('diff', (-152, 0, 37), (24, 26, 24), 'dash', 18)); add(tube('shaft', [(-140, 0, 38), (60, 0, 46)], 3, 'dash', 10))
add(box('engine', (150, 0, 62), (70, 44, 36), 'dash', 4)); add(tube('exh', [(60, -28, 42), (-120, -28, 40), (-215, -52, 38), (-258, -54, 36)], 2.6, 'rust', 12)); add(cyl('muff', (-40, -28, 41), 8, 50, 'rust', (0, 90, 0)))
add(cyl('gas', (-49, -88, 100), 4.6, 2.4, 'chrome', (90, 0, 0), 18)); add(tube('ant', [(80, -70, 122), (68, -76, 196)], .35, 'chrome', 6))

# ---------------------------------------------------------------- wheel: outer face on -y (the right side), axle along y
prof = [(21, 9.5), (24, 11), (30, 11.8), (34, 11.2), (36, 9.6), (37, 8), (37, -8), (36, -9.6), (34, -11.2), (30, -11.8), (24, -11), (21, -9.5)]
ty = lathe('tyre', prof, 'rubber', 56, 30, close=True)
for i in range(4): boolean(ty, lathe('gr', [(36, -6 + i * 4 - .5), (38, -6 + i * 4 - .5), (38, -6 + i * 4 + .5), (36, -6 + i * 4 + .5)], 'dash', 56, close=True))
add(ty, 'wheel')
# side treads
for i in range(44):
    a = 2 * math.pi * i / 44
    for s in (1, -1): add(place(box('lug', (0, 0, 0), (1.6, 2.4, 2.6), 'rubber', .2), (36.2 * math.cos(a), 36.2 * math.sin(a), 9 * s), (0, 0, math.degrees(a))), 'wheel')
add(lathe('white', [(24.2, 11.15), (24.6, 11.6), (28.4, 12.1), (28.8, 11.7)], 'cream', 48), 'wheel')
add(lathe('rim', [(21.4, 11.4), (22.4, 10.4), (21.2, 8.6), (19.4, 7), (18, 3), (16.6, 5.6), (13, 7), (11, 7.4), (0, 7.4)], 'cream', 48), 'wheel')
add(lathe('rimb', [(21.4, -11), (19, -8), (18, 0), (0, 0)], 'dash', 36), 'wheel')
add(lathe('cap', [(12, 7), (12.4, 8), (11.4, 9.6), (8, 11.4), (4.4, 12), (4, 12.6), (0, 13)], 'chrome', 36), 'wheel')
for i in range(8):
    a = 2 * math.pi * (i + .5) / 8; add(place(ball('hole', (0, 0, 0), (4.4, 3, 1.6), 'dash', 10), (16 * math.cos(a), 16 * math.sin(a), 5.6), (0, 0, math.degrees(a) + 90)), 'wheel')
for o in S['wheel']: place(o, (0, 0, 0), (90, 0, 0))

# ---------------------------------------------------------------- everything they own
random.seed(4)
mt = []; W, H, T = 168, 86, 17
m0 = box('matt', (0, 0, 0), (W, T, H), 'mattress', 6, seg=4)
bm = bmesh.new(); bm.from_mesh(m0.data); bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=5, use_grid_fill=True)
for v in bm.verts:
    if abs(v.co.y) > T * .45: v.co.y += math.copysign(.9 * abs(math.sin(v.co.x * .19) * math.sin(v.co.z * .19)), v.co.y)
bm.to_mesh(m0.data); bm.free(); place(m0, (-150, -42, 112), (-12, 0, 0)); add(m0, 'cargo')
R = Euler((math.radians(-12), 0, 0)).to_matrix()
for sy_ in (T / 2, -T / 2):
    P = rrect(W / 2 - 1, H / 2 - 1, 7); add(tube('piping', [Vector((-150, -42, 112)) + R @ Vector((p[0], sy_, p[1])) for p in P], .9, 'ladder', 6, closed=True), 'cargo')
def rope(x):
    add(tube('rope', [Vector((x, -42, 112)) + R @ Vector((0, a, b)) for a, b in ((9.6, -44), (9.8, 0), (9.6, 41), (5, 44.5), (-5, 44.5), (-9.6, 41), (-9.6, -44))], .8, 'rugend', 6), 'cargo')
rope(-110); rope(-190)
a9 = math.radians(33)
def ld(x, y, z=0): return Vector((-132 + x * math.cos(a9), y, 147.5 + x * math.sin(a9) + z))
for s in (44, 20): add(tube('lrail', [ld(-122, s), ld(138, s)], 2.4, 'ladder', 8), 'cargo')
for i in range(8): add(tube('rung', [ld(-108 + i * 32, 20), ld(-128 + i * 32, 44)], 1.3, 'ladder', 8), 'cargo')
for x, y, m in ((-228, 4, 'lidt'), (-200, 8, 'lido'), (-226, -18, 'lido')):
    add(lathe('can', [(0, 0), (12.6, 0), (13, .8), (12.6, 1.6), (12.6, 27), (13.1, 28), (12.6, 29), (11.4, 29.2), (11, 28.4), (0, 28.4)], 'can', 28), 'cargo'); place(S['cargo'][-1], (x, y, 68))
    add(cyl('lab', (x, y, 81), 12.8, 14, m, seg=28, bev=.1), 'cargo')
    add(tube('drip', [(x + 12.7, y, 96), (x + 13, y + 1, 90), (x + 13, y + 1, 86)], [1.6, 1.4, .8], m, 6), 'cargo')
    add(tube('bail', [(x + 12.9 * math.cos(t), y + 12.9 * math.sin(t) * .96, 92 + 3 * math.sin(t)) for t in np.linspace(0, math.pi, 12)], .4, 'steel', 5), 'cargo')
sp = [(r * math.cos(t), r * math.sin(t)) for t, r in ((t, 2 + t * .42) for t in np.linspace(0, 8 * math.pi, 90))]
sp2 = [(r * math.cos(t), r * math.sin(t)) for t, r in ((t, 1.1 + t * .42) for t in np.linspace(0, 8 * math.pi, 90))][::-1]
rug = [[(x, p[0] - 0, p[1] + 81) for p in sp + sp2] for x in (-232, -231, -96, -95)]
o = loft('rug', rug, 'rug', 60); place(o, (18, -9, 0)); add(o, 'cargo')
for x in (-120, -170): add(tube('tie', [(x, 13 * math.cos(t) - 9, 13 * math.sin(t) + 81) for t in np.linspace(0, 2 * math.pi, 24, endpoint=False)], .7, 'ladder', 6, closed=True), 'cargo')
# a stack of boxes against the cab, a lamp in one
add(box('box', (-84, -8, 84), (30, 36, 31), 'rugend', .8, (0, 0, 5)), 'cargo'); add(box('tape', (-84, -8, 99.8), (30.4, 5, .5), 'can', .1, (0, 0, 5)), 'cargo')
# the cactus, potted: base at the origin, in its own piece
def cact(name, path, r, k=10):
    P = [Vector(p) for p in path]; L = []; n = len(P)
    for i in range(n):
        t = (P[min(i+1, n-1)] - P[max(i-1, 0)]).normalized(); u = Vector((1, 0, 0)); u = (u - t * u.dot(t)).normalized(); v = t.cross(u)
        rr = r * (min(1, math.sqrt(max(.0, 1 - max(0, (i - (n - 4)) / 3.6) ** 2)))); lp = []
        for j in range(k * 4):
            a = 2 * math.pi * j / (k * 4); q = rr * (1 + .1 * math.cos(a * k)); lp.append(P[i] + u * math.cos(a) * q + v * math.sin(a) * q)
        L.append(lp)
    add(loft(name, L, 'cactus', 60), 'cactus')
add(lathe('pot', [(0, 0), (12, 0), (12.6, 1), (16, 26), (18.4, 26.6), (18.6, 33), (17.6, 34), (16.4, 33.4), (16, 29), (0, 29)], 'terra', 32), 'cactus')
add(lathe('soil', [(0, 30.6), (10, 30.2), (16.2, 29.6)], 'soil', 24), 'cactus')
def smoothp(P, n=22): 
    k = [(i, *p) for i, p in enumerate(P)]; return interp(k, np.linspace(0, len(P) - 1, n))
cact('trunk', [(0, 0, 28 + z) for z in np.linspace(0, 66, 22)], 8.6)
cact('a1', smoothp([(0, 6, 58), (0, 15, 59), (0, 20, 64), (0, 20.6, 74), (0, 20.6, 84)]), 4.8, 8)
cact('a2', smoothp([(0, -6, 48), (0, -13, 49), (0, -17.4, 53), (0, -18, 60), (0, -18, 68)]), 4.4, 8)
for a in range(5): add(ball('fl', (3 * math.cos(a * 1.26), 3 * math.sin(a * 1.26), 95), (4, 4, 3), 'red', 8), 'cactus')

out = {}
for g, objs in S.items(): out[g] = join(objs, 'P_' + g)
for g, o in out.items():
    me = o.data; me.calc_loop_triangles(); print(g, len(me.loop_triangles), [round(v, 1) for v in o.dimensions])
bpy.ops.wm.save_as_mainfile(filepath='/tmp/own/tk/truck_raw.blend')
