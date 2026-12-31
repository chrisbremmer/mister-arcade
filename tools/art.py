"""Draw original Ember Vault art directly into the M1 ROM formats."""

from pathlib import Path
import sys


# Stone values 0..6, brass 7..9, accents A..B and cycling fire C..F.
BANKS = [
    "100e20 19172b 211f36 2d2b47 383752 484563 635774 713942 b06342 e79e55 994057 ff6634",
    "12101d 211a29 302037 422a40 553449 704355 8a5050 8c3b34 d76832 ffbe62 bf3231 ff7529",
    "0c0d19 121124 19182a 211f34 2a283e 373249 453e59 60333c 844445 b9704b 793145 d04e38",
    "0a0915 151126 251d39 352944 493650 665064 8d6970 793841 c7723b ffc16d ffa745 fff2b6",
    "0b0914 1d1120 38172a 652031 94252c c93921 fc6824 942232 e0421f ff9a31 ffcd45 fffabd",
    "101021 1a182a 232139 2b2945 383453 494567 5d5572 593245 895053 ce855c 995459 e8a461",
    "0c0d21 15132f 22203a 302e4e 424269 535885 7e82aa 773044 bb5353 e78263 64bfec b1fdff",
    "0c0c17 151326 231c34 332943 463956 5e4b66 826679 78363d bd6942 ffa75e ec4325 ffd676",
]
FIRE = " ff5221 ff8c1c ffcc3a ff8c1c"
BANKS = [bank + FIRE for bank in BANKS] + [
    "000000 0b0a1a 252138 53405b 7e6683 a4abb9 dbebee fffede 661532 b71a39 f33737 ff8234 924836 f9af45 58dde9 671b33",
    "000000 36203b 513044 63344b 8e4042 cb4a3a ff6737 ffbe55 762540 c0383d eb5536 ff922a b82c31 eb7831 f6aa5a 8b283e",
    "000000 0b0c23 191738 303563 3559a2 348bd1 28d5f5 a4f7f3 fefff4 3c2244 80505b cc7950 ffd47c f59439 fbdaf4 6d3aa2",
    "000000 4c3550 b2554f ff7536 ffb248 ffd569 fff7ac ffffff ffffff d98540 ffe3ba ffffff ffffff ffffff ffffff ffffff",
    "000000 0d0a1a 1d1429 431c38 8a2842 df392b fc7a26 ffd04a ffffa9 ffffff 2367d4 15bfec 94f9ff f5ffff 7e4e59 b77447",
    "000000 0a0916 241b2a 643042 8d4d3f d28442 ffd564 ffffbe 751a37 bc1734 f6323a ff9d76 ffffff 2786ce 51faff fbf6cf",
] + ["000000 " * 16] * 2


