"""Lived-in dressing for Last Stop Motel.

This script is the source for every dressing prop. It writes
Source/LastStopMotel/DressingData.h, which AMotelSite::Dressing() reads to
place the pieces with the same cube, cylinder and sphere shapes the rest of
the motel uses. Change a prop here, then run:

    python Tools/Art/motel_dressing.py            # rewrite DressingData.h
    python Tools/Art/motel_dressing.py --preview DIR   # also render preview PNGs

The previews need numpy and Pillow. Writing the header needs nothing extra.

Coordinates match MotelSite.cpp: centimetres, X points into the building
(the front faces -X), Y runs along the walkway from the office towards
Room 104, Z is up. Guest room pieces are relative to the room's own corner,
so Y = 460 * room is added for each room. Every size is the full size of the
shape, as in AMotelSite::Box().
"""
import argparse
import math
import os
import random

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
HEADER = os.path.join(ROOT, "Source", "LastStopMotel", "DressingData.h")

CUBE, TUBE, BALL = 0, 1, 2
# Where a piece hangs: on the motel itself, or on a guest room's sliding door.
SITE, DOOR = 0, 1


class Set:
    """A list of pieces, lights and signs that share one coordinate frame."""

    def __init__(self):
        self.pieces = []
        self.lights = []
        self.signs = []

    def add(self, pos, size, hex_, shape=CUBE, rot=(0, 0, 0), solid=False, only=-1, parent=SITE):
        flat = min(size) < 1.5
        self.pieces.append(dict(pos=tuple(pos), size=tuple(size), hex=hex_.upper(), shape=shape,
                                rot=tuple(rot), solid=solid, shadow=not flat, only=only, parent=parent))

    def box(self, pos, size, hex_, **kw):
        self.add(pos, size, hex_, CUBE, **kw)

    def tube(self, pos, size, hex_, **kw):
        self.add(pos, size, hex_, TUBE, **kw)

    def ball(self, pos, size, hex_, **kw):
        self.add(pos, size, hex_, BALL, **kw)

    def light(self, pos, strength, radius, rgb, only=-1):
        self.lights.append(dict(pos=tuple(pos), strength=strength, radius=radius, rgb=rgb, only=only))

    def sign(self, text, pos, height, hex_, yaw, only=-1):
        self.signs.append(dict(text=text, pos=tuple(pos), height=height, hex=hex_.upper(), yaw=yaw, only=only))


