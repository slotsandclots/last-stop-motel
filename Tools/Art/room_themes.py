"""Room theme and themed suite decor for Last Stop Motel.

Each theme sold on the desk computer's Themes page is a small kit of wall art,
a rug, a few props and a door plaque. This script is the source for those
pieces. It writes Source/LastStopMotel/ThemeData.h, which Themes.cpp places in
every guest room and shows when the room wears that theme. Change a kit here,
then run:

    python Tools/Art/room_themes.py                 # rewrite ThemeData.h and SuiteData.h
    python Tools/Art/room_themes.py --preview DIR   # also render preview PNGs
    python Tools/Art/room_themes.py --suite-previews DIR   # only the suites' pictures

The three themed suites, further down, are bigger makeovers of the same kind. They go
to SuiteData.h, which Suites.cpp builds.

The previews need numpy and Pillow, and use the same rough room as
preview_motel.py, so they only show layout and colour.

Coordinates are a guest room's own, as in motel_dressing.py: inside faces are
the front wall x 10, back wall x 496 and side walls y 7 and y 453. The theme
order must match RoomTheme in Source/LastStopMotel/Themes.h.

Kept clear on purpose: the bed and its covers (the bed chore moves them), the
doorway, vanity, towel shelf, nightstand, bin, and everything a refurbished
room adds (curtains by the front wall, the headboard and reading lights, the
corner plant and the DELUXE plaque). No piece has collision.
"""
import argparse
import math
import os
import random

import motel_dressing as art
from motel_dressing import Set

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
HEADER = os.path.join(ROOT, "Source", "LastStopMotel", "ThemeData.h")

NAMES = ["Flamingo Paradise", "Gone Fishin'", "Grandma's Parlor", "Atomic Age"]

# The print above the bed sticks out to x 476, so each kit hangs a shallow box over it.
ART_X, ART_Y, ART_Z = 484.0, 317.0, 209.0
ART_FACE = 471.4   # just in front of the box's face
SIDE = 451.5       # pieces flat on the side wall by the bed
FRONT = 12.0       # pieces flat on the front wall, above the TV
GARLAND = 236.0    # height of what hangs from the string there, above a refurbished room's curtain rail


def over_bed(s, panel, frame):
    """A framed panel that covers the desert print above the bed."""
    s.box((ART_X, ART_Y, ART_Z), (24, 146, 96), panel)
    for z in (ART_Z - 46, ART_Z + 46):
        s.box((ART_X - 0.5, ART_Y, z), (25, 150, 4), frame)
    for y in (ART_Y - 73, ART_Y + 73):
        s.box((ART_X - 0.5, y, ART_Z), (25, 4, 96), frame)


def plaque(s, word, colour, ink):
    """A small plaque by the door outside, under the spot a DELUXE plaque uses."""
    s.box((-12, 17, 150), (2, 18, 12), colour)
    s.sign(word, (-13.5, 17, 150), 3, ink, 180)


def flamingo():
    s = Set()
    pink, pale, dark = "F06292", "F8A5C2", "2A2D31"
    over_bed(s, "7FD6CF", "E8739A")
    x = ART_FACE
    s.ball((x, 362, 236), (1.2, 26, 26), "FFE08A")                     # sun
    s.box((x, 317, 170), (1.2, 138, 10), "3FA7A0")                     # water
    s.ball((x - 0.4, 322, 204), (1.2, 40, 26), pink)                   # body
    s.box((x - 0.4, 304, 224), (1.2, 5, 34), pink)                     # neck
    s.ball((x - 0.6, 301, 243), (1.2, 13, 11), pink)                   # head
    s.box((x - 0.8, 293, 241), (1.2, 8, 3.5), dark)                    # beak
    for y in (318, 328):
        s.box((x - 0.2, y, 180), (1.2, 2, 26), pale)                   # legs

    # Three plastic lawn flamingos pinned to the wall beside the bed.
    for bx, bz, big in ((300, 176, 1.0), (350, 200, 0.8), (384, 172, 0.9)):
        s.ball((bx, SIDE, bz), (30 * big, 2, 18 * big), pink)
        s.box((bx + 11 * big, SIDE, bz + 16 * big), (4 * big, 2, 24 * big), pink)
        s.ball((bx + 13 * big, SIDE, bz + 30 * big), (10 * big, 2, 8 * big), pink)
        s.box((bx + 20 * big, SIDE, bz + 29 * big), (6 * big, 2, 3 * big), dark)
        for dx in (-3, 3):
            s.box((bx + dx * big, SIDE, bz - 18 * big), (1.6, 1.6, 20 * big), pale)
    # A paper palm taped up near the headboard: a trunk and a star of fronds.
    s.box((436, SIDE, 152), (7, 1.6, 112), "A9743F")
    for pitch in (0, 35, -35):
        s.box((436, SIDE - 0.3, 210), (64, 1.6, 8), "3F9B5A", rot=(pitch, 0, 0))
    s.ball((436, SIDE - 0.6, 208), (9, 1.6, 9), "8A5A2B")

    # Round pink rug inside the door.
    s.tube((183, 215, 2.9), (116, 116, 0.5), "F48FB1")
    s.tube((183, 215, 3.1), (86, 86, 0.5), "FCE4EC")
    s.tube((183, 215, 3.3), (46, 46, 0.5), "F48FB1")
    # An inflatable flamingo ring on the luggage rack.
    s.tube((215, 430, 53), (46, 46, 12), pink)
    s.tube((215, 430, 59.4), (24, 24, 0.6), "FCE4EC")
    s.tube((233, 430, 68), (7, 7, 24), pink)
    s.ball((236, 430, 83), (12, 9, 9), pink)
    s.box((243, 430, 82), (6, 3, 3), dark)
    # Paper lanterns strung above the TV.
    s.box((FRONT, 320, GARLAND + 7), (0.8, 150, 0.8), "FFF8E6")
    for i in range(7):
        s.ball((FRONT + 2, 254 + i * 22, GARLAND), (7, 7, 9), pink if i % 2 == 0 else "7FD6CF")
    plaque(s, "FLAMINGO", "F8A5C2", "7A1F45")
    return s


def fishing():
    s = Set()
    wood, pine = "6B4130", "3F6B4A"
    over_bed(s, "8A5A3C", wood)
    x = ART_FACE
    # The trophy trout on its board.
    s.ball((x, 317, 216), (1.2, 104, 44), "C9A46A")                    # board
    s.ball((x - 0.4, 312, 218), (1.4, 72, 24), "6E8B74")               # body
    s.ball((x - 0.6, 312, 212), (1.4, 60, 10), "D9C7A0")               # belly
    for roll in (35, -35):
        s.box((x - 0.4, 356, 218), (1.4, 8, 30), "55705C", rot=(0, 0, roll))  # tail
    s.box((x - 0.5, 316, 232), (1.4, 18, 8), "55705C")                 # fin
    s.ball((x - 0.9, 286, 221), (1.4, 5, 5), "1B1B1B")                 # the judging eye
    s.ball((x - 1.1, 285.4, 221.6), (1.4, 1.8, 1.8), "FFFFFF")
    s.box((x - 0.4, 317, 176), (1.4, 46, 9), "C9A15B")                 # brass plate

    # A rod, a reel and a plank sign on the wall beside the bed.
    s.box((350, SIDE, 168), (176, 1.6, 2.2), "2A2D31", rot=(7, 0, 0))
    s.box((286, SIDE, 161), (34, 2.4, 3.6), "B5603C", rot=(7, 0, 0))
    s.tube((298, SIDE - 1.2, 158), (11, 11, 3.4), "9AA7A6", rot=(0, 0, 90))
    s.box((352, SIDE, 214), (104, 2, 20), wood)
    s.sign("GONE FISHIN'", (352, SIDE - 1.3, 214), 9, "F2E3C0", -90)
    for bx, colour in ((300, "C4402F"), (404, "F2C14E")):
        s.ball((bx, SIDE, 196), (6, 2, 9), colour)                     # lures
        s.box((bx, SIDE, 203), (0.8, 0.8, 6), "C9A15B")

    # Plaid cabin rug inside the door.
    s.box((183, 215, 2.9), (124, 96, 0.5), "8B2E2E")
    for dx in (-36, 0, 36):
        s.box((183 + dx, 215, 3.1), (9, 96, 0.5), "2F4F3A")
    for dy in (-27, 0, 27):
        s.box((183, 215 + dy, 3.3), (124, 7, 0.5), "E3C9A0")
    # Tackle box on the luggage rack, a bucket hat on the chair.
    s.box((215, 430, 57), (46, 26, 20), pine)
    s.box((215, 430, 68.5), (48, 28, 3), "55705C")
    s.box((215, 430, 72), (18, 4, 4), "C9A15B")
    s.box((215, 416.6, 60), (8, 1, 6), "C9A15B")
    s.tube((65, 426, 51.5), (26, 26, 2.4), "A89F7A")
    s.tube((65, 426, 56.5), (16, 16, 8), "A89F7A")
    s.tube((65, 426, 54), (16.6, 16.6, 2), pine)
    # Red and white bobbers strung above the TV.
    s.box((FRONT, 320, GARLAND + 7), (0.8, 150, 0.8), "E3C9A0")
    for i in range(7):
        y = 254 + i * 22
        s.ball((FRONT + 2, y, GARLAND + 1.5), (7, 7, 7), "C4402F")
        s.ball((FRONT + 2, y, GARLAND - 1.5), (6.4, 6.4, 6.4), "FFF8E6")
    plaque(s, "FISHING", "55705C", "F2E3C0")
    return s


