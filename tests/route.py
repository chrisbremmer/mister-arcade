"""One byte of digital controller input per game update."""
import sys

right, left, down, up, strike, dash, pause, debug = (1 << n for n in range(8))
route = [0]*600


def hold(first, length, keys):
    for frame in range(first, first+length):
        route[frame] |= keys


hold(10, 42, up)
hold(54, 1, strike)
hold(76, 1, strike)
hold(107, 22, left)
hold(115, 1, dash)
hold(130, 1, strike | right)
hold(153, 1, strike | right)
hold(179, 40, down | right)
hold(184, 1, dash)
hold(221, 1, pause)
hold(226, 12, up | strike)
hold(242, 1, pause)
hold(251, 41, right | up)
hold(275, 1, dash)
hold(297, 1, strike | left)
hold(320, 1, strike | left)
hold(341, 36, left)
hold(343, 1, dash)
hold(382, 1, debug)
hold(394, 1, debug)
hold(398, 110, down | left)
hold(403, 1, dash)
hold(445, 1, dash)
hold(510, 75, right)
hold(512, 1, dash)
hold(549, 1, dash)
hold(588, 1, strike | up)
if sys.argv[1:] == ['quick']:
    # The eight-frame regression also requests a hot reset before update 3.
    route = [right | dash, 0, 0, 0, strike, 0, 0, 0]
if sys.argv[1:] == ['endurance']:
    # Keep the 600-frame prefix, then vary direction and button edges
    # without resetting the machine or the audio accumulator.
    seed = 0x45F1
    for i in range(3000):
        seed = (1664525 * seed + 1013904223) & 0xffffffff
        if i % 17 == 0:
            direction = seed >> 28
        route.append(direction | (strike if seed % 23 == 0 else 0)
                     | (dash if seed % 43 == 0 else 0)
                     | (debug if i % 311 == 0 else 0)
                     | (pause if i % 701 in (55, 63) else 0))
print(*route, sep='\n')
