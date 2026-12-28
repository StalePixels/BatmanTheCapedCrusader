/* The original's texts: letters, with codes below 32 that move and colour them. */
#include "view.h"

uint8_t say_x, say_y, say_attr;
static uint8_t say_left;

#define STEPS 0x8E70            /* the way from a letter to the next, for code 1 */

/* The arguments of each code. */
static const uint8_t args[32] = {
    2, 1, 1, 1, 2, 1, 2, 0, 0, 2, 1, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1 };

/* A letter of 8 x 8, twice as thick as in the ROM. It gets lighter to its foot. */
void letter(uint8_t c, uint8_t col, uint8_t row, uint8_t attr)
{
    const uint8_t *g = (const uint8_t *)(0x2000 + ((uint16_t)(uint8_t)(c - 32) << 3));
    uint8_t x = col << 3, y = row << 3, i, v, shade, ink = hues[attr & 7], paper = attr >> 3 & 7;
    uint8_t *d;

    if (c < 32 || c > 127)
        return;
    paper = paper ? hues[paper] + (paper == 7 ? 7 : 3) : 0;
    MAP(1, PAGE_FONT);
    for (i = 0; i != 8; ++i, ++y) {
        v = *g++;
        v |= v >> 1;
        shade = (attr & 7) ? ink + (attr & 0x40 ? 4 : 3) + (i >> 1 > 2 ? 2 : i >> 1) : 0;
        MAP(2, hidden + (y >> 5));
        d = (uint8_t *)(0x4000 | (uint16_t)(y & 31) << 8 | x);
        for (c = 0x80; c; c >>= 1, ++d)
            *d = v & c ? shade : paper;
    }
}

/* Other colours for the letters in a box of cells. The logo above row 8 keeps its own. */
static void colour(uint8_t x, uint8_t y, uint8_t to_x, uint8_t to_y, uint8_t attr)
{
    uint8_t n, i, ink = hues[attr & 7], w = (to_x - x + 1) << 3;
    uint8_t *d;

    if (y < 8)
        return;
    n = (to_y - y + 1) << 3;
    for (y <<= 3; n; --n, ++y) {
        MAP(2, hidden + (y >> 5));
        d = (uint8_t *)(0x4000 | (uint16_t)(y & 31) << 8 | (uint8_t)(x << 3));
        for (i = w; i; --i, ++d)
            if (*d)
                *d = ink + (*d & 7);
    }
}

void say(uint16_t at)
{
    uint16_t again = 0;
    uint8_t c, a, b, n = 0, dx = 1, dy = 0;

    say_attr = 0x47;
    say_left = 0;
    for (;;) {
        c = orig_get(at++);
        if (c == 0xFF)
            return;
        if (c >= 32) {
            letter(c, say_x, say_y, say_attr);
            say_x += dx;
            say_y += dy;
            continue;
        }
        a = orig_get(at);
        b = orig_get(at + 1);
        at += args[c];
        switch (c) {
        case 0: say_x = a; say_y = b; break;
        case 1: dx = orig_get(STEPS + a); dy = orig_get(STEPS + 1 + a); break;
        case 3: say_left = a; break;
        case 4:
            for (; b; --b, ++say_x)
                letter(a, say_x, say_y, say_attr);
            break;
        case 5: say_attr = a; break;
        case 11: case 10:
            rect(0, 0, 256, 192, a && c == 11 && a >> 3 & 7 ? hues[a >> 3 & 7] + 3 : 0);
            break;
        case 13: ++say_y; say_x = say_left; break;
        case 14: n = a; again = at; break;
        case 15: if (--n) at = again; break;
        case 16: say_left = say_x; break;
        case 17: say_x = a; break;
        case 18: say_y = a; break;
        case 19:                                /* boxes: two corners and a colour */
            for (; !((a = orig_get(at)) & 0x80); at += 5) {
                b = orig_get(at + 1);
                colour(a, b, orig_get(at + 2), orig_get(at + 3), orig_get(at + 4));
            }
            ++at;
            break;
        case 20: say_y += 2; say_x = say_left; break;
        }
    }
}

void *v_say_at(void)
{
    say(arg16);
    return 0;
}