# ---------------------------------------------------------------------------
# Guest rooms. Inside faces: front wall x 10, back wall x 496, side walls
# y 7 and y 453, carpet top z 1.1, rug top z 2.2, ceiling z 282.
# Kept clear for play: the doorway (y 35-165), the towel shelf, vanity,
# nightstand lamp, bed, bin and the floor spots where trash appears.
# ---------------------------------------------------------------------------
def guest_rooms():
    s = Set()
    wood, trim = "6B4130", "24403F"

    # Baseboards, a chair rail and a darker wainscot on both side walls.
    s.box((494.5, 230, 5.5), (3, 446, 9), trim)
    s.box((11.5, 21, 5.5), (3, 28, 9), trim)
    s.box((11.5, 309, 5.5), (3, 288, 9), trim)
    for wall, inward in ((7, 1), (453, -1)):
        y = wall + inward * 0.6
        s.box((253, y, 51), (486, 1.2, 82), "E2C092")
        s.box((253, wall + inward * 1.5, 5.5), (486, 3, 9), trim)
        s.box((253, wall + inward * 1.6, 93), (486, 3.2, 5), wood)
        for i in range(8):
            s.box((40 + i * 60, wall + inward * 1.5, 51), (2.2, 1.2, 80), "D4B184")

    # Ceiling light and smoke alarm.
    s.tube((225, 236, 280.5), (46, 46, 3), "C9A46A")
    s.ball((225, 236, 279), (40, 40, 9), "FFF4DC")
    s.tube((120, 300, 280.5), (13, 13, 3), "F2F0E6")
    s.ball((124, 300, 278.8), (1.6, 1.6, 1.6), "D2402C")
    # A brown water mark on the ceiling of rooms 102 and 104.
    for room, (x, y) in ((1, (405, 385)), (3, (95, 410))):
        s.tube((x, y, 281.8), (78, 58, 0.3), "D2A874", only=room)
        s.tube((x + 6, y - 4, 281.65), (52, 36, 0.3), "BB8B5A", only=room)

    # Low dresser under the wall TV, with drawers facing the room.
    s.box((43, 320, 37), (46, 136, 74), "7C4A33")
    s.box((43, 320, 75.5), (52, 142, 3), "5B3626")
    for y in (286, 354):
        for z in (21, 53):
            s.box((66.6, y, z), (1.2, 62, 27), "8F5A3D")
            s.ball((68, y, z + 6), (3.5, 3.5, 3.5), "E2B57C")
    # Ice bucket, cups on a tray, an ashtray and a matchbook.
    s.tube((40, 272, 87), (21, 21, 20), "B9C4C2")
    s.tube((40, 272, 97.5), (22, 22, 2), "8E9B99")
    s.ball((40, 272, 99), (7, 7, 4), "8E9B99")
    s.box((44, 300, 77.6), (26, 30, 1.2), "1D5557")
    for y in (293, 307):
        s.tube((44, y, 83.5), (7, 7, 11), "F7F3E8")
    s.tube((46, 366, 78.3), (14, 14, 3), "AFC3C3")
    s.tube((46, 366, 79.6), (9, 9, 1), "4A4F52")
    s.box((54, 348, 77.6), (5, 7, 1.2), "B93F29")
    # Room 101 keeps a paperback on the dresser.
    s.box((34, 340, 78.2), (14, 10, 2.4), "D9743D", rot=(0, 14, 0), only=0)

    # Vinyl chair in the corner by the window.
    s.box((65, 426, 45), (46, 44, 6), "2F6E73")
    s.box((65, 448, 74), (46, 5, 46), "2F6E73", rot=(0, 0, -6))
    for x in (46, 84):
        for y in (408, 444):
            s.tube((x, y, 21), (3, 3, 42), "9AA7A6")
    s.box((70, 424, 49), (24, 30, 2), "E8E1CF", rot=(0, 20, 0), only=2)  # folded newspaper

    # Luggage rack at the foot of the bed.
    for y in (414, 446):
        s.box((215, y, 44), (60, 4, 3), wood)
        for x in (192, 238):
            s.box((x, y, 22), (3, 3, 44), wood, rot=(0, 0, 0))
    for x in (198, 215, 232):
        s.box((x, 430, 45.8), (7, 34, 1), "1D5557")

    # Coat hooks by the door with two wire hangers.
    s.box((100, 9, 178), (74, 3, 7), wood)
    for x in (72, 100, 128):
        s.ball((x, 12, 175), (3.5, 3.5, 3.5), "D9A13B")
    for x in (72, 128):
        s.box((x, 12, 167), (0.8, 0.8, 9), "AFB8B8")
        s.box((x - 9, 12, 160), (21, 0.8, 0.8), "AFB8B8", rot=(-26, 0, 0))
        s.box((x + 9, 12, 160), (21, 0.8, 0.8), "AFB8B8", rot=(26, 0, 0))
        s.box((x, 12, 155), (36, 0.8, 0.8), "AFB8B8")

    # Thermostat on the side wall near the door.
    s.box((40, 8.5, 150), (9, 3, 12), "EFE9DC")
    s.box((40, 10.2, 152), (5, 0.6, 3), "3E6F6A")

    # Phone and notepad on the nightstand.
    s.box((437, 199, 79), (16, 18, 6), "A83829")
    s.box((437, 199, 83.5), (6, 20, 3), "A83829")
    for y in (190, 208):
        s.ball((437, y, 83.5), (7, 5, 5), "A83829")
    s.box((471, 204, 76.4), (9, 12, 0.8), "FFF8E6")
    s.box((471, 204, 77), (1, 9, 1), "1D5557", rot=(0, 30, 0))

    # Worn carpet along the walk from the door, and old spills.
    s.tube((70, 100, 1.25), (90, 70, 0.2), "AB7657")
    s.tube((160, 165, 2.35), (95, 80, 0.2), "3E8C8C")
    s.tube((236, 332, 2.35), (18, 14, 0.2), "2C5F60", only=0)
    s.tube((236, 332, 2.4), (11, 8, 0.2), "264F50", only=0)
    s.tube((92, 300, 1.25), (24, 17, 0.2), "7E4E39", only=1)
    s.tube((300, 140, 2.35), (14, 22, 0.2), "2C5F60", only=2)
    s.tube((205, 220, 2.35), (9, 7, 0.2), "2C5F60", only=3)

    # A small framed print on the side wall, a different scene in each room.
    s.box((190, 451.5, 166), (62, 3, 46), "603733")
    scenes = [
        ("F2B880", "B6653E", ("ball", (176, 154), (11, 11), "FFE49B")),   # 101 sunset
        ("8FC1C7", "A65840", ("mesa", (202, 160), (24, 12), "8C4A36")),   # 102 mesa
        ("2D4A63", "5E3A33", ("ball", (205, 180), (7, 7), "F5E7B8")),     # 103 night and moon
        ("E9C98F", "C27C4F", ("cactus", (180, 162), (5, 22), "3F6B4A")),  # 104 cactus
    ]
    for room, (sky, ground, (kind, (x, z), (w, h), accent)) in enumerate(scenes):
        s.box((190, 449.7, 173), (54, 0.6, 22), sky, only=room)
        s.box((190, 449.7, 155), (54, 0.6, 16), ground, only=room)
        if kind == "ball":
            s.ball((x, 449.1, z), (w, 0.6, h), accent, only=room)
        elif kind == "mesa":
            s.box((x, 449.2, z), (w, 0.6, h), accent, only=room)
            s.box((x - 2, 449.1, z + 7), (w * 0.6, 0.6, 3), accent, only=room)
        else:
            s.box((x, 449.1, z), (w, 0.6, h), accent, only=room)
            s.box((x - 5, 449.1, z + 2), (6, 0.6, 3), accent, only=room)
            s.box((x - 7, 449.1, z + 6), (3, 0.6, 9), accent, only=room)

    # Fire exit card on the inside of each door. These move with the door.
    s.box((7, 12, 150), (1, 22, 17), "FFF8E6", parent=DOOR)
    s.box((7.2, 12, 156), (1, 22, 4), "C4402F", parent=DOOR)
    s.box((7.3, 12, 147), (1, 14, 6), "8C9A98", parent=DOOR)
    return s


