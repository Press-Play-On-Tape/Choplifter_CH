#!/usr/bin/env python3
"""Draws the first version of art/*.png.

    python3 scripts/draw_art.py                  only the PNGs that are missing
    python3 scripts/draw_art.py Tank_1 ...       those again, over what is there
    python3 scripts/draw_art.py --force          all of them (loses your edits!)

You only need this to get a picture back as it first was: to change the art,
edit the PNGs and run scripts/make_art.py. The helicopter, barracks,
hostages, explosions and logo are the Arduboy game's own pictures
(Choplifter/Images), coloured. The rest is drawn here.
"""
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parent))
from make_art import ART, CLEAR, ROOT, palette_of  # noqa: E402

SRC = ROOT / "Choplifter" / "Images"
KEY = {".": 15, "K": 0, "W": 1, "n": 2, "p": 3, "m": 4, "O": 5, "S": 6, "s": 7, "L": 8, "D": 9,
       "R": 10, "Y": 11, "G": 12, "g": 13, "C": 14}
K, W, SAND, SAND_DK, SILVER, SLATE, RED, YELLOW, GREEN, GREEN_DK, CYAN = 0, 1, 6, 7, 8, 9, 10, 11, 12, 13, 14
SKY_LOW, ORANGE = 4, 5
OUT = {}


# --- helpers ------------------------------------------------------------------------

def art(text):
    rows = [r.strip() for r in text.splitlines() if r.strip()]
    w = max(map(len, rows))
    return [[KEY[c] for c in r.ljust(w, ".")] for r in rows]


def blank(w, h, c=CLEAR):
    return [[c] * w for _ in range(h)]


def original(name):
    """An Arduboy picture: '#' white, 'x' black, ' ' clear."""
    im = Image.open(SRC / f"{name}.png").convert("RGBA")
    return [[" " if (p := im.getpixel((x, y)))[3] < 128 else "#" if p[0] > 127 else "x" for x in range(im.width)]
            for y in range(im.height)]


def outline(px, c=K):
    """A line of c round the picture, where it is clear."""
    h, w = len(px), len(px[0])
    out = [r[:] for r in px]
    for y in range(h):
        for x in range(w):
            if px[y][x] == CLEAR and any(0 <= y + j < h and 0 <= x + i < w and px[y + j][x + i] != CLEAR
                                         for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                out[y][x] = c
    return out


# --- the helicopter: 38 x 24 ------------------------------------------------------------

STANCES = [  # name, original body, its rotor's pictures
    ("Side_1", "Heli_01"), ("Side_2", "Heli_02"), ("Side_3", "Heli_03"), ("Side_4", "Heli_04"), ("Side_5", "Heli_05"),
    ("Side_6", "Heli_06"), ("Turn_1", "Heli_Turn_07"), ("Turn_2", "Heli_Turn_08"), ("Turn_3", "Heli_Turn_09"),
    ("Front", "Heli_Turn_10"), ("Front_Lean_1", "Helicopter_FO_Turn_11"), ("Front_Lean_2", "Helicopter_FO_Turn_12"),
    ("Back_1", "Helicopter_Bkwd_13"), ("Back_2", "Helicopter_Bkwd_14"), ("Back_3", "Helicopter_Bkwd_15"),
    ("Back_4", "Helicopter_Bkwd_16"), ("Back_5", "Helicopter_Bkwd_17"),
    ("Swing_1", "Helicopter_MovTurn_18"), ("Swing_2", "Helicopter_MovTurn_19"), ("Swing_3", "Helicopter_MovTurn_20"),
]


def helicopter(src, tail):
    s = original(src)
    h, w = len(s), len(s[0])
    out = blank(w, h)
    xs = [x for y in range(h) for x in range(w) if s[y][x] == "#"]
    right = max(xs)
    glass = {(x, y) for y in range(h) for x in range(w) if s[y][x] == "x"}
    top_glass = min((y for _, y in glass), default=0)
    for x in range(w):
        col = [y for y in range(h) if s[y][x] != " "]
        if not col:
            continue
        # The body is the column's first run down; what comes under a gap is the skids.
        run = [col[0]]
        for y in col[1:]:
            if y != run[-1] + 1:
                break
            run.append(y)
        for y in col:
            if (x, y) in glass:
                c = W if y == top_glass else CYAN
            elif y not in run:
                c = SLATE
            elif y == run[0]:
                c = W
            elif y >= run[-1] - 1 and len(run) > 4:
                c = SLATE if y == run[-1] else SILVER
            else:
                c = W if y - run[0] < len(run) // 3 else SILVER
            out[y][x] = c
        if tail and x > right - 5 and len(run) > 1:
            for y in run:
                out[y][x] = RED
        elif tail and right - 9 <= x <= right - 8:
            for y in run[1:]:
                out[y][x] = RED
    # A red cross on the side.
    if tail == 2:
        gx = max(x for x, _ in glass) + 6
        gy = max(y for _, y in glass)
        for i, j in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)):
            if out[gy + j][gx + i] != CLEAR:
                out[gy + j][gx + i] = RED
    return outline(out)


