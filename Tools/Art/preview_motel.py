"""Preview renders for the motel dressing.

A small software renderer (numpy and Pillow) that draws the dressing from
motel_dressing.py on top of a rough copy of the motel built in
MotelSite.cpp, Office() and Room(). The copy is only there for context and
leaves out moving parts such as guests, trash and parcels. Lighting is a
simple approximation of the scene's sun and point lights, so colours in
Unreal will look richer than these images.
"""
import math
import os
import random

import numpy as np
from PIL import Image, ImageDraw, ImageFont

CUBE, TUBE, BALL = 0, 1, 2


# ---------------------------------------------------------------------------
# Unit meshes: (vertices, triangles, per-triangle normals) for size 1.
# ---------------------------------------------------------------------------
def _cube():
    v = np.array([[x, y, z] for x in (-.5, .5) for y in (-.5, .5) for z in (-.5, .5)], float)
    faces = [((0, 1, 3, 2), (-1, 0, 0)), ((4, 6, 7, 5), (1, 0, 0)), ((0, 4, 5, 1), (0, -1, 0)),
             ((2, 3, 7, 6), (0, 1, 0)), ((0, 2, 6, 4), (0, 0, -1)), ((1, 5, 7, 3), (0, 0, 1))]
    tris, norms = [], []
    for (a, b, c, d), n in faces:
        tris += [(a, b, c), (a, c, d)]
        norms += [n, n]
    return v, np.array(tris), np.array(norms, float)


def _tube(seg=18):
    v, tris, norms = [], [], []
    for z in (-.5, .5):
        for k in range(seg):
            a = 2 * math.pi * k / seg
            v.append((.5 * math.cos(a), .5 * math.sin(a), z))
    v += [(0, 0, -.5), (0, 0, .5)]
    bot, top = 2 * seg, 2 * seg + 1
    for k in range(seg):
        k2 = (k + 1) % seg
        a = 2 * math.pi * (k + .5) / seg
        n = (math.cos(a), math.sin(a), 0)
        tris += [(k, k2, seg + k2), (k, seg + k2, seg + k)]
        norms += [n, n]
        tris += [(bot, k2, k), (top, seg + k, seg + k2)]
        norms += [(0, 0, -1), (0, 0, 1)]
    return np.array(v, float), np.array(tris), np.array(norms, float)


def _ball(lat=8, lon=14):
    v = []
    for i in range(lat + 1):
        t = math.pi * i / lat
        for j in range(lon):
            p = 2 * math.pi * j / lon
            v.append((.5 * math.sin(t) * math.cos(p), .5 * math.sin(t) * math.sin(p), .5 * math.cos(t)))
    tris = []
    for i in range(lat):
        for j in range(lon):
            a, b = i * lon + j, i * lon + (j + 1) % lon
            c, d = a + lon, b + lon
            if i > 0:
                tris.append((a, b, d))
            if i < lat - 1:
                tris.append((a, d, c))
    v = np.array(v, float)
    tris = np.array(tris)
    cen = v[tris].mean(axis=1)
    norms = cen / np.linalg.norm(cen, axis=1, keepdims=True)
    return v, tris, norms


MESHES = {CUBE: _cube(), TUBE: _tube(), BALL: _ball()}


def rotation(pitch, yaw, roll):
    """Unreal's FRotationMatrix: rows are where the local X, Y and Z axes end up."""
    p, y, r = (math.radians(a) for a in (pitch, yaw, roll))
    sp, cp, sy, cy, sr, cr = math.sin(p), math.cos(p), math.sin(y), math.cos(y), math.sin(r), math.cos(r)
    return np.array([[cp * cy, cp * sy, sp],
                     [sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp],
                     [-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp]])


def srgb_to_lin(c):
    c = np.asarray(c, float) / 255
    return np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)


def lin_to_srgb(c):
    c = np.clip(c, 0, 1)
    return np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055) * 255


def hex_rgb(h):
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