# ---------------------------------------------------------------------------
# Lobby, walkway and grounds (absolute coordinates).
# ---------------------------------------------------------------------------
def site():
    s = Set()
    wood = "6B4130"

    # Lobby: wall clock and notice board on the wall shared with Room 101.
    s.tube((262, -9.5, 226), (40, 40, 3), "1D5557", rot=(0, 0, 90))
    s.tube((262, -11.2, 226), (35, 35, 1), "F7F1E1", rot=(0, 0, 90))
    for dx, dz in ((0, 14), (0, -14), (14, 0), (-14, 0)):
        s.box((262 + dx, -12, 226 + dz), (1.5, 0.6, 1.5), "2A2D31")
    s.box((262, -12.4, 233), (1.6, 0.6, 14), "2A2D31")
    s.box((257, -12.4, 226), (10, 0.6, 2.2), "2A2D31")
    s.ball((262, -12.8, 226), (2.5, 1, 2.5), "B93F29")

    s.box((128, -9, 160), (84, 3, 58), "8A5634")
    s.box((128, -10.8, 160), (76, 1, 50), "C99A62")
    notes = [((102, 170), (16, 20), "FFF8E6", 4), ((122, 172), (14, 14), "F7D46B", -6),
             ((147, 168), (18, 24), "E9F3F1", 2), ((112, 147), (22, 14), "F2A07B", -3),
             ((140, 146), (16, 18), "B9DDD2", 7), ((156, 150), (9, 12), "FFF8E6", -10)]
    for (x, z), (w, h), col, tilt in notes:
        s.box((x, -11.6, z), (w, 0.6, h), col, rot=(tilt, 0, 0))
        s.ball((x, -12.1, z + h / 2 - 2), (1.8, 1.2, 1.8), "C4402F" if tilt > 0 else "278C9A")
    s.box((147, -12, 172), (12, 0.4, 1), "6C7061")
    s.box((147, -12, 166), (12, 0.4, 1), "6C7061")

    # Brochure rack beside the entrance.
    s.box((10, -515, 70), (3, 40, 130), wood)
    for i, z in enumerate((42, 78, 114)):
        s.box((19, -515, z - 10), (16, 40, 2), wood)
        s.box((26, -515, z - 5), (2, 40, 10), wood)
        for j, col in enumerate(("D9743D", "278C9A", "F7B451") if i % 2 == 0 else ("52826C", "C26C3B", "F0AE6A")):
            s.box((19, -530 + j * 15, z + 2), (2, 12, 20), col, rot=(-12, 0, 0))
    s.tube((22, -515, 4), (24, 30, 8), "2A2D31")

    # Free coffee on a small table at the back wall.
    s.box((490, -495, 76), (40, 80, 3), "5B3626")
    for x in (474, 506):
        for y in (-530, -460):
            s.tube((x, y, 37), (3, 3, 74), "2A2D31")
    s.box((496, -515, 79.5), (22, 20, 4), "2A2D31")
    s.box((502, -515, 97), (10, 20, 32), "2A2D31")
    s.box((493, -515, 111), (22, 20, 6), "2A2D31")
    s.tube((490, -515, 90), (13, 13, 15), "6E4A34")
    s.tube((490, -515, 98.2), (13.5, 13.5, 1.5), "2A2D31")
    for y in (-480, -470):
        s.tube((488, y, 85), (8, 8, 14), "F7F3E8")
    s.box((485, -455, 80.5), (12, 10, 6), "D9743D")
    s.box((511.5, -495, 124), (2, 54, 15), "1D5557")
    s.sign("FREE COFFEE", (510, -495, 124), 7, "FFF1CA", 180)

    # Wall calendar beside the key board, mug on the counter.
    s.box((512, -120, 165), (1.5, 32, 44), "FFF8E6")
    s.box((511.2, -120, 179), (1, 30, 14), "D9743D")
    for r in range(4):
        s.box((511.1, -120, 165 - r * 6), (0.6, 28, 0.6), "B7B2A4")
    s.tube((266, -175, 113), (9, 9, 11), "F7F3E8")
    s.box((266, -169.5, 114), (3, 3, 6), "F7F3E8")
    s.tube((266, -175, 118.2), (7.5, 7.5, 0.6), "4A2F22")

    # Magazines on the waiting corner table.
    for i, (col, yaw) in enumerate((("278C9A", 8), ("F7B451", -14), ("C26C3B", 22))):
        s.box((362 + i * 6, -680 + i * 20, 40.5 + i * 0.7), (20, 26, 0.7), col, rot=(0, yaw, 0))

    # Ceiling fan over the lobby.
    s.tube((300, -470, 275), (3, 3, 14), "2A2D31")
    s.tube((300, -470, 266), (17, 17, 8), wood)
    for yaw in (20, 110, 200, 290):
        a = math.radians(yaw)
        s.box((300 + 40 * math.cos(a), -470 + 40 * math.sin(a), 265), (62, 13, 1.2), "8A5634", rot=(0, yaw, 0))

    # Neon OPEN sign in the lobby window.
    s.box((-5, -183, 172), (1, 64, 30), "2B2430")
    for z in (158, 186):
        s.box((-6, -183, z), (1, 60, 1.4), "FF6F91")
    for y in (-213, -153):
        s.box((-6, y, 172), (1, 1.4, 28), "FF6F91")
    s.sign("OPEN", (-6.8, -183, 172), 17, "FF8FA8", 180)
    s.light((-40, -183, 172), 90, 160, (255, 110, 150))

    # Out front of the lobby: cactus pot, newspaper box, bench and ashtray.
    s.tube((-38, -250, 18), (34, 34, 36), "B5603C")
    s.tube((-38, -250, 35), (36, 36, 3), "9B4E32")
    s.tube((-38, -250, 70), (15, 15, 70), "5E8C5A")
    s.ball((-38, -250, 105), (15, 15, 12), "6E9C66")
    for side in (-1, 1):
        s.tube((-38, -250 + side * 13, 76 + side * 6), (9, 9, 11), "5E8C5A", rot=(0, 0, 90))
        s.tube((-38, -250 + side * 18, 88 + side * 6), (9, 9, 22), "5E8C5A")
    s.box((-35, -205, 50), (36, 34, 100), "2A5D8F")
    s.box((-53.5, -205, 72), (1, 26, 24), "C9D1CF")
    s.box((-54, -205, 72), (0.6, 22, 18), "E8E1CF")
    s.box((-35, -205, 101), (38, 36, 3), "21486F")
    s.sign("NEWS", (-54.5, -205, 90), 7, "FFF1CA", 180)
    for x in (-62, -28):
        for y in (-160, -90):
            s.box((x, y, 21), (4, 4, 42), "2A2D31")
    s.box((-45, -125, 44), (40, 90, 4), "C98954")
    for k in range(3):
        s.box((-27, -125, 58 + k * 10), (2, 90, 6), "C98954")
    for y in (-160, -90):
        s.box((-26, y, 66), (3, 3, 44), "2A2D31")
    s.tube((-35, -40, 36), (22, 22, 72), "9AA7A6")
    s.tube((-35, -40, 73), (24, 24, 3), "C9D1CF")
    s.box((-35, -40, 75), (8, 2, 1), "E8E1CF", rot=(0, 30, 0))

    # Payphone on the outside of the office end wall.
    s.box((140, -840, 150), (34, 10, 56), "9AA7A6", solid=True)
    s.box((140, -846, 158), (24, 2, 22), "C9D1CF")
    for r in range(4):
        for c in range(3):
            s.box((134 + c * 6, -847.4, 164 - r * 5), (3.5, 1, 3.5), "2A2D31")
    s.box((156, -847, 150), (5, 5, 26), "2A2D31")
    s.box((156, -848, 133), (1.2, 1.2, 10), "2A2D31")
    s.box((140, -852, 188), (46, 30, 6), "1D5557")
    s.box((140, -852, 186), (46, 30, 2), "F7B451")
    s.sign("PHONE", (140, -867.5, 188), 5.5, "FFF1CA", -90)
    s.box((140, -846, 117), (32, 22, 3), "9AA7A6")

    # Ice and cold drinks at the far end, past Room 104.
    # The pad stands a little proud of the building slab, which now runs under the drinks corner to the wing.
    s.box((165, 1911, -6.6), (330, 128, 14), "BDB09D", solid=True)
    s.box((95, 1885, 90), (86, 74, 180), "B93F29", solid=True)
    s.box((80, 1922.6, 105), (52, 1, 110), "FFE3B8")
    for r in range(4):
        s.box((80, 1923.3, 70 + r * 24), (46, 0.6, 2), "C26C3B")
    s.box((122, 1922.8, 120), (12, 1, 46), "2A2D31")
    for r in range(5):
        s.box((122, 1923.6, 136 - r * 8), (7, 0.6, 4), "F7B451")
    s.box((95, 1922.8, 26), (60, 1, 16), "1A1A1A")
    s.sign("COLD DRINKS", (85, 1924, 166), 11, "FFF1CA", 90)
    s.light((95, 1960, 120), 200, 220, (255, 220, 200))
    s.box((205, 1883, 75), (84, 70, 150), "D9DEDB", solid=True)
    s.box((205, 1918.6, 62), (64, 1, 66), "A6B7B8")
    s.box((205, 1919.4, 92), (20, 1, 4), "2A2D31")
    s.box((205, 1918.8, 128), (70, 1, 30), "1D5557")
    s.sign("ICE", (205, 1919.6, 128), 22, "E9F3F1", 90)
    s.box((290, 1880, 33), (40, 40, 66), "4F7A4C", solid=True)
    s.box((290, 1880, 67), (44, 44, 4), "3B5F3A")
    # No awning of its own any more: the building's roof covers the corner on its way to the wing.
    s.light((150, 1930, 225), 320, 300, (230, 240, 255))

    # Plastic chairs and a standing ashtray along the walkway.
    for room in (0, 2):
        y = room * 460 + 430
        s.box((-42, y, 40), (40, 40, 4), "E8E1CF")
        s.box((-24, y, 66), (4, 40, 50), "E8E1CF", rot=(-8, 0, 0))
        for dx in (-17, 15):
            for dy in (-17, 17):
                s.box((-42 + dx, y + dy, 19), (3, 3, 38), "D6CFBC")
    s.tube((-30, 460 + 190, 40), (20, 20, 80), "9AA7A6")
    s.tube((-30, 460 + 190, 81), (24, 24, 3), "C9D1CF")

    # Parking lot: oil drips in each stall, cracks and drifted sand.
    rng = random.Random(4417)
    for i in range(7):
        y = 81 + i * 282
        for k in range(rng.choice((1, 2, 2))):
            sx, sy = rng.uniform(40, 75), rng.uniform(30, 52)
            s.tube((rng.uniform(-430, -370), y + rng.uniform(-40, 40), -1.75), (sx, sy, 0.4),
                   "3C3E46" if k == 0 else "44464F", rot=(0, rng.uniform(0, 180), 0))
    for c in range(9):
        x, y = rng.uniform(-1650, -700), rng.uniform(-1000, 1950)
        yaw = rng.uniform(0, 180)
        for seg in range(rng.randint(3, 6)):
            length = rng.uniform(40, 110)
            a = math.radians(yaw)
            cx, cy = x + math.cos(a) * length / 2, y + math.sin(a) * length / 2
            s.box((cx, cy, -1.8), (length, 1.6, 0.4), "40424B", rot=(0, yaw, 0))
            x, y = x + math.cos(a) * length, y + math.sin(a) * length
            yaw += rng.uniform(-40, 40)
    for (x, y, w, d) in ((-1500, -1080, 520, 90), (-900, -1095, 380, 60), (-1300, 3280, 600, 100),
                         (-600, 3300, 300, 60), (-1830, 500, 80, 900)):
        s.tube((x, y, -1.7), (w, d, 0.5), "B39674")
        s.tube((x + w * 0.1, y, -1.6), (w * 0.6, d * 0.55, 0.5), "C2A37E")

    # A guest's dusty station wagon in front of Room 104.
    car_x, car_y = -570, 1491
    paint, dust = "C9A44A", "B9A47A"
    s.box((car_x, car_y, 55), (460, 182, 56), paint, solid=True)
    s.box((car_x - 40, car_y, 106), (300, 166, 50), paint, solid=True)
    s.box((car_x - 40, car_y, 132.5), (296, 164, 3), "B8933C")
    for side in (-1, 1):
        y = car_y + side * 83.6
        for x, w in ((-722, 62), (-645, 70), (-568, 66), (-499, 48)):
            s.box((x, y, 108), (w, 1, 32), "2B3A44")
        s.box((car_x, car_y + side * 91.4, 38), (452, 1, 10), dust)
        s.box((car_x - 40, car_y + side * 91.6, 70), (420, 1, 4), "8F7334")
        for wx in (-420, -715):
            s.tube((wx, car_y + side * 84, 32), (64, 64, 24), "1E1F23", rot=(0, 0, 90))
            s.tube((wx, car_y + side * 96.5, 32), (34, 34, 1), "C9D1CF", rot=(0, 0, 90))
    s.box((car_x + 110.6, car_y, 108), (1, 150, 38), "2B3A44")
    s.box((car_x - 190.6, car_y, 108), (1, 150, 36), "2B3A44")
    s.box((car_x + 233, car_y, 40), (8, 190, 14), "C9D1CF")
    s.box((car_x - 233, car_y, 40), (8, 190, 14), "C9D1CF")
    s.box((car_x + 230.5, car_y, 60), (1, 110, 14), "5B5F63")
    for side in (-1, 1):
        s.ball((car_x + 230, car_y + side * 68, 62), (6, 20, 20), "FFF3C4")
        s.box((car_x - 230.5, car_y + side * 72, 62), (1, 22, 12), "B32A1E")
    s.tube((car_x - 150, car_y + 80, 58), (26, 1, 18), "8A4A2E", rot=(0, 0, 90))
    for y in (car_y - 60, car_y + 60):
        s.box((car_x - 40, y, 138), (230, 4, 4), "5B5F63")
    s.box((car_x - 50, car_y, 150), (110, 80, 22), "7C4A33")
    s.box((car_x - 50, car_y, 161.5), (110, 3, 1), "D9A13B")

    # Tumbleweeds caught on the fences. The north fence stands past the wing (Rooms 105 and 106).
    for (x, y, size) in ((-1640, -1100, 55), (-420, 3302, 45), (480, -1102, 38)):
        for dx, dy, dz, k in ((0, 0, 0, 1), (size * 0.25, 4, size * 0.1, 0.75), (-size * 0.2, -6, size * 0.15, 0.7)):
            s.ball((x + dx, y + dy, size * 0.45 + dz), (size * k, size * k * 0.9, size * k * 0.85), "A7895D")
    return s