def rotor(name, n):
    f = SRC / f"{name}_{n:02d}.png"
    if not f.exists():
        return blank(38, 24)
    return [[W if c == "#" else CLEAR for c in r] for r in original(f.stem)]


for i, (stance, src) in enumerate(STANCES):
    side = stance.startswith(("Side", "Back"))
    OUT[f"Heli_{stance}"] = helicopter(src + "_00", 2 if side else 1 if stance in ("Turn_1", "Turn_2", "Swing_1", "Swing_3") else 0)
    for n in range(1, 5):
        OUT[f"Rotor_{stance}_{n}"] = rotor(src, n)

OUT["Jet"] = art("""
.....................DD.
...................DDDK.
.........CCK.....DDGDK..
......KKCWCCKKKDDGGDK...
..KKGGGGGGGGGGGGGGGDDOY.
KGGGGGGGGGGGGGGGGGgggORY
..KKgggggDDDDDggggggKOY.
.......KDDDDDDDK.KKK....
........KKKKKKK.........
""")
OUT["Missile_1"] = art("""
.WWWWLOY.
RWLLLLROY
.DDDDDO..
""")
OUT["Missile_2"] = art("""
.WWWWLO..
RWLLLLRY.
.DDDDDOYO
""")


# --- tanks: 29 x 16, and the turrets that go over them, 29 x 8 (upright 29 x 11) ---------------------------
#
# A side view, facing base (right): a hull with a sloped nose, over a running
# track. The turret's bottom row lies on the hull's top one (row 8).

HULL = """
.............................
.............................
.............................
.............................
.............................
.............................
.............................
.............................
..KKKKKKKKKKKKKKKKKKKKKK.....
.KDDKGGGGGGGGGGGGGGGGGGGKK...
.KGGGGGGGGGGGGGGGGGGGGGGGGKK.
KggKgggggKgggggKgggggKgggYgK.
.............................
.............................
.............................
.............................
"""

# The track's outer edge, clockwise from the top left, and what is inside it.
TRACK = ([(1, 12), (0, 12), (0, 13), (1, 14), (2, 15)] + [(x, 15) for x in range(3, 26)] +
         [(26, 15), (27, 14), (28, 13), (28, 12), (27, 12)])


def tank(phase):
    out = art(HULL)
    for y in range(12, 16):                     # the dark behind the wheels
        for x in range(max(1, y - 13), 28 - max(0, y - 13)):
            out[y][x] = K
    for i, (x, y) in enumerate(TRACK):          # a link is 4 pixels, seen along the ground: the other picture is half a link on
        out[y][x] = K if y == 15 and (i + phase) % 4 == 0 else SLATE
    for x in (2, 25):                           # sprocket and idler, off the ground
        out[12][x], out[12][x + 1], out[13][x], out[13][x + 1] = SILVER, SLATE, SLATE, SLATE
    for x in range(6, 23, 4):                   # five road wheels
        for dx, dy, c in ((0, 12, GREEN), (1, 12, GREEN), (-1, 13, GREEN), (0, 13, SILVER), (1, 13, SLATE),
                          (0, 14, GREEN_DK), (1, 14, GREEN_DK)):
            out[dy][x + dx] = c
    return out


TURRET = """
.............................
.............................
.........KKK.................
........KGGGKKKKKK...........
.......KGGGGGGGGGGKK.........
......KGGGGGGGGGGGGgK........
......KgggDDggggggggK........
.......KKKKKKKKKKKKK.........
"""