def parlor():
    s = Set()
    gold, cream, lilac = "C9A15B", "F3E6D0", "D8C3E0"
    over_bed(s, lilac, "8D6FA3")
    x = ART_FACE
    for i in range(5):                                                 # wallpaper dots
        for z in (176, 242):
            s.ball((x, 261 + i * 28, z), (1.2, 6, 6), "B9A0C9")
    # Mr. Biscuit, in oils, in an oval gilt frame.
    s.ball((x - 0.2, 317, 209), (1.4, 70, 84), gold)
    s.ball((x - 0.5, 317, 209), (1.4, 60, 74), cream)
    s.ball((x - 0.8, 317, 193), (1.4, 36, 34), "D98A3D")               # body
    s.ball((x - 1.1, 317, 219), (1.4, 28, 24), "D98A3D")               # head
    for y in (307, 327):
        s.box((x - 1.0, y, 230), (1.4, 9, 9), "D98A3D", rot=(0, 0, 45))  # ears
        s.ball((x - 1.4, y + (2 if y < 317 else -2), 221), (1.4, 4.4, 5.4), "2A2D31")  # eyes
    s.ball((x - 1.4, 317, 215), (1.4, 3.4, 2.6), "C4687A")             # nose
    s.box((x - 1.4, 317, 204), (1.4, 14, 5), "7A3B5E")                 # bow tie
    s.ball((x - 1.7, 317, 204), (1.4, 5, 5), "9C4F78")

    # Collector plates and a cross-stitch sampler beside the bed.
    for px, pz, size, ring in ((292, 178, 26, "6C8EBF"), (334, 204, 32, "C48B9F"), (378, 178, 26, "7FA37A")):
        s.tube((px, SIDE, pz), (size, size, 1.8), "F7F1E1", rot=(0, 0, 90))
        s.tube((px, SIDE - 0.6, pz), (size * 0.62, size * 0.62, 1.8), ring, rot=(0, 0, 90))
        s.tube((px, SIDE - 1.0, pz), (size * 0.3, size * 0.3, 1.8), "F7F1E1", rot=(0, 0, 90))
    s.box((428, SIDE, 190), (50, 2, 34), "8D6FA3")
    s.box((428, SIDE - 0.4, 190), (44, 2, 28), cream)
    s.sign("HOME SWEET", (428, SIDE - 1.6, 195), 4.4, "7A3B5E", -90)
    s.sign("MOTEL", (428, SIDE - 1.6, 185), 4.4, "7A3B5E", -90)

    # Braided oval rug inside the door.
    for size, colour, z in (((136, 98), "9C7BB8", 2.9), ((106, 74), "E9D7E8", 3.1),
                            ((76, 50), "C48B9F", 3.3), ((44, 26), cream, 3.5)):
        s.tube((183, 215, z), (size[0], size[1], 0.5), colour)
    # Knitting basket on the luggage rack, a quilted cushion on the chair.
    s.tube((215, 430, 55), (36, 36, 18), "B98A5A")
    s.tube((215, 430, 64.4), (38, 38, 2), "8A5A2B")
    for dx, dy, colour in ((-7, -4, "C4687A"), (7, -2, "6C8EBF"), (0, 7, "F2C14E")):
        s.ball((215 + dx, 430 + dy, 68), (13, 13, 13), colour)
    s.box((219, 428, 78), (0.8, 0.8, 22), "C9D1D3", rot=(0, 0, 18))    # knitting needles
    s.box((211, 428, 78), (0.8, 0.8, 22), "C9D1D3", rot=(0, 0, -18))
    s.box((65, 425, 53), (40, 38, 8), "C48B9F")
    for dx in (-9, 9):
        for dy in (-8, 8):
            s.box((65 + dx, 425 + dy, 57.2), (15, 13, 0.6), "9C7BB8" if (dx > 0) == (dy > 0) else cream)
    # Doilies strung above the TV.
    s.box((FRONT, 320, GARLAND + 7), (0.8, 150, 0.8), "E9D7E8")
    for i in range(6):
        y = 262 + i * 23
        s.tube((FRONT + 0.6, y, GARLAND + 2), (17, 17, 0.8), "FFFFFF", rot=(90, 0, 0))
        s.tube((FRONT + 1.2, y, GARLAND + 2), (8, 8, 0.8), lilac, rot=(90, 0, 0))
    plaque(s, "PARLOR", lilac, "5B3F73")
    return s


def atomic():
    s = Set()
    teal, orange, mustard = "1F6E73", "E8743B", "F2C14E"
    over_bed(s, teal, "F7F1E1")
    x = ART_FACE
    # Starburst clock: six rods through the middle make twelve rays, each tipped with a ball.
    for k in range(6):
        long_ray = k % 2 == 0
        reach = 40 if long_ray else 30
        s.box((x, 317, 209), (1.2, 2.2, reach * 2), "C9A15B", rot=(0, 0, k * 30))
        a = math.radians(k * 30)
        for sign in (1, -1):
            s.ball((x - 0.3, 317 + sign * reach * math.sin(a), 209 + sign * reach * math.cos(a)), (1.4, 6, 6),
                   orange if long_ray else mustard)
    s.ball((x - 0.6, 317, 209), (1.6, 26, 26), mustard)
    s.ball((x - 1.0, 317, 209), (1.6, 20, 20), "F7F1E1")
    s.box((x - 1.5, 317, 214), (1.2, 1.6, 9), "2A2D31")                # hands
    s.box((x - 1.5, 321, 209), (1.2, 7, 1.6), "2A2D31")

    # Three sputnik sparkles on the wall beside the bed.
    for sx, sz, size, colour in ((296, 180, 44, orange), (352, 206, 34, mustard), (406, 176, 40, "2FA39B")):
        for pitch in (0, 60, -60):
            s.box((sx, SIDE, sz), (size, 1.6, 2), "C9A15B", rot=(pitch, 0, 0))
        s.ball((sx, SIDE - 0.4, sz), (size * 0.3, 2.2, size * 0.3), colour)
    # Boomerang rug inside the door: two arms and a dot.
    s.tube((184, 190, 2.9), (128, 46, 0.5), orange, rot=(0, 24, 0))
    s.tube((184, 240, 2.9), (128, 46, 0.5), orange, rot=(0, -24, 0))
    s.tube((224, 215, 3.2), (34, 34, 0.5), mustard)
    # Lava lamp on the end of the dresser, clear of the ashtray.
    s.tube((30, 381, 80), (11, 11, 6), "C9A15B")
    s.tube((30, 381, 92), (8, 8, 18), "B455C9")
    s.ball((30, 381, 90), (8.6, 8.6, 9), "FF7FD0")
    s.tube((30, 381, 103), (6, 6, 4), "C9A15B")
    # A tin toy rocket on the luggage rack.
    s.tube((215, 430, 64), (15, 15, 30), "F7F1E1")
    s.ball((215, 430, 80), (15, 15, 16), "C4402F")
    s.tube((215, 430, 60), (15.6, 15.6, 4), "2FA39B")
    for dx, dy in ((10, 0), (-10, 0), (0, 10), (0, -10)):
        s.box((215 + dx, 430 + dy, 53), (5 if dx else 2, 5 if dy else 2, 14), "C4402F")
    # Diamonds strung above the TV.
    s.box((FRONT, 320, GARLAND + 7), (0.8, 150, 0.8), "F7F1E1")
    for i in range(7):
        s.box((FRONT + 0.4, 254 + i * 22, GARLAND - 1), (0.8, 10, 10), (orange, mustard, "2FA39B")[i % 3], rot=(0, 0, 45))
    plaque(s, "ATOMIC", "2FA39B", "0E3B3E")
    return s