# ---------------------------------------------------------------------------
# Header output.
# ---------------------------------------------------------------------------
def fmt(v):
    if abs(v - round(v)) < 1e-6:
        return "%d.f" % round(v)
    return ("%.3f" % v).rstrip("0") + "f"


def piece_row(p):
    (x, y, z), (sx, sy, sz), (pi, ya, ro) = p["pos"], p["size"], p["rot"]
    nums = ",".join(fmt(v) for v in (x, y, z, sx, sy, sz, pi, ya, ro))
    return "        {%s,TEXT(\"%s\"),%d,%d,%s,%s,%d}," % (
        nums, p["hex"], p["shape"], p["parent"], "true" if p["solid"] else "false",
        "true" if p["shadow"] else "false", p["only"])


def light_row(l):
    (x, y, z), (r, g, b) = l["pos"], l["rgb"]
    return "        {%s,%s,%s,%s,%s,%d,%d,%d,%d}," % (fmt(x), fmt(y), fmt(z), fmt(l["strength"]),
                                                    fmt(l["radius"]), r, g, b, l["only"])


def sign_row(t):
    x, y, z = t["pos"]
    return "        {TEXT(\"%s\"),%s,%s,%s,%s,%s,TEXT(\"%s\"),%d}," % (
        t["text"], fmt(x), fmt(y), fmt(z), fmt(t["height"]), fmt(t["yaw"]), t["hex"], t["only"])