# The gun, from the turret to the muzzle, lit from above: (x, y, colour).
GUNS = [
    [(18, 4), (19, 3), (20, 3), (21, 2), (22, 1), (23, 1), (24, 0)],
    [(16, 3), (17, 2), (17, 1), (18, 0)],
    [(14, 3), (14, 2), (14, 1), (14, 0)],
]


def turret(gun, taller=0):
    out = blank(29, taller) + art(TURRET)
    gun = [(x, y + taller) for x, y in gun] + [(gun[-1][0], y) for y in reversed(range(taller))]
    along = 1 if gun[0] != GUNS[0][0] else 0          # the gun is two pixels thick: side by side if it is steep
    metal = blank(29, 8 + taller)
    for i, (x, y) in enumerate(gun):
        metal[y][x] = SILVER
        metal[y + 1 - along][x + along] = SLATE
    for y, row in enumerate(outline(metal)):
        for x, c in enumerate(row):
            if c != CLEAR and not (c == K and out[y][x] != CLEAR):
                out[y][x] = c
    return out


OUT["Tank_1"] = tank(0)
OUT["Tank_2"] = tank(2)
for n in range(3):
    OUT[f"Tank_Turret_{n + 1}"] = turret(GUNS[n], 3 if n == 2 else 0)


# --- barracks: 30 x 16 -------------------------------------------------------------------

def barracks(src, burnt):
    s = original(src)
    out = blank(30, 16)
    for y, row in enumerate(s):
        for x, c in enumerate(row):
            roof = y <= 5 - 0 and any(s[j][x] != " " for j in range(y)) is False or y - min(
                (j for j in range(16) if s[j][x] != " "), default=99) in (0, 1)
            if c == "#":
                out[y][x] = (SLATE if burnt else RED) if roof else SAND
            elif c == "x":
                out[y][x] = K if 9 <= x <= 20 and y > 3 else SAND_DK
    return outline(out)


OUT["Barracks_Shut"] = barracks("Dormitory_01", False)
OUT["Barracks_Open"] = barracks("Dormitory_02", True)
OUT["Fire_1"] = art("""
...R....
...RR...
..RRO.R.
.RROOR..
.ROYORR.
RROYYOR.
ROYWYOR.
.ROYYOR.
""")
OUT["Fire_2"] = art("""
....R...
.R.RR...
..ROR...
..ROORR.
.RROYOR.
.ROYYORR
.ROYWYOR
.ROYYOR.
""")
OUT["Fire_3"] = art("""
..R.....
..RR.R..
.RROR...
..ROORR.
RROYYOR.
ROYYYOR.
ROYWYORR
.ROYYOR.
""")


# --- hostages: the shirt (silver) becomes another colour in the game ------------------------

def hostage(src, lying=False):
    s = original(src)
    out = blank(len(s[0]), 11)
    for y in range(11):
        for x, c in enumerate(s[y]):
            if c != "#":
                continue
            if lying:
                out[y][x] = SILVER if 3 < x < 8 else ORANGE if x >= 8 else SLATE
            else:
                out[y][x] = K if y == 0 and x > 2 else ORANGE if y < 3 else SILVER if y < 7 else SLATE
    return out


for n in range(1, 5):
    OUT[f"Hostage_Run_{n}"] = hostage(f"Hostage_{n:02d}")
OUT["Hostage_Wave_1"] = hostage("Hostage_05")
OUT["Hostage_Wave_2"] = hostage("Hostage_06")
OUT["Hostage_Down"] = hostage("Hostage_07", True)


# --- explosions ----------------------------------------------------------------------------

def explosion(src, hot):
    s = original(src)
    h, w = len(s), len(s[0])
    out = blank(w, h)
    cx, cy = w / 2, h / 2
    for y in range(h):
        for x in range(w):
            if s[y][x] == "#" or (h > 8 and s[y][x] == "x"):
                d = ((x - cx) / cx) ** 2 + ((y - cy) / cy) ** 2
                c = [W, YELLOW, ORANGE, RED][min(3, int(d * 4 + (3 - hot) * .8))]
                out[y][x] = c if s[y][x] == "#" else RED if hot > 1 else SLATE
    return out