class Scene:
    def __init__(self):
        self.tris = []      # (3,3) world vertices
        self.norms = []
        self.cols = []
        self.signs = []
        self.lights = []

    def add(self, pos, size, hex_, shape=CUBE, rot=(0, 0, 0), origin=(0, 0, 0)):
        v, t, n = MESHES[shape]
        size = np.maximum(np.array(size, float), .05)
        R = rotation(*rot)
        wv = (v * size) @ R + np.array(pos, float) + np.array(origin, float)
        wn = (n / size) @ R
        wn /= np.linalg.norm(wn, axis=1, keepdims=True)
        self.tris.append(wv[t])
        self.norms.append(wn)
        self.cols.append(np.repeat(srgb_to_lin(hex_rgb(hex_))[None], len(t), axis=0))

    def sign(self, text, pos, height, hex_, yaw):
        self.signs.append((text, np.array(pos, float), height, hex_rgb(hex_), yaw))

    def light(self, pos, strength, radius, rgb):
        self.lights.append((np.array(pos, float), strength, radius, srgb_to_lin(rgb)))

    def pack(self):
        return np.concatenate(self.tris), np.concatenate(self.norms), np.concatenate(self.cols)


# ---------------------------------------------------------------------------
# Rough context copied from MotelSite.cpp, Office(), Room() and
# CleaningStations(). Only for previews.
# ---------------------------------------------------------------------------
# Room layout, as MotelPlan in Growth.h: four rooms, the drinks corner, then the wing's two rooms.
ROOMS, FIRST_ROOMS, PITCH, WING_GAP = 6, 4, 460., 320.


def room_y(i):
    return i * PITCH + (WING_GAP if i >= FIRST_ROOMS else 0)


NORTH_END = ROOMS * PITCH + WING_GAP
# How much further north the lot, fences and building reach than Room 104's end.
NORTH = NORTH_END - FIRST_ROOMS * PITCH


def context(sc):
    B = sc.add
    B((0, 0, -54), (90000, 90000, 80), "C39869")
    B((-880, 472.5 + NORTH / 2, -14), (2000, 3345 + NORTH, 24), "525660")
    B((-2200, 0, -12), (630, 50000, 12), "474852")
    for i in range(-20, 21):
        B((-2200, i * 480, -5), (9, 225, 1), "F7C064")
    for i in range(12):
        Y = -60 + i * 282
        B((-550, Y, -1), (512, 8, 1), "ECE3CA")
        if i < 11:
            B((-331, Y + 141, 6), (23, 166, 16), "ECA143")
    for Y in (-1130, 2090 + NORTH):
        B((-583, Y, 47), (2370, 18, 100), "91543F")
        B((-583, Y, 104), (2370, 24, 14), "F1C989")
        for i in range(11):
            B((-1755 + i * 235, Y, 55), (27, 27, 120), "704335")
    B((-1755, 471 + NORTH / 2, 40), (18, 3218 + NORTH, 88), "925941")
    B((590, 472.5 + NORTH / 2, 49), (20, 3265 + NORTH, 110), "925941")
    rng = random.Random(1728)
    for i in range(72):
        a = i * 2.39996
        d = rng.uniform(6800, 17400)
        h = rng.uniform(1200, 2450)
        B((d * math.cos(a), d * math.sin(a), -h * .19), (rng.uniform(3800, 8400), rng.uniform(3200, 5400), h * 1.95),
          "967F81" if d > 10500 else ("BC7351" if i % 2 else "B97254"), BALL, (0, a * 57, 0))
    for i in range(26):
        X, Y = rng.uniform(-1660, 500), (-1071 if i % 2 else 2028 + NORTH)
        H = rng.uniform(54, 220)
        B((X, Y, H * .38), (42, 48, H), "506E52", TUBE)
        B((X, Y, H * .88), (42, 48, 44), "658455", BALL)
    for Y in (-572, -414):
        B((-264, Y, 202), (17, 17, 420), "235259")
    B((-264, -493, 374), (38, 310, 208), "FBE2B1")
    B((-264, -493, 374), (41, 298, 194), "B93F29")
    sc.sign("LAST STOP", (-286, -493, 411), 47, "FFF5C8", 180)
    sc.sign("MOTEL", (-286, -493, 337), 72, "FFEEB3", 180)
    B((-264, -493, 227), (33, 226, 56), "164850")
    sc.sign("VACANCY", (-282, -493, 227), 33, "FFDF84", 180)
    B((160, 500 + NORTH / 2, -8), (774, 2700 + NORTH, 16), "CAB9A5")
    B((522, 500 + NORTH / 2, 146), (18, 2690 + NORTH, 292), "F0CF9C")
    B((248, 500 + NORTH / 2, 294), (572, 2730 + NORTH, 24), "E8C28F")
    B((-124, 500 + NORTH / 2, 269), (208, 2730 + NORTH, 14), "FFF0D0")
    B((-222, 500 + NORTH / 2, 280), (20, 2730 + NORTH, 45), "1D5557")
    B((-234, 500 + NORTH / 2, 268), (6, 2730 + NORTH, 8), "F7B451")
    for Y in (-827, 0, 460, 920, 1380, 1840, room_y(4), room_y(5), NORTH_END):
        B((-190, Y, 130), (14, 14, 265), "20565C")
        B((-190, Y, 26), (31, 31, 52), "DD9B63")
        B((257, Y, 145), (531, 14, 290), "F6DBB3")
    office(sc)
    for i in range(ROOMS):
        room(sc, i)
    sc.light((0, 0, 900), 0, 0, (0, 0, 0))