def table(kind, name, rows, note):
    out = ["    // " + note]
    if not rows:
        out.append("    static const %s* const %s=nullptr;" % (kind, name))
        out.append("    static constexpr int32 %sCount=0;" % name)
        return out
    out.append("    static const %s %s[]=" % (kind, name))
    out.append("    {")
    out += rows
    out.append("    };")
    out.append("    static constexpr int32 %sCount=UE_ARRAY_COUNT(%s);" % (name, name))
    return out


def header(rooms, grounds):
    lines = [
        "// Generated by Tools/Art/motel_dressing.py. Change the script and run it again",
        "// instead of editing this file by hand.",
        "#pragma once",
        "#include \"CoreMinimal.h\"",
        "",
        "namespace MotelDressing",
        "{",
        "    enum EPieceShape : uint8 { ShapeCube=0, ShapeTube=1, ShapeBall=2 };",
        "    enum EPieceParent : uint8 { OnSite=0, OnDoor=1 };",
        "",
        "    // One shape: centre, full size and rotation (pitch, yaw, roll) in centimetres and degrees.",
        "    // Only is the room it belongs to (0 for Room 101), or -1 for every room.",
        "    struct FPiece",
        "    {",
        "        float X, Y, Z, SizeX, SizeY, SizeZ, Pitch, Yaw, Roll;",
        "        const TCHAR* Hex;",
        "        uint8 Shape, Parent;",
        "        bool Solid, Shadow;",
        "        int8 Only;",
        "    };",
        "",
        "    struct FLamp",
        "    {",
        "        float X, Y, Z, Strength, Radius;",
        "        uint8 R, G, B;",
        "        int8 Only;",
        "    };",
        "",
        "    struct FSign",
        "    {",
        "        const TCHAR* Text;",
        "        float X, Y, Z, Height, Yaw;",
        "        const TCHAR* Hex;",
        "        int8 Only;",
        "    };",
        "",
    ]
    lines += table("FPiece", "RoomPieces", [piece_row(p) for p in rooms.pieces],
                   "Guest rooms, relative to each room's corner (Y + 460 per room). Door pieces are relative to the door.")
    lines.append("")
    lines += table("FLamp", "RoomLamps", [light_row(l) for l in rooms.lights], "Extra lights in guest rooms.")
    lines.append("")
    lines += table("FSign", "RoomSigns", [sign_row(t) for t in rooms.signs], "Text in guest rooms.")
    lines.append("")
    lines += table("FPiece", "SitePieces", [piece_row(p) for p in grounds.pieces],
                   "Lobby, walkway and grounds, in motel coordinates.")
    lines.append("")
    lines += table("FLamp", "SiteLamps", [light_row(l) for l in grounds.lights], "Extra lights around the motel.")
    lines.append("")
    lines += table("FSign", "SiteSigns", [sign_row(t) for t in grounds.signs], "Text around the motel.")
    lines.append("}")
    return "\n".join(lines) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--preview", metavar="DIR", help="also render preview images into DIR")
    ap.add_argument("--header", default=HEADER, help="where to write DressingData.h")
    args = ap.parse_args()
    rooms, grounds = guest_rooms(), site()
    with open(args.header, "w", newline="\n") as f:
        f.write(header(rooms, grounds))
    print("Wrote %s: %d room pieces (x6 rooms), %d site pieces, %d lights, %d signs" % (
        os.path.relpath(args.header, ROOT), len(rooms.pieces), len(grounds.pieces),
        len(rooms.lights) + len(grounds.lights), len(rooms.signs) + len(grounds.signs)))
    if args.preview:
        import preview_motel
        preview_motel.render_all(rooms, grounds, args.preview)


if __name__ == "__main__":
    main()
