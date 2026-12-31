"""M3 additions to the fixed 256-image sprite store. All lettering is original."""
from pathlib import Path
import sys

import arena_art
from art import Canvas

# Five columns per glyph, most significant pixel at the top.
FONT = {
    'A': '3f4848483f', 'B': '7f49494936', 'C': '3e41414122', 'D': '7f4141413e',
    'E': '7f49494941', 'F': '7f48484840', 'G': '3e4141492e', 'H': '7f0808087f',
    'I': '41417f4141', 'J': '024141417e', 'K': '7f08142241', 'L': '7f01010101',
    'M': '7f2010207f', 'N': '7f2010087f', 'O': '3e4141413e', 'P': '7f48484830',
    'Q': '3e4145433f', 'R': '7f484c4a31', 'S': '3249494926', 'T': '40407f4040',
    'U': '7e0101017e', 'V': '7c0201027c', 'W': '7f0204027f', 'X': '6314081463',
    'Y': '60100f1060', 'Z': '4345495161', '0': '3e4549513e', '1': '11217f0101',
    '2': '2345494931', '3': '2241494936', '4': '0c14247f04', '5': '7949494946',
    '6': '3e49494926', '7': '4047485060', '8': '3649494936', '9': '324949493e',
    ' ': '0000000000',
}


def letters(pic, text, scale, x, y):
    ink = []
    for char in text:
        for col, bits in enumerate(bytes.fromhex(FONT[char])):
            for row in range(7):
                if bits & (64 >> row):
                    ink.append((x + col * scale, y + row * scale, 7 if row < 3 else 6))
        x += 6 * scale
    for x, y, _ in ink:
        pic.box(x-1, y-1, scale+2, scale+2, 1)
    for x, y, color in ink:
        pic.box(x, y, scale, scale, color)


def generate(directory):
    arena_art.generate(directory)
    path = directory / 'sprites.hex'
    data = path.read_text(encoding='ascii').split()
    assert len(data) == 65536 and set(data[200*256:]) == {'0'}

    def put(index, pic):
        for x in range(0, pic.w, 16):
            assert 200 <= index < 256
            data[index*256:(index+1)*256] = [format(p, 'x') for p in pic.block(x, 0, 16)]
            index += 1

    for i, char in enumerate('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'):
        glyph = Canvas(16, 16)
        letters(glyph, char, 2, 1, 1)
        put(200+i, glyph)
    # Two descriptors per heading. The summary screen fits in one sprite list.
    for i, word in enumerate(('SCORE', 'BEST', 'TIME', 'DODGE', 'SEALS', 'WAVE', 'LIFE', 'CLEAN')):
        label = Canvas(32, 16)
        letters(label, word, 1, 1, 4)
        put(236+i*2, label)
    for i in range(2):
        arrow = Canvas(16, 16)
        arrow.ink(3, 2, '11 171 1771 17771 177771 1777771 166661 16661 1661 161 11'
                  if not i else '111111111111 166666666661 177777777771 111111111111')
        put(252+i, arrow)
    empty = Canvas(16, 16)
    empty.ink(2, 3, '.1111..1111 133331133331 132223322231 132222222231 132222222231 '
              '.1322222231 ..13222231 ...132231 ....1331 .....11')
    put(254, empty)
    colon = Canvas(16, 16)
    colon.ink(1, 3, '1111 1771 1771 1111 .... .... 1111 1661 1661 1111')
    put(255, colon)
    path.write_text(''.join(v+'\n' for v in data), encoding='ascii')


if __name__ == '__main__':
    generate(Path(sys.argv[1]))
