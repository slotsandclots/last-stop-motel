"""Room theme decor for Last Stop Motel.

Each theme sold on the desk computer's Themes page is a small kit of wall art,
a rug, a few props and a door plaque. This script is the source for those
pieces. It writes Source/LastStopMotel/ThemeData.h, which Themes.cpp places in
every guest room and shows when the room wears that theme. Change a kit here,
then run:

    python Tools/Art/room_themes.py                 # rewrite ThemeData.h
    python Tools/Art/room_themes.py --preview DIR   # also render preview PNGs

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


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--preview", metavar="DIR", help="also render preview images into DIR")
    ap.add_argument("--header", default=HEADER, help="where to write ThemeData.h")
    args = ap.parse_args()
    kits = [make() for make in KITS]
    for name, kit in zip(NAMES, kits):
        assert not kit.lights, "%s: theme kits have no lights, they can't be hidden with the kit" % name
        assert all(not p["solid"] and p["parent"] == art.SITE and p["only"] == -1 for p in kit.pieces), name
    with open(args.header, "w", newline="\n") as f:
        f.write(header(kits))
    print("Wrote %s: %s" % (os.path.relpath(args.header, ROOT),
                            ", ".join("%s %d pieces" % (n, len(k.pieces)) for n, k in zip(NAMES, kits))))
    if args.preview:
        render(kits, args.preview)


if __name__ == "__main__":
    main()