def office(sc):
    B = sc.add
    D = -100
    plaster = "CD7342"

    def wall(a, b, lo=0, hi=286):
        B((0, (a + b) / 2, (lo + hi) / 2), (16, b - a, hi - lo), plaster)

    def window(a, b):
        mid, w = (a + b) / 2, b - a
        wall(a, b, 0, 92)
        wall(a, b, 218, 286)
        B((0, mid, 155), (6, w, 126), "254859")
        for side in (-10, 10):
            B((side, mid, 92), (4, w, 6), "FFEECE")
            B((side, mid, 218), (4, w, 6), "FFEECE")
            for e in (a + 3, mid, b - 3):
                B((side, e, 155), (4, 6, 126), "FFEECE")
        for j in range(8):
            B((12, mid, 112 + j * 13), (2, w - 12, 4), "79A3A8")

    wall(-820, -760); window(-760, -540); wall(-540, -490); wall(-490, -270, 230, 286)
    wall(-270, -230); window(-230, -50); wall(-50, -6)
    B((-26, -380, 237), (20, 346, 52), "A83829")
    sc.sign("RECEPTION", (-37, -380, 236), 36, "FFF0C5", 180)
    B((-45, -380, 1), (89, 181, 2), "266369")
    B((250, -470, 1), (480, 560, 1), "7A4A3A")
    B((240, -217 + D, 50), (77, 316, 100), "955436")
    B((240, -217 + D, 103), (93, 332, 9), "472F28")
    B((194, -217 + D, 63), (5, 148, 45), "165959")
    pc = -137 + D
    B((231, pc, 139), (10, 77, 49), "233739")
    B((236.6, pc, 140), (1.2, 70, 42), "E9F3F1")
    B((235, pc, 112), (17, 18, 10), "233739")
    B((263, pc, 108.5), (17, 46, 2), "2A2D31")
    B((216, -230 + D, 109), (32, 56, 3), "FCEBC9")
    B((212, -310 + D, 113), (16, 16, 12), "FAB64F", BALL)
    B((450, -110 + D, 32), (36, 36, 64), "3B3A3D", TUBE)
    B((450, -110 + D, 66), (44, 44, 7), "B93F29", TUBE)
    B((507, -160 + D, 160), (8, 90, 70), "6B4130")
    B((504, -232 + D, 153), (14, 227, 121), "245D5F")
    sc.sign("LAST STOP", (495, -232 + D, 175), 33, "FFF2CB", 180)
    B((470, -660, 22), (70, 200, 44), "2F6E73")
    B((497, -660, 62), (18, 200, 50), "2F6E73")
    for Y in (-710, -610):
        B((460, Y, 48), (56, 92, 10), "3F8A8F")
    for Y in (-770, -550):
        B((470, Y, 40), (70, 18, 52), "245457")
    B((370, -660, 38), (56, 90, 4), "8A5634")
    for X in (350, 390):
        for Y in (-695, -625):
            B((X, Y, 18), (4, 4, 36), "5E3828")
    B((400, -790, 24), (36, 36, 48), "B5603C", TUBE)
    B((400, -790, 82), (58, 58, 70), "4F7A4C", BALL)
    S = -330
    B((119, -484 + S, 101), (184, 6, 199), "674332")
    for X in (29, 209):
        B((X, -463 + S, 98), (5, 53, 196), "744630")
    for Z in (3, 70, 136, 196):
        B((119, -463 + S, Z), (188, 54, 5), "BA7846")
    for X in (59, 119, 179):
        B((X, -460 + S, 42), (49, 41, 40), "CC8B4E")
        B((X, -460 + S, 108), (48, 38, 13), "FFF0D3")
    sc.light((119, -347 + S, 171), 360, 228, (255, 239, 214))
    sc.light((159, -240 + D, 214), 2200, 500, (255, 228, 183))
    sc.light((330, -640, 240), 1500, 480, (255, 228, 190))