for n in range(1, 3):
    OUT[f"Spark_{n}"] = explosion(f"Explosion_{n:02d}", 3 - n)
for n in range(3, 7):
    OUT[f"Blast_{n - 2}"] = explosion(f"Explosion_{n:02d}", 6 - n)


# --- the base: 128 x 34. The ground's line is its row 19, as the original's ------------------

def base():
    im = Image.new("P", (128, 34), CLEAR)
    d = ImageDraw.Draw(im)
    # The pad, in perspective, with its H and lights.
    d.polygon([(16, 19), (112, 19), (127, 30), (0, 30)], fill=SLATE)
    d.line([(16, 19), (112, 19)], fill=SILVER)
    d.line([(0, 30), (127, 30)], fill=K)
    d.line([(0, 31), (127, 31)], fill=SAND_DK)
    d.line([(20, 21), (4, 28)], fill=YELLOW)
    d.line([(56, 21), (52, 28)], fill=YELLOW)
    d.line([(20, 21), (56, 21)], fill=YELLOW)
    d.line([(4, 28), (52, 28)], fill=YELLOW)
    d.line([(29, 22), (24, 27)], fill=W)
    d.line([(42, 22), (39, 27)], fill=W)
    d.line([(27, 24), (41, 24)], fill=W)
    # The building.
    d.rectangle((63, 9, 107, 21), fill=K)
    d.rectangle((64, 12, 106, 20), fill=SILVER)
    d.rectangle((64, 18, 106, 20), fill=SLATE)
    d.rectangle((62, 9, 108, 11), fill=W)
    d.line([(62, 11), (108, 11)], fill=RED)
    for x in (67, 72, 77, 90, 95, 100):
        d.rectangle((x, 13, x + 3, 16), fill=K)
        d.rectangle((x, 13, x + 3, 15), fill=CYAN)
        d.point((x, 13), fill=W)
    d.rectangle((83, 13, 87, 20), fill=K)
    d.rectangle((84, 14, 86, 20), fill=YELLOW)
    # A roof hut and an aerial.
    d.rectangle((94, 4, 103, 8), fill=SLATE)
    d.line([(94, 4), (103, 4)], fill=SILVER)
    d.line([(99, 0), (99, 3)], fill=SILVER)
    d.point((99, 0), fill=RED)
    d.line([(73, 0), (73, 8)], fill=SILVER)          # the flag's pole: Flag_1..4 go on it
    return [[im.getpixel((x, y)) for x in range(128)] for y in range(34)]


OUT["Base"] = base()


def flag(phase):
    bump = [0, 0, 1, 1, 1, 0, 0, 0, 1, 1, 1, 0]
    px = blank(12, 8)
    for x in range(12):
        dy = bump[(x + phase * 3) % 12] if x > 1 else 0
        for y in range(7):
            px[y + dy][x] = CYAN if x < 5 and y < 4 else RED if y % 2 == 0 else W
    return px


for n in range(1, 5):
    OUT[f"Flag_{n}"] = flag(4 - n)


# --- the land ----------------------------------------------------------------------------------

