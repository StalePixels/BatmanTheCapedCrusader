"""The colours. A ramp is 8 shades, from dark to light, in the Next's levels 0 to 7.

Layer 2 and the sprites have palettes of their own. Indexes 16 to 71 are the same in both:
the small pictures use them everywhere.

Layer 2: 0 black, 1 to 7 fills (never drawn), 8 to 15 the page and the faint panels,
         72 to 223 the ramps of the level.
Sprites: 72 to 103 Batman, 104 to 167 the foes of the part. 227 is clear.
"""
CLEAR = 227


def ramp(*stops):
    """8 shades between the stops, each (r, g, b) in 0 to 7."""
    out = []
    for i in range(8):
        f = i * (len(stops) - 1) / 7
        k = min(int(f), len(stops) - 2)
        a, b, f = stops[k], stops[k + 1], f - k
        out.append(tuple(int(a[c] + (b[c] - a[c]) * f + 0.5) for c in range(3)))
    return out


COMMON = {
    'grey':    ramp((0, 0, 0), (3, 3, 3), (7, 7, 7)),
    'blue':    ramp((0, 0, 1), (0, 1, 5), (4, 6, 7)),
    'gold':    ramp((1, 0, 0), (5, 3, 0), (7, 6, 1), (7, 7, 5)),
    'red':     ramp((1, 0, 0), (5, 0, 0), (7, 2, 1), (7, 6, 5)),
    'green':   ramp((0, 1, 0), (0, 4, 1), (3, 6, 1), (6, 7, 4)),
    'cyan':    ramp((0, 1, 1), (0, 3, 4), (1, 6, 6), (6, 7, 7)),
    'magenta': ramp((1, 0, 1), (4, 0, 4), (7, 2, 6), (7, 6, 7)),
}
COMMON_FIRST = 16

SPRITES = {
    # Batman
    'suit':    ramp((1, 1, 2), (3, 3, 4), (5, 5, 6), (7, 7, 7)),
    'cape':    ramp((0, 0, 1), (0, 1, 3), (1, 2, 5), (3, 5, 7)),
    'skin':    ramp((2, 1, 0), (5, 3, 2), (7, 5, 4), (7, 7, 6)),
    'belt':    ramp((2, 1, 0), (5, 3, 0), (7, 6, 0), (7, 7, 4)),
}
FOES = {
    1: {                                        # the Penguin and his men
        'coat':  ramp((0, 0, 1), (1, 1, 2), (2, 2, 4), (4, 4, 6)),
        'white': ramp((2, 2, 3), (4, 4, 5), (6, 6, 7), (7, 7, 7)),
        'violet': ramp((1, 0, 2), (3, 1, 4), (5, 2, 6), (7, 5, 7)),
        'khaki': ramp((1, 1, 0), (2, 3, 1), (4, 4, 2), (6, 6, 4)),
        'face':  ramp((2, 1, 0), (5, 3, 2), (7, 5, 4), (7, 7, 6)),
        'steel': ramp((0, 1, 1), (2, 2, 3), (4, 5, 5), (7, 7, 7)),
        'boot':  ramp((1, 0, 0), (2, 1, 0), (4, 2, 1), (6, 4, 2)),
        'beak':  ramp((2, 1, 0), (6, 3, 0), (7, 5, 0), (7, 7, 3)),
    },
    2: {                                        # the Joker and his clowns
        'coat':  ramp((1, 0, 2), (3, 0, 4), (5, 1, 6), (7, 4, 7)),
        'white': ramp((2, 2, 3), (4, 4, 5), (6, 6, 7), (7, 7, 7)),
        'violet': ramp((1, 0, 1), (3, 0, 3), (5, 2, 5), (7, 5, 7)),
        'khaki': ramp((0, 1, 0), (0, 3, 1), (2, 6, 1), (6, 7, 4)),
        'face':  ramp((3, 2, 2), (5, 5, 4), (7, 7, 6), (7, 7, 7)),
        'steel': ramp((0, 1, 1), (2, 2, 3), (4, 5, 5), (7, 7, 7)),
        'boot':  ramp((1, 0, 0), (4, 0, 0), (7, 1, 0), (7, 5, 3)),
        'beak':  ramp((2, 1, 0), (6, 2, 0), (7, 5, 0), (7, 7, 3)),
    },
}