def boards(sc, i):
    """The planks and card on a closed wing room, as BuildBoards in Wing.cpp."""
    Y = room_y(i)
    for pos, size, tilt in (((-21, 100, 158), (4, 148, 17), 7), ((-21, 100, 74), (4, 148, 17), -6),
                            ((-31, 310, 186), (4, 226, 17), -4), ((-31, 310, 122), (4, 226, 17), 5)):
        sc.add((pos[0], Y + pos[1], pos[2]), size, "8A5634", CUBE, (0, 0, tilt))
    sc.add((-10, Y + 100, 116), (1, 64, 42), "F2EBD8")
    sc.sign("CLOSED WING", (-11, Y + 100, 127), 7.5, "B23A26", 180)
    sc.sign("$600 TO OPEN", (-11, Y + 100, 114), 5.5, "2A1E12", 180)


def room(sc, i):
    B = sc.add
    Y = room_y(i)
    B((0, Y + 20, 143), (20, 38, 286), "EBBB8B")
    B((0, Y + 308, 143), (20, 294, 286), "EBBB8B")
    B((0, Y + 100, 256), (20, 124, 60), "E6B680")
    B((-13, Y + 100, 237), (6, 130, 34), "224C50")
    sc.sign(str(101 + i), (-17, Y + 100, 237), 28, "FFF3DE", 180)
    for e in (35, 165):
        B((-9, Y + e, 110), (11, 11, 220), "794434")
    B((-56, Y + 100, 1.4), (76, 117, 2), "8B5B41")
    B((-2, Y + 100, 110), (8, 122, 220), "1D8283")
    for X in (-7, 3):
        B((X, Y + 100, 143), (3, 86, 103), "236668")
        B((X, Y + 100, 48), (3, 86, 57), "236668")
        B((X, Y + 55, 105), (4, 11, 26), "F3B456")
    B((-13, Y + 310, 152), (9, 208, 134), "FFEECE")
    B((-19, Y + 310, 152), (5, 190, 118), "254859")
    for j in range(12):
        B((-23, Y + 310, 99 + j * 9.6), (5, 190, 4), "79A3A8")
    B((-19, Y + 310, 47), (26, 113, 58), "D3D1BE")
    B((-17, Y + 310, 237), (12, 190, 32), "173E43")
    B((249, Y + 230, .6), (486, 444, 1), "9B654A")
    B((253, Y + 275, 1.6), (283, 314, 1.2), "358182")
    for X in (124, 137, 373, 386):
        B((X, Y + 275, 2.4), (5, 308, .5), "EBC795")
    B((504, Y + 230, 142), (16, 444, 282), "366466")
    B((493, Y + 317, 75), (10, 208, 148), "7C4431")
    B((368, Y + 317, 22), (228, 178, 40), "583930")
    B((368, Y + 317, 55), (225, 180, 31), "CEC3AC")
    B((348, Y + 317, 72), (195, 187, 13), "FFF3D9")
    B((303, Y + 317, 73), (50, 189, 17), "D9743D")
    for o in (-44, 44):
        B((447, Y + 317 + o, 82), (52, 82, 22), "FFF3E2", BALL)
    B((457, Y + 173, 36), (69, 79, 69), "B87547")
    B((457, Y + 173, 73), (77, 85, 6), "603829")
    for Z in (22, 53):
        B((421, Y + 173, Z), (3, 72, 27), "975431")
    B((457, Y + 173, 79), (30, 30, 6), "DEA751", TUBE)
    B((457, Y + 173, 103), (7, 7, 46), "A66C2C", TUBE)
    B((457, Y + 173, 131), (42, 42, 34), "BBBBA4", TUBE)
    B((491, Y + 317, 209), (7, 136, 87), "603733")
    B((486, Y + 317, 209), (4, 126, 78), "F0AE6A")
    B((483, Y + 332, 217), (3, 38, 38), "FFE49B", BALL)
    B((481, Y + 317, 189), (4, 126, 36), "BF613E")
    B((24, Y + 320, 152), (10, 152, 90), "302F32")
    B((30, Y + 320, 152), (3, 145, 83), "1B2930")
    B((19, Y + 215, 144), (9, 48, 68), "DA7E37")
    B((25, Y + 215, 142), (4, 40, 54), "FFF1CC")
    B((148, Y + 412, 27), (48, 48, 51), "32474C", TUBE)
    B((148, Y + 412, 53), (51, 51, 6), "192E33", TUBE)
    B((464, Y + 68, 45), (59, 116, 88), "95583B")
    B((461, Y + 68, 91), (68, 122, 8), "F7E7C8")
    B((492, Y + 68, 161), (6, 121, 132), "C18B57")
    B((488, Y + 68, 164), (4, 108, 109), "87B6BA")
    B((457, Y + 68, 96), (45, 73, 8), "FFF6DF", BALL)
    B((340, Y + 11, 136), (132, 9, 111), "1D5155")
    for Z in (88, 147, 191):
        B((340, Y + 28, Z), (139, 45, 6), "C98954")
    B((340, Y + 52, 177), (133, 5, 26), "235357")
    for j in range(3):
        B((310, Y + 28, 99 + j * 14), (57, 39, 13), "A1CFC1" if j == 1 else "FFF1DA")
    for X in (-11, 11):
        B((372 + X, Y + 28, 107), (16, 16, 31), "40AEA7" if X < 0 else "F2AE59", TUBE)
    sc.light((225, Y + 236, 240), 1150, 495, (255, 225, 201))
    sc.light((408, Y + 76, 192), 440, 226, (255, 240, 207))