class Canvas:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.data = [0] * (w * h)

    def pixel(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.data[y * self.w + x] = c

    def box(self, x, y, w, h, c):
        for j in range(y, y + h):
            for i in range(x, x + w):
                self.pixel(i, j, c)

    def ink(self, x, y, rows):
        for j, row in enumerate(rows.split()):
            for i, color in enumerate(row):
                if color != '.':
                    self.pixel(x + i, y + j, int(color, 16))

    def block(self, x, y, n, flip_x=False, flip_y=False):
        xs = range(x, x + n)
        ys = range(y, y + n)
        return tuple(self.data[self.w * j + i]
                     for j in (ys[::-1] if flip_y else ys)
                     for i in (xs[::-1] if flip_x else xs))


def floor(variant):
    a = Canvas(16, 16)
    a.box(0, 0, 16, 15, 1)
    a.box(1, 0, 15, 14, 3)
    a.box(2, 0, 13, 1, 5)
    a.box(2, 1, 14, 1, 4)
    a.box(1, 1, 1, 11, 4)
    a.box(2, 13, 14, 1, 2)
    a.box(13, 12, 3, 1, 2)
    a.pixel(15, 0, 0)
    a.pixel(1, 13, 1)
    for k in range(6):
        a.box((k * 9 + variant * 4) % 13 + 2, (k * 7 + variant) % 10 + 2,
              1 + k % 3, 1, 4 if k < 2 else 2)
    if variant == 1:
        a.ink(7, 0, '01 201 .201 .15 .15 25 2')
    if variant == 2:
        a.ink(1, 6, '1 015 20015 405201111111111 ..5..4455544455')
    return a


def wall():
    a = Canvas(32, 56)
    for j in range(7):
        for i in range(-1, 2):
            x, y = i * 16 + (j % 2) * 8, j * 8
            a.box(x, y + 1, 15, 7, 2)
            a.box(x + 1, y + 1, 13, 1, 3)
            a.box(x + 9, y + 2, 4, 1, 1)
    for y, height in [(0, 6), (40, 4), (45, 6), (52, 2)]:
        a.box(0, y, 32, height, 1)
        a.box(0, y, 31, 1, 5)
        a.box(2, y + 1, 29, 1, 3)
        a.box(3, y, 10, 1, 6)
    for k in range(8):
        a.box(2 + k, 13 - k, 28 - 2 * k, 27 + k, 3)
        a.box(4 + k, 14 - k, 24 - 2 * k, 26 + k, 1)
        a.box(6 + k, 15 - k, 20 - 2 * k, 25 + k, 0)
    for x in (1, 28):
        a.box(x, 14, 3, 26, 4)
        a.box(x, 15, 1, 24, 5)
        a.box(x - 1, 36, 5, 3, 3)
        a.box(x - 1, 35, 5, 1, 6)
        a.box(x - 1, 13, 5, 1, 8)
    a.box(8, 29, 16, 11, 2)
    a.box(11, 31, 10, 9, 3)
    a.box(1, 0, 30, 17, 1)
    a.box(1, 0, 30, 1, 3)
    for x in (5, 26):
        a.pixel(x, 12, 3)
        a.pixel(x, 23, 8)
        a.pixel(x - 1, 30, 7)
    a.ink(7, 18, """
    ...........7
    ..........7c
    .........7d7
    .....7..7dc
    .....c7.cc7
    .....cd7dc77.7
    .....cddcc7.7c
    ....7dceedd7cc
    ...7ccceedccdc
    ...cdddeeeeddc7
    ...cddeeebeeddc
    ...7deebbbbeed7
    ....debbabbbe7
    ....7debbbbad
    .9888aaaaaaa8889
    .7b99999999999b7
    ..7888888888887
    ...77799999777
    ....788888887
    .....7777777
    ......89898
    ......77877
    .......898
    .......787
    ......79897
    .......797
    ........8
    """)
    return a


def gate():
    # Left half. The mirrored join forms the center seam of the iron doors.
    a = Canvas(48, 56)
    for x in range(0, 48, 8):
        a.box(x, 0, 7, 48, 2)
        a.box(x, 3, 7, 1, 3)
    for x in range(48):
        y = max(0, 33 - x)
        a.box(x, y, 1, 48-y, 1)
        a.box(x, y, 1, 1, 6)
        a.box(x, y+1, 1, 2, 4)
        a.box(x, y+3, 1, 2, 3)
        a.box(x, y+6, 1, 4, 5 if (x % 5) else 1)
        a.box(x, y+11, 1, 1, 9)
        a.box(x, y+12, 1, 1, 7)
        a.box(x, y+15, 1, 33-y, 0)
        if x < 20:
            a.box(x, 20, 1, 19, 1)
    for x in range(0, 18, 4):
        a.box(x, 3, 3, 2, 3)
    a.ink(40, 0, """
    11111111
    17899999
    .1778333
    ..176655
    ..176543
    ...17543
    ...17133
    ....1755
    ....1789
    .....178
    ......17
    .......1
    """)
    for x in (26, 32, 38, 44):
        y = max(18, 53-x)
        a.box(x, y, 4, 48 - y, 2)
        a.box(x, y, 1, 48 - y, 3)
        a.box(x + 2, y - 2, 1, 5, 4)
        a.pixel(x + 2, y - 3, 8)
    for y in (24, 40):
        a.box(23, y, 24, 4, 0)
        a.box(23, y, 24, 1, 5)
        a.box(23, y + 1, 24, 1, 3)
        for x in (26, 31, 36, 41, 46):
            a.pixel(x, y + 1, 8)
    for k in range(10):
        a.box(25 + 2*k, 25 + k, 3, 2, 1)
        a.box(25 + 2*k, 25 + k, 2, 1, 8 if k % 2 else 6)
    a.box(47, 11, 1, 37, 7)
    a.ink(39, 20, """
    ........9
    .......79
    ......179
    .....1789
    ....17897
    ...178971
    ..178971c
    .178971ce
    178971ceb
    179711cbb
    .17971ceb
    ..17971ce
    ...17971c
    ....17971
    .....1797
    ......179
    .......17
    ........8
    """)
    for x in (0, 13):
        a.box(x, 10, 9, 38, 1)
        a.box(x + 1, 10, 7, 38, 4)
        a.box(x + 2, 10, 2, 38, 5)
        a.box(x + 5, 10, 2, 38, 3)
        for y in (9, 17, 38, 43):
            a.box(x - 1, y, 11, 4, 1)
            a.box(x - 1, y, 11, 1, 8)
            a.box(x, y + 1, 9, 1, 7)
            a.box(x, y, 4, 1, 9)
    for i in range(3):
        a.box(2, 48 + 3*i, 46, 2, 3)
        a.box(3, 48 + 3*i, 45, 1, 6)
        a.pixel(17 + 9 * i, 48 + 3*i, 2)
    return a


def spillway():
    a = Canvas(40, 56)
    a.box(0, 0, 40, 56, 1)
    for x in (0, 32):
        a.box(x, 16, 8, 40, 3)
        a.box(x+1, 20, 6, 34, 2)
        a.box(x+2, 20, 1, 34, 4)
        for y in (16, 20, 38, 44, 49):
            a.box(x, y, 8, 2, 0)
            a.box(x, y, 7, 1, 5)
    for i in range(12):
        x, y = i+8, 29-i
        a.box(x, y, 40-2*x, 56-y, 0)
        a.box(x, y, 40-2*x, 2, 6)
        a.box(x, y+3, 40-2*x, 2, 7)
        a.box(x, y+6, 40-2*x, 1, 8)
        a.box(x, y+9, 40-2*x, 1, 2)
    a.box(8, 48, 24, 8, 7)
    a.box(9, 50, 22, 6, 8)
    a.box(10, 51, 20, 3, 12)
    a.box(9, 53, 22, 3, 10)
    for x in range(10, 31, 5):
        a.box(x, 31, 2, 22, 2)
        a.box(x, 42, 1, 10, 7)
        a.pixel(x, 51, 13)
    a.box(8, 31, 24, 3, 2)
    a.box(9, 31, 22, 1, 4)
    a.ink(16, 21, '...89 ..8997 .89bb97 89bbbb97 .89bb97 ..8997 ...89')
    return a


def channel():
    a = Canvas(40, 80)
    # Broken crust, glowing hairline cracks and ripples along the flow.
    for y in range(80):
        for x in range(8, 32):
            u = x + (y//5) + (y//7) * 3
            v = (u + (y % 7)//3) % 14
            c = (4, 4, 5, 6, 13, 12, 6, 5, 5, 4, 3, 4, 5, 6)[v]
            a.pixel(x, y, c if 10 <= x <= 29 else 3)
    for i in range(10):
        y = 8 * i
        a.ink(12 + (i * 5) % 13, y, '.fe eabf ..fc')
        a.ink(10 + (i * 4) % 13, y+4, '..5 54234 .434')
        if i in (2, 4, 9):
            a.ink(16-i//3, y-4, """
                  ....6cdde
                  ..6d55445dc
                  .fd432223345
                  .e431122213465
                  .63332223234
                  ...44434
                  """)
        for x in (0, 32):
            a.box(x, y, 8, 8, 0)
            a.box(x + 1, y, 6, 7, 2)
            a.box(x + 1, y, 6, 1, 4)
            a.box(x + (6 if x == 0 else 1), y, 1, 7, 6)
        a.box(35, y, 3, 6, 1)
    for y in (10, 58):
        a.ink(0, y, '223334567 2112334567 21112234567 2112334567 223334567')
    return a


def pillar():
    a = Canvas(24, 48)
    a.box(0, 0, 24, 48, 2)
    for i in range(12):
        x = min(i, 11-i)
        h = 2 if i < 2 else 0
        a.box(i, 8+h, 24 - 2*i, 32, (1, 2, 3, 4, 6, 5)[x])
    for k in range(9):
        a.box(0, 16 + 2*k, 2, 1, 3)
        a.box(22, 16 + 2*k, 2, 1, 3)
    for y, w in [(3, 20), (10, 22), (14, 18), (32, 18), (36, 22), (40, 24), (44, 24)]:
        x = 12 - w//2
        a.box(x, y, w, 4, 1)
        a.box(x + 1, y, w-2, 1, 6)
        a.box(x + 2, y+1, w-4, 2, 4)
        a.box(x + 2, y, w//3, 1, 9 if w < 22 else 5)
        a.box(x + 3, y+1, w//3, 1, 5)
    a.ink(3, 0, """
    .....78888887
    ...789999999987
    .1789998888999871
    179998777777899971
    178877777777778871
    178877777777778871
    179998777777899971
    .1789998888999871
    ...789999999987
    .....78888887
    """)
    a.ink(6, 13, """
    179988889971
    .1799889971
    ..17899871
    ...178871
    ....1771
    .....11
    ....1881
    ...189981
    ..18977981
    .1897cc7981
    1897cbbc7981
    .1897cc7981
    ..18977981
    ...189981
    ....1881
    .....77
    .....99
    .....88
    """)
    return a


def sigil():
    # Quarter of the inlaid, foreshortened seal, reflected in both axes.
    a = Canvas(56, 40)
    for j in range(40):
        for i in range(56):
            x, y = 55 - i, 39 - j
            radius = 4*x*x + 9*y*y
            c = 3
            if radius > 11200:
                c = 1 if j % 8 == 7 or i % 16 == 0 else 3
            elif radius > 10600:
                c = 1
            elif radius > 10100:
                c = 5
            elif radius > 9400:
                c = 2
            elif radius > 9000:
                c = 8
            elif radius > 6950:
                c = 7 if (i + 2*j) % 10 < 2 else 2
            elif radius > 6550:
                c = 9
            elif radius > 6000:
                c = 1
            elif radius > 5650:
                c = 5
            elif radius < 1000:
                c = 2
            elif (x + 2*y) % 27 == 0:
                c = 4
            if x + 2*y < 40 and 2*x + y < 62:
                c = 7 if x + 2*y >= 37 or 2*x + y >= 59 else 2
            if 2*x + 3*y < 40:
                c = 8 if 2*x + 3*y >= 36 else 3
            if 4*x + y < 34 or x + 5*y < 49:
                c = 7 if x < y else 8
            if 2*x + 3*y < 70 and x > y and x + y > 18 and x + 4*y <= 39:
                c = 9 if x + 4*y > 35 else 7
            if 2*x + 3*y < 20:
                c = 8 if 2*x + 3*y >= 15 else 1
            a.pixel(i, j, c)
    a.ink(49, 1, """
    .....17
    ....178
    ...1789
    ..17897
    .178971
    1789718
    .178971
    ..17897
    ...1789
    ....178
    .....17
    """)
    return a


def ledge():
    a = Canvas(32, 24)
    for y in (0, 3, 12, 16, 21):
        a.box(0, y, 31, 2, 2)
        a.box(1, y, 29, 1, 5 if y < 15 else 3)
        a.box(3, y, 9, 1, 6 if y < 15 else 4)
    for x in (3, 10, 17, 24):
        a.ink(x, 5, '..7 .787 78387 73237 .737 ..7')
    return a


def room():
    cells, walls = [0] * 1200, [0] * 1200
    tile_numbers = {}

    def stamp(pic, x, y, bank, fx=False, fy=False, front=0):
        for row in range(pic.h//8):
            for col in range(pic.w//8):
                tile = pic.block(col*8, row*8, 8)
                index = tile_numbers.setdefault(tile, len(tile_numbers))
                i = x + (pic.w//8 - 1 - col if fx else col)
                j = y + (pic.h//8 - 1 - row if fy else row)
                cells[40*j+i] = (index | bank << 8 | fx << 12 | fy << 13
                                 | (row < front) << 14)

    floors = [floor(i) for i in range(5)]
    for y in range(7, 27, 2):
        for x in range(5, 35, 2):
            edge = min(x-5, 33-x)
            bank = 1 if edge < 2 else 2 if edge == 2 or y == 25 else 0
            if y == 7 and edge in (2, 6):
                bank = 1
            stamp(floors[(x*13 ^ y*57 ^ x*y) % 5], x, y, bank)
    for i in range(1200):
        x, y = i % 40, i // 40
        walls[i] = int(not (5 <= x < 35 and 7 <= y < 27)
                       or (x in (7, 8, 9, 30, 31, 32) and y in (12, 13, 21, 22)))
    for i in (5, 9, 27, 31):
        stamp(wall(), i, 0, 3, i >= 20)
    for i in range(0, 40, 4):
        stamp(ledge(), i, 27, 7, i >= 20)
    for x, flip in ((0, False), (35, True)):
        stamp(spillway(), x, 0, 3, flip)
        stamp(channel(), x, 7, 4, flip, flip)
        stamp(channel(), x, 17, 4, flip, not flip)
    # Dark iron drops finish the arch where the door meets the wall.
    jamb = Canvas(8, 56)
    jamb.box(0, 0, 8, 56, 1)
    jamb.box(0, 18, 8, 22, 2)
    for i in range(6):
        jamb.ink(1, 10+i*5, '.741 4717 1717 .741 .17')
    for i in (40, 45, 52):
        jamb.box(0, i, 8, 1, 5)
    for x in (13, 26):
        stamp(jamb, x, 0, 3, x == 26)
    # A small ward cast into the sill in the foreground.
    ward = Canvas(24, 24)
    ward.box(0, 0, 24, 24, 1)
    for i in range(7):
        ward.box(i, 1+i, 24-2*i, 17, 2 + (i % 4))
    ward.ink(5, 0, """
    ......99
    .....7997
    ....789987
    ...78977987
    ..7897cc7987
    .7897ceed7987
    7897cebbec7987
    7897cebbec7987
    .7897deec7987
    ..7897cc7987
    ...78977987
    ....789987
    .....7997
    ......88
    .....7887
    ......77
    """)
    for i in (1, 7, 30, 36):
        stamp(ward, i, 27, 3, i >= 20)

    # Set the sockets for the crystals into the pavement.
    socket = Canvas(24, 16)
    socket.box(0, 0, 24, 16, 3)
    socket.box(0, 0, 24, 1, 4)
    socket.box(0, 15, 24, 1, 0)
    for row, w in enumerate((7, 9, 11, 12, 12, 11, 9, 7)):
        socket.box(12-w, row+2, 2*w, 1, 7)
        socket.box(14-w, row+2, 2*w-4, 1, 1)
    socket.box(5, 9, 14, 1, 8)
    socket.box(6, 2, 12, 1, 8)
    socket.pixel(2, 5, 9)
    socket.pixel(21, 5, 9)

    foot = Canvas(32, 8)
    foot.box(0, 0, 32, 8, 3)
    foot.box(0, 7, 32, 1, 1)
    foot.box(8, 0, 1, 7, 1)
    foot.box(24, 0, 1, 7, 1)
    foot.box(4, 0, 28, 3, 2)
    foot.box(2, 0, 26, 4, 1)
    foot.box(1, 0, 24, 2, 0)
    seal = sigil()
    for flip in (False, True):
        stamp(gate(), 20 if flip else 14, 0, 3, flip)
        for fy in (False, True):
            stamp(seal, 20 if flip else 13, 17 if fy else 12, 5, flip, fy)
        for y in (8, 17):
            stamp(foot, 29 if flip else 7, y+6, 0, flip)
            stamp(pillar(), 30 if flip else 7, y, 7, flip, front=2)
    for x in (11, 26):
        stamp(socket, x, 12, 0)
    assert len(tile_numbers) <= 256, len(tile_numbers)
    tiles = [c for tile in tile_numbers for c in tile]
    return tiles + [0] * (16384 - len(tiles)), cells, walls


def knight(pose):
    # Feet at (16, 30). Each cel is addressed in four adjacent 16x16 slots.
    a = Canvas(32, 32)
    swing, dash = pose in (6, 7), pose == 8
    run = pose in (2, 3, 4, 5)
    y = (0, 1, 0, 1, 0, 1, 1, 2, 3)[pose]
    x = 1 if run or swing else 3 if dash else 0
    cape = 0 if run or dash else 3
    a.ink(cape, y+13, """
    ..........188881
    ........189999981
    .....18899aa99881
    ...189aa99999881
    ..189aa999889881
    .18999888889981
    188889999999981
    ...18999989981
    ..18999889981
    .18998889881
    18881118881
    """)
    foot = (0, 0, -3, 1, 3, 0, -1, -2, -4)[pose]
    for xpos, rise in ((10 + foot, 2 if pose == 3 else 0),
                       (17 - foot, 2 if pose == 5 else 0)):
        a.ink(xpos, 24 - rise, """
        .12221
        .13421
        .14421
        .122221
        .135541
        1111111
        """)
    a.ink(9+x, y+13, """
    .....111111
    ...116767651
    ..16dcbdddcb1
    .16cabbbbba41
    .134889998841
    .122343432221
    ..1255656431
    ..1234553431
    ..1cccddcc21
    .14223222141
    .15421112151
    .121.....121
    """)
    a.ink(6+x, y+15, """
    ...11111
    ..1677651
    .16dddc41
    .1c545c31
    .12232221
    ..155431
    ..123221
    ...1111
    """)
    # Ivory helmet and dark eye slit.
    a.ink(7+x, y+4, """
    ......11111111
    ....11566776651
    ...1566777776651
    ..156677776676551
    ..166777766765541
    .1567766667655441
    .1566655556544431
    .1455544445443311
    .133441111d111121
    .123541ee1d1ee11
    ..12451115c51141
    ..12456556565541
    ...123465151541
    .....112433331
    ........11111
    """)
    a.ink(3+x, y, """
    ...111111111
    .11899aaaa9911
    189aaaabbbbaa91
    .1899811189bba91
    .1881.....189aa1
    .181.......18cc1
    181........1ddc1
    """)
    if swing:
        a.ink(18, 16+y, """
        .........11111
        ....1.11566671
        ...1d15677771
        ....c5445651
        .114d322111
        15441c1
        12321d1
        .111.1
        """)
    elif dash:
        a.ink(0, 21, """
        1111111111111.1
        .1766666664441d1
        ..17777777776cd1
        ...11111111111c1
        ..............1
        """)
    else:
        a.ink(19, 7+y, """
        ..........1
        .........171
        ........1761
        ........1751
        .......17641
        .......1751
        ......17641
        ......1751
        .....17641
        .....1751
        ....17641
        ..111651
        ..1ddc411
        ...1cdddc1
        ..15411d1
        ..1331.1
        .1c11
        1d1
        .1
        """)
    return a


def hud(store):
    heart = Canvas(16, 16)
    heart.ink(2, 3, """
    .1111..1111
    156651156651
    16cba55aaa51
    15baaaaaa951
    149aaaaa9941
    .149aaa9941
    ..14999941
    ...148841
    ....1441
    .....11
    """)
    store(60, heart)
    for step in range(10):
        bar = Canvas(16, 16)
        bar.box(0, 3, 15, 9, 1)
        bar.box(1, 4, 13, 7, 5)
        bar.box(1, 4, 13, 1, 7 if step == 9 else 6)
        bar.box(2, 5, 11, 5, 2)
        bar.box(3, 6, step, 3, 5)
        bar.box(3, 6, step, 2, 6)
        bar.box(3, 6, step, 1, 7)
        store(61 + step, bar)
    pause = Canvas(16, 16)
    pause.box(0, 0, 16, 16, 1)
    for x in (3, 9):
        pause.box(x, 3, 4, 11, 5)
        pause.box(x, 3, 4, 9, 6)
        pause.box(x, 3, 4, 2, 7)
    store(71, pause)
    digits = ('75557', '26227', '71747', '71717', '55711',
              '74717', '74757', '71111', '75757', '75717')
    for i, rows in enumerate(digits):
        a = Canvas(16, 16)
        a.box(0, 0, 6, 7, 1)
        for y, bits in enumerate(rows):
            for x in range(3):
                if int(bits) & (4 >> x):
                    a.pixel(1+x, 1+y, 15)
        store(72+i, a)
    gem = Canvas(16, 16)
    gem.ink(3, 2, """
    ....11
    ...1ce1
    ..1eced1
    .1eecedd1
    1eeeceedd1
    1ceeeceee1
    .1edeeed1
    ..1deed1
    ...1ed1
    ....11
    """)
    store(82, gem)


def sprites():
    slots = [(0,) * 256] * 256

    def store(index, pic):
        for row in range(pic.h // 16):
            for col in range(pic.w // 16):
                slots[index] = pic.block(16*col, 16*row, 16)
                index += 1

    for pose in range(9):
        store(pose*4, knight(pose))
    for frame in range(4):
        a = Canvas(16, 16)
        a.box(1, 13, 14, 2, 1)
        a.box(3, 15, 10, 1, 1)
        a.ink(0, 10, """
        ....1bccccb1
        ..19ba9999ab91
        .19ca322223ac91
        .199bbbaabbb991
        ..111999999111
        """)
        if frame < 3:
            a.ink(2, 0, """
            .....77
            ....7686
            ...766865
            ..76668554
            .7666785543
            788887765543
            476657777643
            .4655476543
            ..46547653
            ..43547653
            ...435765
            ....4376
            .....56
            """)
            if frame == 1:
                a.ink(1, 0, '..7 ..8 78887 ..8 ..7')
            if frame == 2:
                a.ink(4, 3, '...1 ...17 ..17 .17 177111 ....17 .....17')
        store(40+frame, a)
    shadow = Canvas(16, 16)
    for y, w in enumerate((4, 6, 8, 8, 6, 4)):
        shadow.box(8-w, 5+y, 2*w, 1, 1)
    store(44, shadow)
    for i, rows in enumerate((
            '....6 ....7 ....7 ....8 677898776 ....8 ....7 ....7 ....6',
            '.....c ....cc ....cb ...cbb ..bcba ..bba .bba .aa a',
            '....e .eeeefee eeefffefe .eee..eee .......e')):
        a = Canvas(16, 16)
        a.ink(4, 4, rows)
        store(45+i, a)
    for direction in range(3):
        a = Canvas(32, 32)
        for j in range(32):
            for i in range(32):
                x, y = i-15, j-15
                along, cross = ((x+8, y), (8-y, x), (x-y, x+y))[direction]
                if direction == 2:
                    # Rotate the crescent around the origin near the hand.
                    along = (along*181)//256 + 8
                    cross = cross*181//256
                radius = along*along + cross*cross
                if along > 0 and 230 + abs(cross)*10 <= radius < 420:
                    a.pixel(i, j, 8 if radius < 330 else 9 if radius < 385 else 7)
                elif 150 < radius < 200 and along > 11:
                    a.pixel(i, j, 6)
        store(48+direction*4, a)
    hud(store)
    return [c for cel in slots for c in cel]


def generate(directory):
    directory.mkdir(parents=True, exist_ok=True)
    tiles, cells, walls = room()
    palette = [int(c, 16) for bank in BANKS for c in bank.split()]
    for name, values, count, digits in (
            ('tiles', tiles, 16384, 1), ('map', cells, 1200, 4),
            ('solid', walls, 1200, 1), ('sprites', sprites(), 65536, 1),
            ('palette', palette, 256, 6)):
        assert len(values) == count and max(values) < 16**digits
        (directory / (name + '.hex')).write_text(
            ''.join(f'{v:0{digits}x}\n' for v in values), encoding='ascii')


if __name__ == '__main__':
    generate(Path(sys.argv[1]))
