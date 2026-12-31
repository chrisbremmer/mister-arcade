"""The Three Seals. Original 4-bit cels in the unused Ember Vault ROM space."""

import sys
from pathlib import Path

import art
from art import Canvas


# Bellbreaker has the same ramp layout as the silver knight, with brass
# plates, a lapis cloak and a turquoise enamel inlay.
BRASS = '000000 0b0919 252039 663439 9d5040 d38243 ffb74b fff3b0 ' \
        '1b2551 244682 238eb5 57f3ef 605773 b6c8d9 5dfff0 cd3941'
# The forge ramp runs from oxblood to lemon, followed by cold core light.
FORGE = '000000 090913 251b35 4d364d 906171 e19c86 ffd983 fffbd4 ' \
        '75172c c52a32 ff4a17 ff9e22 14547e 149cc9 55ecfa ebffff'


def knight(pose, heavy):
    a = Canvas(32, 32)
    # Match the ground contact and cadence of the training knight.
    wind, hit, dash = pose == 6, pose == 7, pose == 8
    run = 2 <= pose < 6
    y = (0, 1, 0, 1, 0, 1, 1, 2, 3)[pose]
    x = 3 if dash else -1 if wind else 1 if run or hit else 0
    cape = 0 if run or dash else 3
    a.ink(cape, 12+y, """
        ..........18888881
        .......18899aa9981
        ....1889aaaa99981
        ..189aaa998898881
        .189991188998881
        1881..1899998881
        ......19aa998881
        ...1889aa998881
        .189aa988888881
        18888118898881
        .....188811881
        ....181....11
    """)
    foot = (0, 0, -3, 1, 3, 0, -1, -2, -4)[pose]
    for xpos, rise in ((10 + foot, 2 if pose == 3 else 0),
                       (17 - foot, 2 if pose == 5 else 0)):
        a.ink(xpos, 23 - rise, """
            .12221
            .15321
            .16421
            .13321
            .122221
            .165541
            1111111
        """)
    a.ink(9+x, 13+y, """
        ....111111111
        ...11567676541
        ..165544d54541
        .1653555655531
        .1524552425421
        .122344643421
        ..12234443221
        ..1cccddccc11
        ..12217812241
        .145418915541
        .152189981321
        .12118888111
    """)
    if heavy:
        a.ink(6+x, 1+y, """
            ........11111
            ......115776511
            .....1567dd67651
            .11.15665dd556651.1
            .16116655cc45566116
            .1775465cddc4564771
            ..1675155dd4551571
            ...17666577566661
            ....145554445551
            ....132211511221
            ....123be151eb21
            ....153114541131
            ....154656665641
            .....1545353541
            ......15434341
            .......145541
            ........1111
        """)
        a.ink(4+x, 15+y, """
            ...11111111
            ..1677777651
            .165555555641
            16543ddc34561
            1543cebdc3451
            16433cd333451
            1554444445551
            .16665556661
            ..114444411
            ...111111
        """)
        # A banded mallet. The head travels from overhead to ground level.
        hx, hy = ((12, 0) if wind else (20, 20) if hit else
                  (0, 17) if dash else (20, 5+y))
        if dash:
            a.box(7, 20, 13, 4, 1)
            a.box(7, 21, 11, 2, 5)
        elif hit:
            a.ink(15, 17+y, '1111 155411 14455411 .11445541 ...114451 .....111')
        else:
            for k in range(17):
                px = hx + 5 + (k//4 if wind else -k//4)
                a.box(px-1, hy+6+k, 5, 1, 1)
                a.box(px, hy+6+k, 3, 1, 4 if k % 3 else 6)
        a.ink(hx, hy, """
            .11......11
            167111111761
            175677776571
            16554dd45561
            1543dbbd3451
            1543dbbd3451
            16444dd44461
            155566665551
            144133331441
            .11.1111.11
        """)
        a.ink(19, 18+y, '.1111 167651 154441 12331 .111')
    else:
        a.ink(7+x, 3+y, """
            .......11111
            .....116776611
            ....15677777651
            ...1566777776651
            ..156677666665541
            .1566665666555441
            .1555554555444331
            ..1444411111d1111
            ..12354ee11cd1ee1
            ...12451115cc511
            ...1245665666541
            ....12345515541
            ......11344431
            ........11111
        """)
        a.ink(2+x, y, """
            ...111111111
            .11899aaaa9911
            189aaaabbbbaa91
            .1899811189bba91
            .1881.....189aa1
            .181.......18cc1
            181........1ddc1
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
        # Reverse grip on the off hand. The two edges glow through the dash.
        a.ink(0, (15 if dash else 17)+y, """
            11
            17d11
            .1b7dd11.1
            ..119b7ddc1
            .....119cd551
            .......1c5421
            ........d111
        """)
        if hit or dash:
            a.ink(17, 16+y, """
                .....1
                ....1d111111111
                ...1dc7777777d1
                .1155cdbbbb91
                16441d11111
                1421.1
                .11
            """)
        else:
            a.ink(19 if not wind else 18, 9+y-(4 if wind else 0), """
                ..........11
                ..........71
                .........1d1
                ........17b1
                ........1d91
                .......17b1
                ......17d91
                ......1db1
                ...1.17b1
                ..1d1db91
                ...1cdc11
                ..1551dd1
                ..1421.1
                .1c11
                1d1
                .1
            """)
    return a


def hound(state):
    a = Canvas(16, 16)
    if state == 5:
        a.ink(0, 3, """
            .....b.......6
            ..a......9
            .......6...a
            .b...19....b
            .....1a1..19
            ...18.b11.a1
            .119819b8a9a11
            1288918a9b9a9b1
            1123289918811111
            ..11111111
        """)
        return a
    # Coiled, bounding, and recoiling silhouettes keep the snout visible.
    y = (2, 1, 4, 0, 2)[state]
    if state == 3:
        a.ink(0, 8, '...11111111 1a9a84343231111 1811221222289b1 11..11.11111111')
    elif state == 2:
        a.ink(0, 11, '.11111111 143249832111 1a1912118889111 .11111111111111')
    else:
        a.ink(1, 10, ("""
            .1111..1111
            14831..14821
            1931....19811
            1a911...1ab91
            11111...11111
        """ if state != 1 else """
            ..1111.111
            .18211.1211
            .191....1891
            1a911...11b91
            11111....1111
        """))
    a.ink(0, y+1, """
        ......1
        1...11a11
        191.1b9a1111
        1a11a981b3411
        18a9443814321
        .1883a32a8221
        ..14223982221
        .13221221111
        ..121.11
    """)
    a.ink(7, y, """
        1....11
        141.151
        15a1591
        .144331
        .1387711
        .12298a91
        ..1a67661
        ..189aa1
        ...1111
    """)
    if state in (2, 3):
        a.ink(8, y+4, '1ab777b1 1229aab1 .17b7b7 .1a66bb1 ..1ab661 ...1111')
    elif state == 4:
        a.ink(9, y+4, '177771 167761 195561')
    return a


def spitter(state):
    a = Canvas(16, 16)
    if state == 5:
        a.ink(0, 1, """
            ....e.....d
            ........e....6
            ..6...c..d
            .1.....f....14
            .151..eee..1651
            .141..dfd...141
            ..1..1cdc..1.1
            ....d.121.e
            ...131...151
            ...141.16.11
            ....1...1..c
        """)
        return a
    y = (2, 0, 1, 2, 1)[state]
    a.ink(0, y, """
        .......11
        11....1661....11
        151.11655611.151
        1651654114561561
        .151431dd134151
        .14131deed13141
        ..131ceffec131
        .1413ceffec1341
        165141deed141561
        141.151dd151.141
        11...156651...11
        ......1cc1
        .......de
        .......d
    """)
    if state == 2:
        a.ink(2, 1, '....cddc ..cddeeddc .cdeeffeedc cdeff77ffedc')
        a.ink(4, 5, '1deffed1 1effffe1 1ef77fe1 1effffe1 1deffed1')
    if state == 3:
        a.ink(4, y+4, '14cccc41 1c1dd1c1 1d1221d1 1c1221c1 1c1dd1c1 14cccc41')
    if state == 4:
        a.ink(4, y+4, '.16bb61 16bf77b1 1b7fff71 17fff7b1 1b77fb61 .16bb61')
    return a


def warden(state):
    a = Canvas(16, 32)
    if state == 5:
        a.ink(0, 15, """
            ......6......6
            ..6....b
            .14..b....9.11
            .15.....a...151
            ..1..1.6..1.141
            ...11a991....1
            ...14ab81.11
            .1151933114411
            165431111344561
            14439166a934441
            .1312a9b923131
            ..11211112111
            .155311113551
            14994211249941
            11111111111111
        """)
        return a
    # Dense, low body with a glowing grille. The anvil rises above the helm.
    y = (9, 8, 10, 11, 9)[state]
    for x, lift in ((2, state == 1), (9, state == 3)):
        a.ink(x, 26-int(lift), '14321 15231 14211 165541 111111')
    a.ink(0, y, """
        ..11..111...11
        ..151156511151
        ..165554455561
        ...1443333441
        ...1211111121
        ...1317677611
        ...1451111541
        .11154656645111
        1655114444115561
        1545611111165451
        144511a66a115441
        1331416bb6141331
        1221416aa6141221
        .11141baab14111
        .13441199114431
        .14356555565341
        .12112211221121
        .11541111114511
        ..121.1111.121
    """)
    if state == 2:
        a.ink(3, y+4, '1a976679a1 1aa7777aa1')
        a.box(1, 8, 3, 11, 1)
        a.box(12, 8, 3, 11, 1)
        a.box(2, 9, 1, 9, 5)
        a.box(13, 9, 1, 9, 5)
        a.ink(0, 0, """
            .11..........11
            1651111111111561
            1566666666666651
            15444ba66ab44451
            15433ab77ba33451
            15444ba66ab44451
            1455555555555541
            .11.11455411.11
            ......1441
            ......1441
        """)
    elif state == 4:
        a.ink(4, y+4, '15888851 14711741')
    else:
        hx, hy = (6, 22) if state == 3 else (6, y-7)
        if state != 3:
            a.box(13, hy+6, 3, 15, 1)
            a.box(14, hy+7, 1, 12, 6)
        a.ink(hx, hy, """
            .11....11
            1651111561
            1566666651
            1545665451
            153a66a351
            1439bb9341
            1445555441
            .11.11.11
        """)
    return a


def effects(frame):
    a = Canvas(16, 16)
    a.ink(2, 2, """
        .....11
        ...11dd11
        ..1deeeed1
        .1def77fed1
        .1ef7777fe1
        1def7777fed1
        1deff77ffed1
        .1deffffed1
        .1cdeeeedc1
        ..1cddddc1
        ...11cc11
        .....11
    """)
    if frame:
        a.ink(1, 1, '......e ...d..f...d .....ef .....f')
        a.ink(6, 10, '.ff .ef ..e ..d ..c')
    yield 180, a
    a = Canvas(16, 16)
    for y in range(16):
        for x in range(16):
            dx, dy = abs(2*x-15), abs(2*y-15)
            r = dx*dx + dy*dy
            if 110 <= r <= 202:
                a.pixel(x, y, 1 if r < 132 or r > 175 else 7 if frame else 11)
            if dx + dy <= 6 and (dx == 1 or dy == 1):
                a.pixel(x, y, 7 if frame else 10)
    yield 182, a
    a = Canvas(16, 16)
    a.ink(3, 0, """
        ..111111
        .19aaaa91
        .1ab77ba1
        .1ab77ba1
        .1ab77ba1
        .1ab77ba1
        ..1a77a1
        ..1abba1
        ...1111
        ..1aaaa1
        ..1a77a1
        ..1a77a1
        ...1111
    """)
    if frame:
        a.ink(0, 1, 'b..............b .6............6 ..7..........7')
    yield 184, a
    a = Canvas(16, 16)
    for x, y in ((0, 4+frame*3), (5, 7-frame*5), (10, 3+frame*3)):
        a.ink(x, y, '..6 .b7b 67776 .b7b ..6')
    yield 186, a
    a = Canvas(16, 16)
    for y in range(16):
        for x in range(16):
            dx, dy = 2*x-15, 2*y-15
            r = dx*dx + dy*dy
            if frame:
                if 118 <= r <= 242 and (x+2*y) % 5:
                    a.pixel(x, y, 11 if r < 164 else 10)
            elif r <= 76 or (r <= 212 and (abs(dx*dy) <= 14 or dx == dy)):
                a.pixel(x, y, 7 if r < 34 else 6 if r < 80 else 11)
    yield 188, a
    a = Canvas(16, 16)
    a.ink(2, 2, """
        ......e
        ......e
        ..c...f...c
        ...d..f..d
        ....eefe
        ....efffe
        eeffffffffff
        ....efffe
        ...d..f..d
        ..c...f...c
        ......e
        ......d
    """ if frame else '......e ......f ......e ......e .....efe ..deefffee ......e ......e')
    yield 190, a
    a = Canvas(32, 32)
    for y in range(32):
        for x in range(32):
            dx, dy = 2*x-31, 2*y-31
            radius = dx*dx + dy*dy
            if frame:
                if 780 <= radius <= 995 and (x+3*y) % 19 > 3:
                    a.pixel(x, y, 6 if radius < 865 else 10)
                elif 504 < radius < 659 and abs(dx*dy) < 210:
                    a.pixel(x, y, 11)
            elif 224 < radius < 499:
                a.pixel(x, y, 11 if radius < 297 else 7 if radius < 396 else 6)
            elif radius < 906 and abs(dx*dy) <= 30:
                a.pixel(x, y, 7)
    yield 192 + frame*3, a


def generate(directory):
    art.generate(directory)
    slots = [int(c, 16) for c in (directory / 'sprites.hex').read_text().split()]
    palette = (directory / 'palette.hex').read_text().split()
    assert not any(slots[84*256:200*256])
    assert not any(int(c, 16) for c in palette[224:])
    palette[224:] = BRASS.split() + FORGE.split()
    assert len(palette) == 256

    def store(index, pic):
        for y in range(0, pic.h, 16):
            for x in range(0, pic.w, 16):
                start = index*256
                assert 84 <= index < 200 and not any(slots[start:start+256])
                slots[start:start+256] = pic.block(x, y, 16)
                index += 1

    for pose in range(9):
        store(84 + 4*pose, knight(pose, False))
        store(120 + 4*pose, knight(pose, True))
    # Idle, step, warning, strike, hit reaction, destruction.
    for state in range(6):
        store(156 + state, hound(state))
        store(162 + state, spitter(state))
        store(168 + state*2, warden(state))
    for frame in range(2):
        for base, pic in effects(frame):
            store(base + frame, pic)

    (directory / 'sprites.hex').write_text(''.join(f'{c:x}\n' for c in slots),
                                           encoding='ascii')
    (directory / 'palette.hex').write_text(''.join(c+'\n' for c in palette),
                                           encoding='ascii')


if __name__ == '__main__':
    generate(Path(sys.argv[1]))