def dressing(sc, rooms, grounds):
    for p in grounds.pieces:
        sc.add(p["pos"], p["size"], p["hex"], p["shape"], p["rot"])
    for l in grounds.lights:
        sc.light(l["pos"], l["strength"], l["radius"], l["rgb"])
    for t in grounds.signs:
        sc.sign(t["text"], t["pos"], t["height"], t["hex"], t["yaw"])
    for i in range(ROOMS):
        shift = np.array((0, room_y(i), 0))
        for p in rooms.pieces:
            if p["only"] in (-1, i):
                origin = shift + (np.array((-2, 100, 0)) if p["parent"] == 1 else 0)
                sc.add(p["pos"], p["size"], p["hex"], p["shape"], p["rot"], origin)
        for l in rooms.lights:
            if l["only"] in (-1, i):
                sc.light(np.array(l["pos"]) + shift, l["strength"], l["radius"], l["rgb"])
        for t in rooms.signs:
            if t["only"] in (-1, i):
                sc.sign(t["text"], np.array(t["pos"]) + shift, t["height"], t["hex"], t["yaw"])


# ---------------------------------------------------------------------------
# Renderer.
# ---------------------------------------------------------------------------
SUN_DIR = None


def sun_vector():
    p, y = math.radians(-29), math.radians(37)
    fwd = np.array((math.cos(p) * math.cos(y), math.cos(p) * math.sin(y), math.sin(p)))
    return -fwd