# The materials of each level, in the order of their indexes from 72 on.
ROCK = ramp((0, 0, 1), (1, 1, 2), (3, 2, 3), (5, 5, 5))
CAVE = {
    'rock':    ROCK,
    'crystal': ramp((0, 1, 2), (0, 3, 4), (1, 6, 6), (6, 7, 7)),
    'moss':    ramp((0, 1, 0), (1, 3, 0), (3, 5, 1), (6, 7, 3)),
    'lamp':    ramp((2, 1, 0), (5, 3, 0), (7, 6, 0), (7, 7, 5)),
    'metal':   ramp((0, 0, 1), (2, 2, 3), (5, 5, 6), (7, 7, 7)),
    'panel':   ramp((0, 1, 1), (1, 2, 3), (2, 5, 6), (5, 7, 7)),
    'led':     ramp((0, 1, 0), (0, 4, 0), (2, 7, 1), (6, 7, 5)),
    'cable':   ramp((1, 1, 1), (2, 2, 2), (4, 4, 3), (6, 6, 5)),
}
LEVELS = {
    (1, 0): CAVE,
    (2, 0): CAVE,
    (1, 1): {                                   # the town
        'brick':  ramp((1, 0, 0), (3, 1, 1), (5, 2, 1), (6, 4, 3)),
        'stone':  ramp((1, 1, 1), (3, 3, 3), (5, 5, 4), (7, 7, 6)),
        'night':  ramp((0, 0, 1), (0, 0, 3), (2, 1, 5), (5, 3, 6)),
        'light':  ramp((2, 1, 0), (5, 3, 0), (7, 6, 1), (7, 7, 5)),
        'wall':   ramp((1, 1, 2), (2, 3, 4), (4, 5, 6), (6, 7, 7)),
        'tin':    ramp((0, 1, 2), (1, 3, 4), (3, 5, 6), (6, 7, 7)),
        'roof':   ramp((1, 0, 1), (2, 2, 3), (4, 3, 4), (6, 5, 6)),
        'edge':   ramp((0, 1, 1), (1, 3, 3), (3, 5, 5), (5, 7, 7)),
    },
    (1, 2): {                                   # the mansion
        'paper':  ramp((0, 1, 1), (0, 3, 3), (1, 4, 4), (4, 6, 6)),
        'wood':   ramp((1, 0, 0), (3, 1, 0), (5, 3, 1), (7, 5, 3)),
        'stone':  ramp((2, 1, 1), (4, 3, 3), (6, 5, 5), (7, 7, 7)),
        'gold':   ramp((2, 1, 0), (5, 3, 0), (7, 6, 1), (7, 7, 5)),
        'sofa':   ramp((2, 0, 1), (4, 0, 1), (6, 2, 2), (7, 5, 4)),
        'night':  ramp((0, 0, 1), (0, 0, 3), (1, 1, 5), (3, 3, 7)),
        'steel':  ramp((0, 0, 1), (2, 2, 3), (5, 5, 6), (7, 7, 7)),
        'fire':   ramp((2, 0, 0), (6, 1, 0), (7, 4, 0), (7, 7, 3)),
        'green':  ramp((0, 1, 0), (0, 3, 1), (2, 6, 2), (5, 7, 5)),
    },
    (1, 3): {                                   # the warehouse and the office
        'plaster': ramp((2, 2, 1), (4, 4, 3), (5, 5, 4), (7, 7, 6)),
        'crate':  ramp((2, 1, 0), (4, 2, 0), (6, 4, 1), (7, 6, 3)),
        'steel':  ramp((0, 1, 2), (1, 2, 4), (2, 4, 6), (5, 7, 7)),
        'plant':  ramp((0, 1, 0), (0, 3, 0), (2, 5, 1), (5, 7, 3)),
        'white':  ramp((1, 1, 1), (3, 3, 4), (6, 6, 6), (7, 7, 7)),
        'rust':   ramp((1, 0, 0), (3, 1, 0), (5, 2, 1), (7, 4, 2)),
        'dark':   ramp((0, 0, 0), (1, 1, 1), (3, 3, 2), (5, 5, 4)),
        'glass':  ramp((0, 1, 2), (0, 2, 4), (2, 4, 6), (6, 7, 7)),
    },
    (2, 1): {                                   # the fair
        'canvas': ramp((3, 2, 0), (5, 4, 0), (7, 6, 1), (7, 7, 5)),
        'red':    ramp((2, 0, 0), (4, 0, 0), (7, 1, 0), (7, 5, 3)),
        'girder': ramp((0, 1, 2), (2, 2, 3), (4, 4, 5), (7, 7, 7)),
        'night':  ramp((0, 0, 1), (0, 0, 2), (1, 1, 5), (3, 3, 7)),
        'paint':  ramp((0, 1, 2), (0, 3, 4), (1, 6, 6), (6, 7, 7)),
        'pink':   ramp((2, 0, 1), (5, 0, 3), (7, 2, 5), (7, 6, 7)),
        'green':  ramp((0, 1, 0), (0, 4, 1), (3, 7, 1), (6, 7, 4)),
        'wood':   ramp((1, 0, 0), (3, 1, 0), (5, 3, 1), (7, 5, 3)),
    },
    (2, 2): {                                   # the sewer
        'brick':  ramp((1, 0, 0), (3, 0, 0), (5, 1, 0), (7, 3, 1)),
        'deep':   ramp((0, 0, 1), (0, 0, 2), (1, 1, 4), (2, 3, 6)),
        'stone':  ramp((1, 1, 1), (3, 3, 2), (5, 5, 4), (7, 7, 6)),
        'slime':  ramp((0, 1, 1), (0, 3, 2), (1, 6, 4), (5, 7, 6)),
        'pipe':   ramp((0, 1, 1), (1, 3, 3), (2, 5, 5), (5, 7, 7)),
        'bone':   ramp((2, 1, 0), (5, 4, 1), (7, 6, 2), (7, 7, 6)),
        'green':  ramp((0, 1, 0), (0, 4, 1), (3, 7, 1), (6, 7, 4)),
        'bomb':   ramp((2, 1, 0), (5, 3, 0), (7, 6, 1), (7, 7, 5)),
    },
    (2, 3): {                                   # the house of fun
        'card':   ramp((0, 1, 2), (1, 3, 4), (2, 5, 6), (5, 7, 7)),
        'gold':   ramp((3, 2, 0), (5, 4, 0), (7, 6, 1), (7, 7, 5)),
        'panel':  ramp((1, 1, 1), (3, 3, 4), (5, 5, 5), (7, 7, 7)),
        'lips':   ramp((2, 0, 0), (4, 0, 0), (7, 1, 1), (7, 5, 4)),
        'teeth':  ramp((2, 2, 3), (4, 4, 5), (6, 6, 6), (7, 7, 7)),
        'green':  ramp((0, 1, 0), (0, 4, 1), (3, 7, 1), (6, 7, 4)),
        'pink':   ramp((2, 0, 1), (5, 0, 3), (7, 2, 5), (7, 6, 7)),
        'dark':   ramp((0, 0, 0), (1, 0, 1), (2, 1, 3), (4, 3, 5)),
    },
}
LEVEL_FIRST = SPRITE_FIRST = 72