KITS = [flamingo, fishing, parlor, atomic]


# ---------------------------------------------------------------------------
# Header output.
# ---------------------------------------------------------------------------
def header(kits):
    lines = [
        "// Generated by Tools/Art/room_themes.py. Change the script and run it again",
        "// instead of editing this file by hand.",
        "#pragma once",
        "#include \"CoreMinimal.h\"",
        "",
        "// Decor for each room theme, relative to a guest room's corner. Kit k's pieces are",
        "// Pieces[PieceStart[k]] up to Pieces[PieceStart[k+1]], and the same for Signs.",
        "// The kits are in the order of RoomTheme in Themes.h.",
        "namespace MotelThemes",
        "{",
        "    static constexpr int32 Kits=%d;" % len(kits),
        "    // The same shapes as DressingData.h: 0 cube, 1 cylinder, 2 ball.",
        "    enum EPieceShape : uint8 { ShapeCube=0, ShapeTube=1, ShapeBall=2 };",
        "",
        "    // One shape: centre, full size and rotation (pitch, yaw, roll) in centimetres and degrees.",
        "    // Parent and Only are always 0 and -1 here; they keep the rows the same as DressingData.h.",
        "    struct FPiece",
        "    {",
        "        float X, Y, Z, SizeX, SizeY, SizeZ, Pitch, Yaw, Roll;",
        "        const TCHAR* Hex;",
        "        uint8 Shape, Parent;",
        "        bool Solid, Shadow;",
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
    pieces, signs, piece_start, sign_start = [], [], [0], [0]
    for name, kit in zip(NAMES, kits):
        pieces.append("        // %s" % name)
        pieces += [art.piece_row(p) for p in kit.pieces]
        signs.append("        // %s" % name)
        signs += [art.sign_row(t) for t in kit.signs]
        piece_start.append(piece_start[-1] + len(kit.pieces))
        sign_start.append(sign_start[-1] + len(kit.signs))
    lines.append("    static const FPiece Pieces[]=")
    lines.append("    {")
    lines += pieces
    lines.append("    };")
    lines.append("    static constexpr int32 PieceStart[Kits+1]={%s};" % ",".join(str(n) for n in piece_start))
    lines.append("    static const FSign Signs[]=")
    lines.append("    {")
    lines += signs
    lines.append("    };")
    lines.append("    static constexpr int32 SignStart[Kits+1]={%s};" % ",".join(str(n) for n in sign_start))
    lines.append("}")
    return "\n".join(lines) + "\n"


def render(kits, out_dir):
    import numpy as np
    import preview_motel as pv
    os.makedirs(out_dir, exist_ok=True)
    rooms, grounds = art.guest_rooms(), art.site()
    views = [
        ("from-door", (40, 120, 165), (420, 330, 80)),
        ("toward-tv", (430, 150, 175), (40, 330, 90)),
        ("bed-wall", (150, 250, 150), (480, 380, 170)),
    ]
    for index, (name, kit) in enumerate(zip(NAMES, kits)):
        sc = pv.Scene()
        pv.context(sc)
        pv.room(sc, 0)
        pv.dressing(sc, rooms, grounds)
        for p in kit.pieces:
            sc.add(p["pos"], p["size"], p["hex"], p["shape"], p["rot"])
        for t in kit.signs:
            sc.sign(t["text"], np.array(t["pos"], float), t["height"], t["hex"], t["yaw"])
        slug = "".join(c if c.isalnum() else "-" for c in name.lower()).strip("-").replace("--", "-")
        for view, eye, target in views:
            pv.render(sc, eye, target, os.path.join(out_dir, "theme-%d-%s-%s.png" % (index + 1, slug, view)), interior=True)


# ---------------------------------------------------------------------------
# Themed suites. A suite is a whole-room makeover sold on the Suites sheet of the
# Themes page (Source/LastStopMotel/Suites.h). The motel has at most one of each,
# so Suites.cpp builds each once and moves it to its room. On top of what a kit
# has, a suite papers the walls, floor and ceiling, has its own light, a sign on
# the canopy, a landmark on the roof, and a centrepiece on the luggage rack that
# plays up now and then. The order must match Suite in Suites.h.
#
# Parent says when a piece shows: ALWAYS, CALM (the centrepiece as it should be)
# or ACTING (playing up, until the owner sets it right). A sign says the same in Only.
# ---------------------------------------------------------------------------
SUITE_HEADER = os.path.join(ROOT, "Source", "LastStopMotel", "SuiteData.h")
SUITE_NAMES = ["Cowboy suite", "Haunted suite", "UFO suite"]
ALWAYS, CALM, ACTING = 0, 1, 2
RACK_X, RACK_Y, RACK_Z = 215.0, 430.0, 46.5   # the top of the luggage rack
ROOF = 306.0                                  # the top of the roof slab


def paper(s, back, side, low, front, ceiling, floor):
    """Wall, ceiling and floor coverings, each a thin sheet just clear of the surface behind it.

    They sit behind everything hung on the walls. The floor leaves a bare patch in front of the
    vanity, where a dripping tap's puddle shows.
    """
    s.box((495.4, 230, 146), (0.9, 445, 270), back)
    s.box((253, 452.5, 188.4), (485, 0.8, 185.4), side)
    s.box((253, 7.5, 188.4), (485, 0.8, 185.4), side)
    s.box((253, 450.5, 50.8), (485, 0.6, 79.8), low)
    s.box((217, 9.5, 50.8), (412, 0.6, 79.8), low)
    s.box((10.5, 309.5, 146), (0.8, 286, 270), front)
    s.box((10.5, 21, 146), (0.8, 27, 270), front)
    s.box((10.5, 100, 252), (0.8, 129, 59), front)
    s.box((253, 230, 281.1), (485, 445, 0.6), ceiling)
    s.box((253, 286, 2.85), (485, 334, 0.3), floor)
    s.box((191, 63, 2.85), (361, 112, 0.3), floor)


def ring_x(s, x, y, z, radius, n, size, colour, **kw):
    """A ring of straight bits facing the length of the room. size is (depth, length, width)."""
    for k in range(n):
        a = math.radians(k * 360.0 / n)
        s.box((x, y + radius * math.cos(a), z + radius * math.sin(a)), size, colour, rot=(0, 0, -(k * 360.0 / n + 90)), **kw)


def ring_y(s, x, y, z, radius, n, size, colour, start=0.0, sweep=360.0, **kw):
    """The same, facing across the room. size is (length, depth, width)."""
    for k in range(n):
        d = start + k * sweep / n
        a = math.radians(d)
        s.box((x + radius * math.cos(a), y, z + radius * math.sin(a)), size, colour, rot=(d + 90, 0, 0), **kw)


def fascia(s, text, board, trim, ink, height=25):
    """The suite's name along the canopy's edge over the room, below where the FIVE STARS banner goes."""
    s.box((-240, 230, 281), (5, 300, 36), trim)
    s.box((-242, 230, 281), (4, 290, 28), board)
    s.sign(text, (-245, 230, 281), height, ink, 180)


def cowboy():
    s = Set()
    plank, dark, cream, rope = "B97F48", "6B4130", "F3E6D0", "D9B36C"
    leather, gold, red = "8A4B24", "F2C14E", "B23A26"
    paper(s, "C98B4E", plank, "8A5634", plank, "7A4F30", "9C6A3E")
    # Plank joints on the walls and floor, and beams across the ceiling.
    for z in (128, 160, 192, 224, 256):
        s.box((494.8, 230, z), (0.4, 445, 1.6), "8F5E31")
        s.box((253, 451.9, z), (485, 0.4, 1.6), "8F5E31")
        s.box((253, 8.1, z), (485, 0.4, 1.6), "8F5E31")
    for y in range(150, 450, 44):
        s.box((253, y, 3.02), (485, 1.6, 0.1), "7A4F30")
    for x in (70, 380):
        s.box((x, 230, 275), (18, 445, 11), dark)

    # A wagon wheel on the ceiling, round the room's own lamp.
    for k in range(16):
        a = math.radians(k * 22.5)
        s.box((225 + 74 * math.cos(a), 236 + 74 * math.sin(a), 268), (31, 7, 8), dark, rot=(0, k * 22.5 + 90, 0))
    for k in range(4):
        s.box((225, 236, 269), (146, 5, 5), leather, rot=(0, k * 45, 0))
    s.tube((225, 236, 268), (30, 30, 10), dark)
    for k in range(8):
        a = math.radians(k * 45 + 22.5)
        s.ball((225 + 74 * math.cos(a), 236 + 74 * math.sin(a), 276), (9, 9, 9), "FFE3A0")

    # Over the bed: sunset, mesas, a cactus and a big HOWDY, with longhorns on top.
    over_bed(s, "F08A4B", dark)
    x = ART_FACE
    s.ball((x, 348, 206), (1.2, 54, 54), "FFD65C")
    s.box((x - 0.3, 317, 178), (1.2, 138, 28), red)
    for y, w, h in ((276, 34, 22), (372, 26, 16)):
        s.box((x - 0.2, y, 192 + h / 2), (1.2, w, h), "8F3524")
    s.box((x - 0.6, 262, 200), (1.4, 7, 44), "3F6B4A")
    for dy in (-9, 9):
        s.box((x - 0.6, 262 + dy, 204 + dy * 0.6), (1.4, 5, 18), "3F6B4A")
        s.box((x - 0.6, 262 + dy * 0.6, 197 + dy * 0.6), (1.4, 9, 5), "3F6B4A")
    s.sign("HOWDY", (x - 2, 322, 236), 30, "FFF8E6", 180)
    s.ball((480, 317, 266), (22, 34, 24), cream)
    for way in (-1, 1):
        s.ball((480, 317 + way * 34, 266), (12, 50, 12), cream)
        s.ball((480, 317 + way * 62, 271), (10, 26, 11), cream, rot=(0, 0, -way * 38))
        s.ball((480, 317 + way * 71, 278), (7, 8, 6), "4A3527")
        s.ball((468, 317 + way * 8, 268), (3, 5, 5), "2A2D31")

    # A sheriff's star over the nightstand.
    s.ball((492, 181, 200), (5, 44, 44), gold)
    for k in range(5):
        a = math.radians(90 + k * 72)
        s.box((491, 181 + 24 * math.cos(a), 200 + 24 * math.sin(a)), (4, 17, 17), gold, rot=(0, 0, 45 - k * 72))
        s.ball((490, 181 + 36 * math.cos(a), 200 + 36 * math.sin(a)), (5, 8, 8), "FFE08A")
    s.sign("SHERIFF", (487, 181, 200), 8, dark, 180)

    # The wall by the bed: a wanted poster, a lasso and a horseshoe.
    s.box((190, 449, 172), (72, 6, 92), dark)
    s.box((190, 445.6, 172), (64, 1.4, 84), "F2DDAE")
    s.sign("WANTED", (190, 444.6, 202), 13, dark, -90)
    s.ball((190, 444.8, 174), (24, 1.2, 28), "D98A5F")
    s.box((190, 444.6, 186), (40, 1.4, 4), dark)
    s.box((190, 444.6, 192), (22, 1.4, 12), dark)
    s.sign("TIDY GUEST", (190, 444.6, 150), 7.4, dark, -90)
    s.sign("REWARD: 1 MINT", (190, 444.6, 139), 5.6, red, -90)
    for r in (27, 22):
        ring_y(s, 300, 449.5 + (r - 27) * 0.2, 196, r, 16, (12, 4, 4), rope)
    s.box((321, 449, 160), (4, 4, 40), rope, rot=(12, 0, 0))
    ring_y(s, 388, 449.5, 200, 24, 9, (18, 5, 9), "AEB7BD", start=-52, sweep=320)
    s.sign("LUCKY", (388, 449, 160), 9, dark, -90)

    # Saloon doors on the wall by the coat hooks.
    s.box((203, 9.4, 150), (108, 3, 106), "5B3626")
    for sx in (179, 227):
        s.box((sx, 12, 148), (44, 4, 84), leather)
        for z in range(118, 184, 11):
            s.box((sx, 14.4, z), (34, 1.6, 6), "C98B4E")
    s.sign("SALOON", (203, 12.6, 197), 10, gold, 90)

    # A cowhide inside the door.
    for dx, dy, sx, sy in ((0, 0, 118, 92), (-46, -34, 44, 34), (46, -36, 46, 34), (-46, 36, 44, 34), (48, 34, 46, 34), (62, 0, 34, 30)):
        s.tube((183 + dx, 215 + dy, 3.25), (sx, sy, 0.4), "FFF6E6")
    for dx, dy, sx, sy in ((-22, -16, 34, 26), (26, 16, 38, 28), (30, -26, 22, 18), (-30, 24, 24, 20), (56, 4, 14, 12)):
        s.tube((183 + dx, 215 + dy, 3.5), (sx, sy, 0.3), "4A2F22")

    # A saddle blanket on the chair.
    s.box((65, 425, 49.5), (42, 38, 3), red)
    for dx in (-12, 0, 12):
        s.box((65 + dx, 425, 51.3), (4, 38, 0.8), gold if dx else cream)
    # Sheriff Prickles, a cactus in a pot on the luggage rack, badge and all.
    s.tube((RACK_X, RACK_Y, RACK_Z + 9), (30, 30, 18), "C4623A")
    s.tube((RACK_X, RACK_Y, RACK_Z + 18), (34, 34, 5), "D9773F")
    s.tube((RACK_X, RACK_Y, RACK_Z + 42), (20, 20, 46), "4F8A52")
    s.ball((RACK_X, RACK_Y, RACK_Z + 65), (20, 20, 20), "4F8A52")
    for way in (-1, 1):
        s.box((RACK_X + way * 15, RACK_Y, RACK_Z + 38), (14, 8, 8), "4F8A52")
        s.tube((RACK_X + way * 21, RACK_Y, RACK_Z + 46), (9, 9, 20), "4F8A52")
        s.ball((RACK_X + way * 4.5, RACK_Y - 9.5, RACK_Z + 62), (4, 3, 5), "1B1B1B")
    s.box((RACK_X, RACK_Y - 10, RACK_Z + 54), (9, 2, 2.4), "3A2A22")
    s.ball((RACK_X + 4, RACK_Y - 10, RACK_Z + 42), (7, 2.4, 7), gold)
    for where, (hx, hy, hz) in ((CALM, (RACK_X, RACK_Y, RACK_Z + 75)), (ACTING, (65, 425, 54))):
        s.tube((hx, hy, hz), (44, 36, 3), "E9D3A6", parent=where)
        s.tube((hx, hy, hz + 8), (22, 20, 15), "E9D3A6", parent=where)
        s.tube((hx, hy, hz + 3.6), (23, 21, 4), red, parent=where)
    # Without the hat: one small, embarrassed flower.
    s.ball((RACK_X + 3, RACK_Y, RACK_Z + 77), (9, 9, 6), "FF8FB1", parent=ACTING)
    s.ball((RACK_X + 3, RACK_Y - 2, RACK_Z + 79), (4, 4, 4), gold, parent=ACTING)
    # Bandana bunting above the TV.
    s.box((FRONT, 320, GARLAND + 8), (0.8, 170, 0.8), cream)
    for i in range(8):
        s.box((FRONT + 0.6, 247 + i * 21, GARLAND + 1), (0.9, 12, 12), red if i % 2 == 0 else "2F6E73", rot=(0, 0, 45))

    plaque(s, "COWBOY", "E9D3A6", dark)
    fascia(s, "COWBOY SUITE", red, gold, "FFF3DE")
    # A ten-gallon hat on the roof. It holds a good deal more.
    s.box((70, 230, ROOF + 32), (24, 24, 64), dark)
    s.ball((70, 230, ROOF + 74), (170, 250, 30), "D9A65E")
    for way in (-1, 1):
        s.ball((70, 230 + way * 108, ROOF + 86), (130, 46, 24), "D9A65E", rot=(0, 0, -way * 26))
    s.tube((70, 230, ROOF + 104), (104, 124, 60), "E0B06A")
    s.tube((70, 230, ROOF + 86), (108, 128, 16), red)
    for way in (-1, 1):
        s.ball((70, 230 + way * 27, ROOF + 136), (100, 66, 42), "E0B06A")
    s.ball((14, 230, ROOF + 88), (8, 26, 26), gold)
    s.light((250, 250, 215), 1500, 360, (255, 170, 84))
    s.light((-60, 230, ROOF + 130), 1500, 420, (255, 190, 110))
    return s


def ghost(s, x, y, z, size, face, parent=ALWAYS, sheet="FFFFFF"):
    """A bedsheet ghost standing on z. face is the way it looks, 'x' for -X, 'y' for -Y, or '' for its back."""
    k = size
    s.ball((x, y, z + 62 * k), (40 * k, 40 * k, 44 * k), sheet, parent=parent)
    s.tube((x, y, z + 34 * k), (40 * k, 40 * k, 56 * k), sheet, parent=parent)
    for i in range(6):
        a = math.radians(i * 60)
        s.ball((x + 14 * k * math.cos(a), y + 14 * k * math.sin(a), z + 7 * k), (17 * k, 17 * k, 14 * k), sheet, parent=parent)
    if not face:
        return
    for way in (-1, 1):
        off, out = way * 8 * k, 18.5 * k
        eye = (x - out, y + off, z + 66 * k) if face == "x" else (x + off, y - out, z + 66 * k)
        s.ball(eye, (5 * k, 8 * k, 11 * k) if face == "x" else (8 * k, 5 * k, 11 * k), "2A2140", parent=parent)
        arm = (x - 8 * k, y + way * 22 * k, z + 42 * k) if face == "x" else (x + way * 22 * k, y - 8 * k, z + 42 * k)
        s.ball(arm, (14 * k, 18 * k, 12 * k), sheet, parent=parent)
        cheek = (x - out, y + way * 13 * k, z + 57 * k) if face == "x" else (x + way * 13 * k, y - out + 2 * k, z + 57 * k)
        s.ball(cheek, (3 * k, 6 * k, 4 * k) if face == "x" else (6 * k, 3 * k, 4 * k), "FFB3C7", parent=parent)
    for i in (-1, 0, 1):
        drop = 0.0 if i else -2.2 * k
        smile = (x - 19.6 * k, y + i * 4 * k, z + 55 * k + drop) if face == "x" else (x + i * 4 * k, y - 19.6 * k, z + 55 * k + drop)
        s.ball(smile, (3 * k, 5 * k, 3.4 * k) if face == "x" else (5 * k, 3 * k, 3.4 * k), "2A2140", parent=parent)


def flat_ghost(s, x, y, z, k, sheet="FFFFFF"):
    """A ghost painted flat, facing the room from the back wall. z is its feet."""
    s.ball((x, y, z + 34 * k), (1.2, 30 * k, 34 * k), sheet)
    s.box((x, y, z + 19 * k), (1.2, 30 * k, 28 * k), sheet)
    for i in (-1, 0, 1):
        s.ball((x, y + i * 10 * k, z + 5 * k), (1.2, 10 * k, 10 * k), sheet)
        s.ball((x - 0.6, y + i * 3 * k, z + 26 * k - (0 if i else 1.4 * k)), (1.2, 3.6 * k, 2.6 * k), "2A2140")
    for way in (-1, 1):
        s.ball((x - 0.6, y + way * 6 * k, z + 36 * k), (1.2, 5.6 * k, 8 * k), "2A2140")


def bat(s, x, y, z, k, colour="1F1830"):
    s.ball((x, y, z), (2, 11 * k, 9 * k), colour)
    for way in (-1, 1):
        s.box((x, y + way * 13 * k, z + 2 * k), (1.4, 20 * k, 6 * k), colour, rot=(0, 0, -way * 18))
        s.box((x, y + way * 24 * k, z + 1 * k), (1.4, 12 * k, 5 * k), colour, rot=(0, 0, way * 30))
        s.box((x, y + way * 3 * k, z + 6 * k), (1.4, 3 * k, 5 * k), colour)


def candle(s, x, y, z, tall):
    s.tube((x, y, z + tall / 2), (5, 5, tall), "F7EFDC")
    s.ball((x, y, z + tall + 3.5), (4.6, 4.6, 9), "FFB43C")


def haunted():
    s = Set()
    night, wall, stripe, gold = "2A2140", "6B4F9A", "8163B5", "D9A94A"
    paper(s, "573F85", wall, "33284F", wall, "33284F", "33284F")
    # Striped wallpaper.
    for i in range(12):
        s.box((30 + i * 40, 451.9, 189), (14, 0.4, 183), stripe)
        s.box((30 + i * 40, 8.1, 189), (14, 0.4, 183), stripe)
    for i in range(11):
        s.box((494.8, 30 + i * 40, 146), (0.4, 14, 268), "674C9B")
    # A chessboard floor, bare where a puddle might be.
    for i in range(8):
        for j in range(7):
            x, y = 40.5 + i * 60.6, 38 + j * 63.6
            if (i + j) % 2 == 0 and not (j == 0 and i >= 5) and not (j == 1 and i >= 6):
                s.box((x, y, 3.05), (60, 61, 0.1), "D9CFEA")

    # Over the bed: the family portrait.
    over_bed(s, "31466E", gold)
    x = ART_FACE
    s.ball((x, 374, 240), (1.2, 24, 24), "FFF3C4")
    s.box((x, 317, 169), (1.2, 138, 8), "24344F")
    flat_ghost(s, x - 0.5, 294, 173, 1.45)
    flat_ghost(s, x - 0.5, 341, 173, 1.15)
    flat_ghost(s, x - 0.5, 372, 173, 0.65, "FFE3EC")
    s.box((x - 2, 294, 244), (1.4, 26, 3.4), "1B1526")                # his top hat
    s.box((x - 2, 294, 251), (1.4, 16, 12), "1B1526")
    s.box((x - 1.8, 341, 224), (1.4, 14, 5), "E0507A")                # her bow
    s.sign("THE FAMILY", (471, 317, 263), 7, gold, 180)

    # A full moon over the nightstand, and bats.
    s.ball((492, 181, 200), (4, 66, 66), "FFF0B8")
    for dy, dz, d in ((-12, 10, 13), (10, -8, 17), (14, 14, 8)):
        s.ball((490.2, 181 + dy, 200 + dz), (2, d, d), "F0D98C")
    bat(s, 488, 174, 194, 1.0)
    bat(s, 492, 212, 252, 0.8)
    bat(s, 492, 160, 256, 0.6)
    bat(s, 492, 425, 236, 0.8)

    # The wall by the bed: a portrait of the late cat, and candles either side.
    s.box((352, 448.5, 196), (76, 6, 84), gold)
    s.box((352, 445.2, 196), (66, 1.4, 74), "3E5C63")
    s.ball((352, 444.4, 184), (40, 1.4, 42), "F4F7FF")
    s.ball((352, 443.9, 209), (30, 1.4, 26), "F4F7FF")
    for way in (-1, 1):
        s.box((352 + way * 10, 443.8, 221), (10, 1.4, 10), "F4F7FF", rot=(45, 0, 0))
        s.ball((352 + way * 7, 443.2, 211), (5, 1.4, 7), night)
    s.ball((352, 443.0, 204), (4, 1.4, 3), "E0507A")
    s.ball((370, 444.0, 176), (22, 1.4, 9), "F4F7FF")
    s.sign("MR. BISCUIT, STILL HERE", (352, 444.4, 162.5), 4.2, "F4F7FF", -90)
    for cx in (290, 414):
        s.box((cx, 447, 176), (8, 10, 22), gold)
        s.box((cx, 440, 184), (30, 8, 4), gold)
        for dx in (-12, 0, 12):
            candle(s, cx + dx, 440, 186, 13 if dx else 19)
    # House rules, where the framed print was.
    s.box((190, 448.5, 170), (74, 7, 58), "3A2A22")
    s.box((190, 444.4, 170), (66, 1.4, 50), "E9DFC7")
    for i, text in enumerate(("HOUSE RULES", "NO WAILING AFTER 10", "RATTLE CHAINS QUIETLY")):
        s.sign(text, (190, 443.4, 183 - i * 13), 8 if i == 0 else 4.9, "7A2E4A" if i == 0 else night, -90)
    # A coffin-shaped shelf clock by the coat hooks. It is always ten to midnight.
    s.box((203, 10.5, 168), (46, 6, 100), "3A2A22")
    s.box((203, 10.5, 224), (62, 6, 12), "4B3629")
    s.ball((203, 14.4, 196), (34, 2, 34), "F3E6D0")
    s.box((203, 15.8, 202), (2.4, 1, 13), night)
    s.box((199.5, 15.8, 200), (2.4, 1, 10), night, rot=(35, 0, 0))
    s.box((203, 14, 152), (26, 2, 48), "24344F")
    s.box((203, 15.4, 156), (2, 1, 34), gold)
    s.ball((203, 15.6, 138), (12, 2, 12), gold)

    # Cobwebs in the two back corners, up by the ceiling.
    for cy, way in ((453, -1), (7, 1)):
        for k in range(5):
            a = math.radians(8 + k * 18.5)
            length = 66
            s.box((494, cy + way * length / 2 * math.cos(a), 280 - length / 2 * math.sin(a)), (0.8, length, 0.9), "E9E4F5",
                  rot=(0, 0, way * (8 + k * 18.5)))
        for r in (24, 40, 56):
            for k in range(4):
                a = math.radians(17 + k * 18.5)
                s.box((494, cy + way * r * math.cos(a), 280 - r * math.sin(a)), (0.8, r * 0.34, 0.9), "E9E4F5",
                      rot=(0, 0, -way * (90 - 17 - k * 18.5)))

    # A round web of a rug inside the door.
    s.tube((183, 215, 3.25), (124, 124, 0.3), "E0507A")
    s.tube((183, 215, 3.45), (112, 112, 0.3), night)
    for k in range(4):
        s.box((183, 215, 3.65), (110, 1.8, 0.2), "E9E4F5", rot=(0, k * 45, 0))
    for r in (20, 38):
        for k in range(8):
            a = math.radians(k * 45 + 22.5)
            s.box((183 + r * math.cos(a), 215 + r * math.sin(a), 3.65), (r * 0.82, 1.8, 0.2), "E9E4F5", rot=(0, k * 45 + 112.5, 0))

    # A pumpkin on the chair, pleased to see you.
    for k in range(5):
        a = math.radians(k * 72)
        s.ball((65 + 7 * math.cos(a), 425 + 7 * math.sin(a), 62), (27, 27, 28), "F0832E")
    s.tube((65, 425, 78), (5, 5, 9), "4F6B3A")
    # The face sits in the skin, piece by piece, so it follows the round of the pumpkin.
    def skin(x, z):
        front = 425
        for k in range(5):
            a = math.radians(k * 72)
            dx, dz = (x - 65 - 7 * math.cos(a)) / 13.5, (z - 62) / 14
            if dx * dx + dz * dz < 1:
                front = min(front, 425 + 7 * math.sin(a) - 13.5 * math.sqrt(1 - dx * dx - dz * dz))
        return front

    for way in (-1, 1):
        x = 66 + way * 5.5
        s.box((x, skin(x, 66) + 0.9, 66), (4.6, 3, 4.6), "FFE08A", rot=(45, 0, 0))
    for i in range(-2, 3):
        x, z = 66 + i * 3.4, 57.5 + abs(i) * 1.4
        s.box((x, skin(x, z) + 0.9, z), (3.6, 3, 3.2), "FFE08A")

    # Gerald, on the luggage rack. When he sulks he faces the wall.
    s.box((RACK_X, RACK_Y, RACK_Z + 1.5), (42, 34, 3), "4B3629")
    s.sign("GERALD", (RACK_X, RACK_Y - 17.6, RACK_Z + 1.6), 3, gold, -90)
    ghost(s, RACK_X, RACK_Y, RACK_Z + 3, 0.78, "y", CALM)
    ghost(s, RACK_X, RACK_Y, RACK_Z + 3, 0.78, "", ACTING)
    s.box((RACK_X, RACK_Y - 17, RACK_Z + 30), (28, 1.4, 11), night, parent=ACTING)
    s.sign("NOT TODAY", (RACK_X, RACK_Y - 18, RACK_Z + 30), 4, "FFF0B8", -90, only=ACTING)

    # Bats and tiny pumpkins strung above the TV.
    s.box((FRONT, 320, GARLAND + 8), (0.8, 170, 0.8), "E9E4F5")
    for i in range(7):
        y = 254 + i * 22
        if i % 2:
            bat(s, FRONT + 2, y, GARLAND, 0.42)
        else:
            s.ball((FRONT + 2.5, y, GARLAND), (8, 11, 10), "F0832E")
            s.box((FRONT + 2.5, y, GARLAND + 6), (2, 2, 4), "4F6B3A")

    plaque(s, "HAUNTED", "8163B5", "FFF3DE")
    fascia(s, "HAUNTED SUITE", "3A2A5C", "8163B5", "FFF0B8")
    # Gerald's mother, on the roof, waving at traffic.
    ghost(s, 60, 230, ROOF - 4, 2.3, "x")
    for way in (-1, 1):
        s.ball((34, 230 + way * 17, ROOF + 186), (16, 32, 24), "E0507A", rot=(0, 0, -way * 20))
    s.ball((30, 230, ROOF + 186), (14, 14, 14), "FF8FB1")
    s.light((270, 250, 200), 1500, 360, (176, 110, 255))
    s.light((352, 400, 200), 500, 200, (255, 176, 84))
    s.light((-110, 230, ROOF + 110), 1600, 420, (176, 120, 255))
    return s


def saucer(s, x, y, z, k, parent=ALWAYS, tilt=0.0):
    """A flying saucer with its rim lights, in the middle at (x, y, z)."""
    lean = (0, 0, tilt)
    s.ball((x, y, z), (100 * k, 100 * k, 24 * k), "B9C4D6", rot=lean, parent=parent)
    s.ball((x, y, z - 5 * k), (64 * k, 64 * k, 22 * k), "8593AD", rot=lean, parent=parent)
    up = math.radians(tilt)
    lift = lambda h: (x, y + h * math.sin(up), z + h * math.cos(up))
    s.ball(lift(12 * k), (46 * k, 46 * k, 40 * k), "7FE8FF", rot=lean, parent=parent)
    for i in range(10):
        a = math.radians(i * 36)
        dx, dy = 44 * k * math.cos(a), 44 * k * math.sin(a)
        s.ball((x + dx, y + dy * math.cos(up), z - dy * math.sin(up)), (9 * k, 9 * k, 9 * k), "7CFF9B" if i % 2 else "FFE36B", parent=parent)


def alien(s, x, y, z, k, face):
    """A small green visitor sitting on z. face is 'x' for -X or 'y' for -Y."""
    green = "6FD66B"
    s.ball((x, y, z + 12 * k), (20 * k, 20 * k, 26 * k), green)
    s.ball((x, y, z + 34 * k), (32 * k, 32 * k, 28 * k), green)
    for way in (-1, 1):
        eye = (x - 13 * k, y + way * 7 * k, z + 35 * k) if face == "x" else (x + way * 7 * k, y - 13 * k, z + 35 * k)
        s.ball(eye, (6 * k, 9 * k, 13 * k) if face == "x" else (9 * k, 6 * k, 13 * k), "141830")
        glint = (x - 16 * k, y + way * 6 * k, z + 38 * k) if face == "x" else (x + way * 6 * k, y - 16 * k, z + 38 * k)
        s.ball(glint, (1.6 * k, 2.6 * k, 3 * k) if face == "x" else (2.6 * k, 1.6 * k, 3 * k), "FFFFFF")
        horn = (x, y + way * 7 * k, z + 52 * k) if face == "x" else (x + way * 7 * k, y, z + 52 * k)
        s.box(horn, (1.6 * k, 1.6 * k, 12 * k), green)
        s.ball((horn[0], horn[1], horn[2] + 7 * k), (5 * k, 5 * k, 5 * k), "FFE36B")
    mouth = (x - 15.6 * k, y, z + 26.5 * k) if face == "x" else (x, y - 15.6 * k, z + 26.5 * k)
    s.ball(mouth, (2 * k, 8 * k, 2.4 * k) if face == "x" else (8 * k, 2 * k, 2.4 * k), "2F7A3A")


def ufo():
    s = Set()
    space, steel, light, glow, amber = "161D45", "4A5B85", "9FB0CC", "5CFF9E", "FFE36B"
    paper(s, space, steel, "2B3558", steel, space, "2B3558")
    # Stars on the back wall and the ceiling.
    stars = random.Random(1947)
    for i in range(26):
        y, z, d = stars.uniform(136, 446), stars.choice((stars.uniform(156, 226), stars.uniform(230, 276))), stars.uniform(2, 5.5)
        s.ball((494, y, z), (1.6, d, d), "FFFFFF" if i % 3 else amber)
    for i in range(24):
        a, r = stars.uniform(0, 6.283), stars.uniform(130, 215)
        d = stars.uniform(3, 6)
        s.ball((250 + r * math.cos(a), 230 + r * math.sin(a) * 0.95, 280.2), (d, d, 1.4), "FFFFFF")
    # Hull panels: seams and a strip light along both side walls.
    for x in (80, 150, 262, 330, 440):
        s.box((x, 451.9, 189), (2.4, 0.5, 183), "33416A")
    for x in (56, 146, 262, 420):
        s.box((x, 8.2, 189), (2.4, 0.5, 183), "33416A")
    for y, d in ((450, 2.4), (10, 2.4)):
        s.box((253, y, 101), (484, d, 4), glow)
        s.box((253, y, 262), (484, d, 4), glow)

    # The belly of the ship on the ceiling, round the room's own lamp.
    s.tube((225, 236, 277.5), (216, 216, 5), light)
    s.tube((225, 236, 274.5), (150, 150, 3), "6D7FA6")
    s.tube((225, 236, 272.6), (96, 96, 2), "D6FFE4")
    for k in range(12):
        a = math.radians(k * 30)
        s.ball((225 + 92 * math.cos(a), 236 + 92 * math.sin(a), 274), (15, 15, 9), glow if k % 2 else amber)

    # Over the bed: the view from the bridge.
    over_bed(s, "070B22", light)
    x = ART_FACE
    s.ball((x, 290, 196), (1.4, 66, 66), "2F7FD6")                     # Earth
    for dy, dz, w, h in ((-10, 8, 26, 20), (12, -8, 24, 26), (-4, -22, 18, 8), (14, 18, 14, 10)):
        s.ball((x - 0.7, 290 + dy, 196 + dz), (1.4, w, h), "58B55A")
    s.ball((x, 352, 226), (1.4, 20, 20), "E4E2D4")                     # the Moon
    s.ball((x - 0.6, 349, 229), (1.4, 5, 5), "BFBDB0")
    s.ball((x, 366, 188), (1.4, 24, 24), "F0B45C")                     # Saturn
    s.box((x - 0.8, 366, 188), (1.2, 46, 3), "FFE3A8", rot=(0, 0, 18))
    for i in range(16):
        s.ball((x + 0.2, 250 + i * 8.7, 170 + (i * 37) % 80), (1.2, 2.4, 2.4), "FFFFFF")
    s.sign("YOU ARE HERE", (x - 2, 290, 240), 6, amber, 180)
    s.box((x - 1.4, 290, 232), (1.2, 1.4, 10), amber)

    # A porthole over the nightstand, with somebody at it.
    s.ball((493, 181, 201), (5, 76, 76), light)
    s.ball((491.5, 181, 201), (5, 62, 62), "070B22")
    s.ball((488.6, 181, 192), (3, 40, 44), "6FD66B")
    for way in (-1, 1):
        s.ball((486.6, 181 + way * 9, 195), (2, 11, 16), "141830")
        s.ball((485.4, 181 + way * 8, 199), (1.4, 3, 4), "FFFFFF")
        s.box((489, 181 + way * 8, 217), (2, 2, 12), "6FD66B")
        s.ball((488.6, 181 + way * 8, 223), (3, 6, 6), amber)
    s.ball((486.6, 181, 181), (2, 12, 3), "2F7A3A")

    # The controls, on the wall by the bed.
    s.box((352, 448.4, 180), (150, 6, 86), "2B3558")
    s.box((352, 446.4, 226), (156, 10, 6), light)
    s.box((352, 446.4, 134), (156, 10, 6), light)
    s.box((312, 444.8, 192), (52, 1.6, 44), "0E3B2A")                  # radar
    s.ball((312, 443.8, 192), (40, 1.4, 40), "1C6B45")
    s.ball((312, 443.2, 192), (26, 1.4, 26), "0E3B2A")
    s.box((318, 442.8, 200), (22, 1.2, 1.8), glow, rot=(50, 0, 0))
    s.ball((322, 442.6, 184), (4, 1.2, 4), amber)
    for i in range(4):
        for j in range(3):
            s.ball((358 + i * 16, 444, 208 - j * 14), (9, 4, 9), (("FF5A5A", amber, glow, "7FE8FF")[(i + j) % 4]))
    s.box((352, 444.8, 156), (132, 1.6, 18), "FFE36B")
    s.sign("PLEASE DO NOT LAUNCH THE ROOM", (352, 443.6, 156), 5.6, "141830", -90)
    # A star chart where the framed print was.
    s.box((190, 448.5, 170), (70, 7, 60), light)
    s.box((190, 444.4, 170), (62, 1.4, 52), "070B22")
    for i, (dx, dz) in enumerate(((-22, 12), (-10, 4), (2, 9), (13, -3), (22, 10), (6, -14))):
        s.ball((190 + dx, 443.4, 170 + dz), (5, 1.4, 5), amber if i % 2 else "FFFFFF")
    for dx, dz, w, p in ((-16, 8, 14, -34), (-4, 6.5, 13, 23), (7.5, 3, 16, -47), (17.5, 3.5, 16, 55), (9.5, -8.5, 13, 58)):
        s.box((190 + dx, 443.8, 170 + dz), (w, 1, 1.2), "7FE8FF", rot=(p, 0, 0))
    # A sign by the coat hooks.
    s.box((203, 10.5, 168), (100, 5, 54), "141830")
    ring = ((203, 197, 104, 4), (203, 139, 104, 4))
    for rx, rz, w, h in ring:
        s.box((rx, 12, rz), (w, 5, h), glow)
    s.sign("EARTHLINGS", (203, 13.8, 178), 12, glow, 90)
    s.sign("WELCOME", (203, 13.8, 160), 12, amber, 90)

    # A landing pad inside the door.
    for size, colour, z in ((130, glow, 3.2), (118, "1C2446", 3.35), (86, glow, 3.5), (76, "1C2446", 3.65)):
        s.tube((183, 215, z), (size, size, 0.3), colour)
    for dy in (-14, 14):
        s.box((183, 215 + dy, 3.9), (44, 7, 0.2), amber)
    s.box((183, 215, 3.9), (7, 24, 0.2), amber)

    alien(s, 65, 424, 48, 0.95, "y")
    # A model saucer on the luggage rack. When it plays up it takes off.
    s.tube((RACK_X, RACK_Y, RACK_Z + 2), (40, 34, 4), "2B3558")
    s.tube((RACK_X, RACK_Y, RACK_Z + 4.4), (28, 26, 1), glow)
    s.tube((RACK_X, RACK_Y, RACK_Z + 9), (7, 7, 10), light, parent=CALM)
    saucer(s, RACK_X, RACK_Y - 4, RACK_Z + 20, 0.52, CALM)
    saucer(s, RACK_X, RACK_Y - 10, RACK_Z + 92, 0.52, ACTING, 12)
    for i, w in enumerate((12, 16, 20, 24)):
        s.tube((RACK_X, RACK_Y - 6, RACK_Z + 74 - i * 18), (w, w, 2), "B8FFD2", parent=ACTING)

    # Planets strung above the TV.
    s.box((FRONT, 320, GARLAND + 9), (0.8, 170, 0.8), light)
    for i, (d, colour) in enumerate(((7, "C9B7A0"), (9, "F0D08A"), (10, "2F7FD6"), (8, "E0583A"), (15, "E8B27A"), (13, "F0B45C"), (10, "8FE3E0"), (10, "4A6BE0"))):
        s.ball((FRONT + 4, 250 + i * 20, GARLAND), (7, d, d), colour)
        if i == 5:
            s.box((FRONT + 4.2, 250 + i * 20, GARLAND), (1.4, 23, 2), "FFE3A8", rot=(0, 0, 18))

    plaque(s, "UFO", glow, "10331F")
    fascia(s, "UFO SUITE", "161D45", glow, "D6FFE4", 27)
    # The full-size one, just landed on the roof, or just leaving.
    saucer(s, 70, 230, ROOF + 130, 2.5)
    for i, w in enumerate((60, 84, 108)):
        s.tube((70, 230, ROOF + 88 - i * 34), (w, w, 6), "9CFFC2")
    s.tube((70, 230, ROOF + 60), (14, 14, 116), "D6FFE4")
    alien(s, 66, 230, ROOF + 172, 0.7, "x")
    s.light((225, 236, 215), 1900, 360, (96, 255, 160))
    s.light((380, 330, 235), 500, 260, (110, 170, 255))
    s.light((-60, 230, ROOF + 70), 2200, 460, (96, 255, 160))
    return s


SUITES = [cowboy, haunted, ufo]


def suite_header(suites):
    """SuiteData.h, with the rows laid out as in ThemeData.h plus a list of lights."""
    lines = [
        "// Generated by Tools/Art/room_themes.py. Change the script and run it again",
        "// instead of editing this file by hand.",
        "#pragma once",
        "#include \"CoreMinimal.h\"",
        "",
        "// The look of each themed suite, relative to a guest room's corner. Suite k's pieces are",
        "// Pieces[PieceStart[k]] up to Pieces[PieceStart[k+1]], and the same for Signs and Lamps.",
        "// The suites are in the order of Suite in Suites.h.",
        "namespace MotelSuites",
        "{",
        "    static constexpr int32 Suites=%d;" % len(suites),
        "    // The same shapes as DressingData.h: 0 cube, 1 cylinder, 2 ball.",
        "    enum EPieceShape : uint8 { ShapeCube=0, ShapeTube=1, ShapeBall=2 };",
        "    // When a piece shows (its Parent): always, while the centrepiece behaves, or while it plays up.",
        "    enum EPieceMood : uint8 { Always=0, Calm=1, Acting=2, Moods=3 };",
        "",
        "    // One shape: centre, full size and rotation (pitch, yaw, roll) in centimetres and degrees.",
        "    struct FPiece",
        "    {",
        "        float X, Y, Z, SizeX, SizeY, SizeZ, Pitch, Yaw, Roll;",
        "        const TCHAR* Hex;",
        "        uint8 Shape, Parent;",
        "        bool Solid, Shadow;",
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
        "    struct FLamp",
        "    {",
        "        float X, Y, Z, Strength, Radius;",
        "        uint8 R, G, B;",
        "        int8 Only;",
        "    };",
        "",
    ]
    for kind, name, start, rows in (
            ("FPiece", "Pieces", "PieceStart", lambda k: [art.piece_row(p) for p in k.pieces]),
            ("FSign", "Signs", "SignStart", lambda k: [art.sign_row(t) for t in k.signs]),
            ("FLamp", "Lamps", "LampStart", lambda k: [art.light_row(l) for l in k.lights])):
        starts = [0]
        lines.append("    static const %s %s[]=" % (kind, name))
        lines.append("    {")
        for title, suite in zip(SUITE_NAMES, suites):
            made = rows(suite)
            lines.append("        // %s" % title)
            lines += made
            starts.append(starts[-1] + len(made))
        lines.append("    };")
        lines.append("    static constexpr int32 %s[Suites+1]={%s};" % (start, ",".join(str(n) for n in starts)))
    lines.append("}")
    return "\n".join(lines) + "\n"


def render_suites(suites, out_dir):
    """Four pictures of each suite in Room 103, and one with its centrepiece playing up."""
    import numpy as np
    import preview_motel as pv
    os.makedirs(out_dir, exist_ok=True)
    rooms, grounds = art.guest_rooms(), art.site()
    at = 2
    shift = np.array((0, pv.room_y(at), 0), float)
    views = [
        ("from-door", (40, 120, 165), (420, 330, 100), True, CALM),
        ("coat-wall", (330, 420, 150), (170, 20, 195), True, CALM),
        ("toward-tv", (430, 150, 175), (40, 330, 110), True, CALM),
        ("playing-up", (190, 250, 163), (170, 430, 95), True, ACTING),
        ("outside", (-900, -260, 175), (-60, 230, 250), False, CALM),
        ("walkway", (-420, 60, 165), (-60, 260, 230), False, CALM),
    ]
    for index, (name, suite) in enumerate(zip(SUITE_NAMES, suites)):
        for view, eye, target, inside, mood in views:
            sc = pv.Scene()
            pv.context(sc)
            pv.room(sc, at)
            pv.dressing(sc, rooms, grounds)
            for p in suite.pieces:
                if p["parent"] in (ALWAYS, mood):
                    sc.add(p["pos"], p["size"], p["hex"], p["shape"], p["rot"], shift)
            for t in suite.signs:
                if t["only"] in (-1, mood):
                    sc.sign(t["text"], np.array(t["pos"], float) + shift, t["height"], t["hex"], t["yaw"])
            for l in suite.lights:
                sc.light(np.array(l["pos"], float) + shift, l["strength"], l["radius"], l["rgb"])
            slug = name.lower().replace(" ", "-")
            pv.render(sc, np.array(eye, float) + shift, np.array(target, float) + shift,
                      os.path.join(out_dir, "suite-%d-%s-%s.png" % (index + 1, slug, view)), interior=inside)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--preview", metavar="DIR", help="also render preview images into DIR")
    ap.add_argument("--suite-previews", metavar="DIR", help="render only the themed suites into DIR")
    ap.add_argument("--header", default=HEADER, help="where to write ThemeData.h")
    ap.add_argument("--suite-header", default=SUITE_HEADER, help="where to write SuiteData.h")
    args = ap.parse_args()
    kits = [make() for make in KITS]
    for name, kit in zip(NAMES, kits):
        assert not kit.lights, "%s: theme kits have no lights, they can't be hidden with the kit" % name
        assert all(not p["solid"] and p["parent"] == art.SITE and p["only"] == -1 for p in kit.pieces), name
    with open(args.header, "w", newline="\n") as f:
        f.write(header(kits))
    print("Wrote %s: %s" % (os.path.relpath(args.header, ROOT),
                            ", ".join("%s %d pieces" % (n, len(k.pieces)) for n, k in zip(NAMES, kits))))
    suites = [make() for make in SUITES]
    for name, suite in zip(SUITE_NAMES, suites):
        assert all(not p["solid"] and p["parent"] in (ALWAYS, CALM, ACTING) and p["only"] == -1 for p in suite.pieces), name
    with open(args.suite_header, "w", newline="\n") as f:
        f.write(suite_header(suites))
    print("Wrote %s: %s" % (os.path.relpath(args.suite_header, ROOT),
                            ", ".join("%s %d pieces" % (n, len(k.pieces)) for n, k in zip(SUITE_NAMES, suites))))
    if args.preview:
        render(kits, args.preview)
    if args.preview or args.suite_previews:
        render_suites(suites, args.preview or args.suite_previews)


if __name__ == "__main__":
    main()