def shade(tris, norms, cols, lights, eye, interior):
    cen = tris.mean(axis=1)
    to_eye = eye - cen
    n = np.where((np.sum(norms * to_eye, axis=1) < 0)[:, None], -norms, norms)
    if interior:
        lit = np.full((len(tris), 3), .16)
    else:
        L = sun_vector()
        sky = .42 + .18 * n[:, 2:3]
        lit = sky * np.array((.86, .92, 1.0)) + 1.15 * np.clip(n @ L, 0, None)[:, None] * np.array((1.0, .9, .74))
    for pos, strength, radius, rgb in lights:
        if strength <= 0:
            continue
        d = pos - cen
        dist = np.linalg.norm(d, axis=1)
        att = np.clip(1 - (dist / radius) ** 2, 0, 1) ** 2
        lam = np.clip(np.sum(n * d, axis=1) / np.maximum(dist, 1), 0, 1)
        lit += (strength / 900. * att * (.35 + .65 * lam))[:, None] * (rgb / max(rgb.max(), 1e-6))
    return cols * lit


def render(sc, eye, target, path, size=(1280, 800), fov=70, interior=False, ss=2):
    W, H = size[0] * ss, size[1] * ss
    eye, target = np.array(eye, float), np.array(target, float)
    f = target - eye
    f /= np.linalg.norm(f)
    r = np.cross((0, 0, 1), f)
    r /= np.linalg.norm(r)
    u = np.cross(f, r)
    focal = (W / 2) / math.tan(math.radians(fov) / 2)
    tris, norms, cols = sc.pack()
    rgb = shade(tris, norms, cols, sc.lights, eye, interior)
    rel = tris - eye
    cam = np.stack([rel @ r, rel @ u, rel @ f], axis=-1)
    near = 4.0
    # Backface cull and drop triangles entirely behind the camera.
    cen = tris.mean(axis=1)
    facing = np.sum(norms * (eye - cen), axis=1) > -1e-6
    keep = facing & (cam[:, :, 2].max(axis=1) > near)
    cam, rgb = cam[keep], rgb[keep]

    def project(p):
        return np.stack([W / 2 + p[..., 0] / p[..., 2] * focal, H / 2 - p[..., 1] / p[..., 2] * focal, 1 / p[..., 2]], -1)

    if interior:
        img = np.tile(srgb_to_lin((40, 34, 30)), (H, W, 1))
    else:
        t = np.linspace(0, 1, H)[:, None, None]
        img = (srgb_to_lin((120, 170, 205)) * (1 - t) + srgb_to_lin((245, 214, 170)) * t) * np.ones((H, W, 3))
    zbuf = np.zeros((H, W))
    fog_col = srgb_to_lin((236, 210, 176))

    def raster(p3, col):
        xs, ys = p3[:, 0], p3[:, 1]
        x0, x1 = max(int(math.floor(xs.min())), 0), min(int(math.ceil(xs.max())), W - 1)
        y0, y1 = max(int(math.floor(ys.min())), 0), min(int(math.ceil(ys.max())), H - 1)
        if x0 > x1 or y0 > y1:
            return
        (ax, ay, az), (bx, by, bz), (cx, cy, cz) = p3
        area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax)
        if abs(area) < 1e-9:
            return
        gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + .5, np.arange(y0, y1 + 1) + .5)
        w0 = ((bx - gx) * (cy - gy) - (by - gy) * (cx - gx)) / area
        w1 = ((cx - gx) * (ay - gy) - (cy - gy) * (ax - gx)) / area
        w2 = 1 - w0 - w1
        inside = (w0 >= -1e-7) & (w1 >= -1e-7) & (w2 >= -1e-7)
        if not inside.any():
            return
        z = w0 * az + w1 * bz + w2 * cz
        sub = zbuf[y0:y1 + 1, x0:x1 + 1]
        hit = inside & (z > sub)
        sub[hit] = z[hit]
        if interior:
            img[y0:y1 + 1, x0:x1 + 1][hit] = col
        else:
            fog = np.clip((1 / z[hit] - 2600) / 30000, 0, .75)[:, None]
            img[y0:y1 + 1, x0:x1 + 1][hit] = col * (1 - fog) + fog_col * fog

    for tri, col in zip(cam, rgb):
        zs = tri[:, 2]
        if zs.min() > near:
            raster(project(tri), col)
            continue
        poly = []
        for k in range(3):
            a, b = tri[k], tri[(k + 1) % 3]
            if a[2] > near:
                poly.append(a)
            if (a[2] > near) != (b[2] > near):
                t = (near - a[2]) / (b[2] - a[2])
                poly.append(a + (b - a) * t)
        for k in range(1, len(poly) - 1):
            raster(project(np.array([poly[0], poly[k], poly[k + 1]])), col)

    out = Image.fromarray(lin_to_srgb(img).astype(np.uint8))
    draw = ImageDraw.Draw(out)
    for text, pos, height, col, yaw in sc.signs:
        facing = np.array((math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), 0))
        if np.dot(facing, eye - pos) <= 0:
            continue
        rel = pos - eye
        c = np.array((rel @ r, rel @ u, rel @ f))
        if c[2] < near:
            continue
        sx, sy = W / 2 + c[0] / c[2] * focal, H / 2 - c[1] / c[2] * focal
        px = height / c[2] * focal
        if px < 6 or not (0 <= sx < W and 0 <= sy < H):
            continue
        if zbuf[int(sy), int(sx)] > 1 / c[2] * 1.02:
            continue
        font = ImageFont.load_default(size=max(int(px * 0.9), 6))
        draw.text((sx, sy), text, fill=col, font=font, anchor="mm")
    out = out.resize(size, Image.LANCZOS)
    out.save(path)
    print("Rendered", path)