# What a fill below 8 looks like: the shades from the top of a room to its bottom.
FILLS = {
    (1, 1): {1: ('night', 2, 7)},
    (1, 2): {1: ('night', 3, 5), 2: ('paper', 5, 3)},
    (1, 3): {1: ('steel', 6, 4), 2: ('plaster', 6, 4)},
    (2, 1): {1: ('night', 3, 6)},
    (2, 3): {1: ('gold', 6, 3), 2: ('card', 6, 3)},
}


def firsts(table, first):
    return {name: first + 8 * i for i, name in enumerate(table)}


def palette(*parts):
    """256 colours from {name: ramp} tables, each with its first index."""
    out = [(0, 0, 0)] * 256
    for table, first in parts:
        for i, r in enumerate(table.values()):
            out[first + 8 * i:first + 8 * i + 8] = r
    out[CLEAR] = (7, 0, 6)
    return out


def level_palette(part, n):
    return palette((COMMON, COMMON_FIRST), (LEVELS[part, n], LEVEL_FIRST))


def sprite_palette(part):
    return palette((COMMON, COMMON_FIRST), (SPRITES, SPRITE_FIRST), (FOES[part], SPRITE_FIRST + 32))


def rgb(colour):
    return tuple(c * 255 // 7 for c in colour)