def ridge(seed, h, lo, hi, step, colour, lit=None):
    """128 wide, and its ends meet."""
    r = random.Random(seed)
    knots = [r.uniform(lo, hi) for _ in range(128 // step)]
    knots.append(knots[0])
    px = blank(128, h)
    tops = []
    for x in range(128):
        k, f = x // step, (x % step) / step
        jag = 0 if x % step == 0 else r.choice((0, 0, 0, 1))
        tops.append(int(round(knots[k] * (1 - f) + knots[k + 1] * f)) - jag)
    for x in range(128):
        for y in range(h - tops[x], h):
            px[y][x] = colour
        if lit is not None and tops[(x + 1) % 128] <= tops[x]:
            for y in range(h - tops[x], min(h, h - tops[x] + 2)):
                px[y][x] = lit
    return px


OUT["Hills_Far"] = ridge(7, 24, 5, 23, 16, 3)
OUT["Hills_Near"] = ridge(11, 12, 2, 11, 8, SAND_DK, SAND)
OUT["Cactus"] = art("""
...KKK...
...KGgK..
KKKKGgK..
KGKKGgKKK
KGKKGgKGK
KGGGGgKGK
KKKKGgGGK
...KGgKK.
...KGgK..
...KGgK..
""")
OUT["Rock"] = art("""
...KKKK....
..KLLLDKK..
.KLLLDDDDK.
KLLDDDDDDDK
""")
OUT["Cloud"] = art("""
........WWWWW...............
.....WWWWWWWWWW....WWW......
...WWWWWWWWWWWWWWWWWWWWW....
.WWWWWWWWWWWWWWWWWWWWWWWWWW.
LLLLWWWWWWWWLLLLLWWWWWLLLLLL
..LLLLLLLLLLLLLLLLLLLLLLL...
""")
OUT["Moon"] = art("""
....YYYYY....
..YYWWWWWYY..
.YWWWWWWWWWY.
.YWWWYYWWWWY.
YWWWWYYWWWWWY
YWWWWWWWWWWWY
YWWWWWWWWYWWY
YWWYWWWWWWWWY
YWWWWWWWWWWWY
.YWWWWWYYWWY.
.YWWWWWYYWWY.
..YYWWWWWYY..
....YYYYY....
""")


def post(h, w):
    px = blank(w, h)
    for y in range(h):
        for x in range(w):
            if y in (0, h // 2) or x in (0, w - 1) or (w > 6 and x in (1, w - 2)):
                px[y][x] = SILVER if x < w // 2 else SLATE
    return px


for n, (h, w) in enumerate(((5, 3), (7, 4), (9, 6), (12, 8), (16, 10)), 1):
    OUT[f"Fence_{n}"] = post(h, w)


# --- lettering and icons --------------------------------------------------------------------------

def logo(src):
    s = original(src)
    h, w = len(s), len(s[0])
    big = blank(w + 4, h + 4)
    for y in range(h):
        for x in range(w):
            if s[y][x] == "#":
                big[y + 1][x + 1] = W if y < 3 else YELLOW if y < 6 else ORANGE if y < 10 else RED
    out = outline(big)
    for y in range(len(out) - 1, 1, -1):            # a shadow, down and right
        for x in range(len(out[0]) - 1, 1, -1):
            if out[y][x] == CLEAR and big[y - 2][x - 2] != CLEAR:
                out[y][x] = K
            elif out[y][x] == CLEAR and out[y - 1][x - 1] == K and big[y - 1][x - 1] != CLEAR:
                out[y][x] = K
    return out


OUT["Title_Logo"] = logo("Choplifter")
OUT["The_End"] = logo("TheEnd")
OUT["Icon_Dead"] = art("""
..W..
WWWWW
..W..
..W..
..W..
""")
OUT["Icon_Aboard"] = art("""
.YYY.
YYYYY
YYYYY
.YYY.
..Y..
""")
OUT["Icon_Safe"] = art("""
RR.RR
RRRRR
RRRRR
.RRR.
..R..
""")
OUT["Icon_Heli"] = art("""
WWWWWWW..
...L....W
.CLLLLLWW
.LLLLL...
""")
OUT["Icon_Heli_Lost"] = art("""
DDDDDDD..
...D....D
.DDDDDDDD
.DDDDD...
""")
OUT["Arrow"] = art("""
Y..
YY.
YYY
YY.
Y..
""")
OUT["Warning"] = art("""
...RRR...
...RWR...
..RRWRR..
..RWWWR..
.RRWWWRR.
.RWWWWWR.
RRRRRRRRR
""")


def save(name, px):
    pal = palette_of(name)
    im = Image.new("P", (len(px[0]), len(px)))
    im.putpalette([v for c in pal for v in c] + [0] * (768 - 48))
    im.putdata([c for r in px for c in r])
    im.save(ART / f"{name}.png", transparency=CLEAR)


def main():
    names = [a for a in sys.argv[1:] if not a.startswith("-")]
    force = "--force" in sys.argv
    unknown = [n for n in names if n not in OUT]
    if unknown:
        sys.exit("no such picture: " + ", ".join(unknown))
    ART.mkdir(exist_ok=True)
    done = 0
    for name, px in OUT.items():
        if name in names or force or (not names and not (ART / f"{name}.png").exists()):
            save(name, px)
            done += 1
    print(f"{done} drawn, {len(OUT) - done} left alone")


if __name__ == "__main__":
    main()