VIEWS = [
    ("room-101-from-door.png", (40, 120, 165), (420, 330, 70), True),
    ("room-103-toward-tv.png", (430, 920 + 420, 175), (40, 920 + 280, 80), True),
    ("lobby.png", (60, -620, 170), (480, -320, 120), True),
    ("lobby-desk-side.png", (420, -700, 175), (150, -40, 140), True),
    ("front-of-motel.png", (-1250, 1150, 240), (-150, 700, 90), False),
    ("ice-and-drinks.png", (-260, 2160, 175), (160, 1880, 100), False),
    ("lobby-entrance.png", (-560, -300, 175), (-20, -180, 100), False),
    ("guest-car.png", (-1150, 1950, 230), (-520, 1450, 70), False),
    ("guest-car-front.png", (-150, 1250, 190), (-560, 1500, 70), False),
    ("closed-wing.png", (-620, 2250, 200), (0, 2600, 120), False),
    ("wing-and-drinks-corner.png", (-900, 1500, 260), (60, 2350, 110), False),
]


def render_all(rooms, grounds, out_dir, views=None):
    os.makedirs(out_dir, exist_ok=True)
    sc = Scene()
    context(sc)
    dressing(sc, rooms, grounds)
    # The previews show the wing as a new game has it: boarded up.
    for i in range(FIRST_ROOMS, ROOMS):
        boards(sc, i)
    for name, eye, target, interior in VIEWS:
        if views and name not in views:
            continue
        render(sc, eye, target, os.path.join(out_dir, name), interior=interior)
