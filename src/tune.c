/* The tune of the title: two voices and drums, from the original's own lists.
 *
 * A list has the addresses of parts, and starts again after a 0. A part has pairs, a note
 * and its frames at 50 Hz. The original makes pulses by counting loops of 180 T-states: the
 * AY has the same pitch from 5.7 times that count. */
#include "game.h"

__sfr __banked __at 0xFFFD ay_select;
__sfr __banked __at 0xBFFD ay_value;

#define PITCHES 0x8002          /* the count of each note, from note 1 on */

typedef struct {
    uint16_t list, at;
    uint8_t left, loud;
} voice_t;

static voice_t voices[3];
static uint8_t fifths;

static void ay(uint8_t reg, uint8_t v)
{
    ay_select = reg;
    ay_value = v;
}

static uint16_t get2(uint16_t at)
{
    return orig_get(at) | (uint16_t)orig_get(at + 1) << 8;
}

/* The next part of the list. */
static void next(voice_t *v)
{
    uint16_t to = get2(v->list);

    if (!to) {
        v->list = get2(v->list + 2);
        to = get2(v->list);
    }
    v->list += 2;
    v->at = to;
}

void tune_start(void)
{
    static const uint16_t lists[2] = { 0x854B, 0x8553 };
    uint8_t i;

    for (i = 0; i != 3; ++i) {
        voices[i].list = lists[two] + (i ? i == 1 ? 0x3C : 0x72 : 0);
        voices[i].left = 1;
        voices[i].loud = 0;
        next(voices + i);
    }
    ay(7, 0x1C);                                /* tones on A and B, noise on C */
}

static void voice_beat(uint8_t n)
{
    voice_t *v = voices + n;
    uint8_t c;
    uint16_t p;

    if (--v->left) {
        if (v->loud > 9 && !(v->left & 3))
            --v->loud;
        ay(8 + n, v->loud);
        return;
    }
    for (;;) {
        c = orig_get(v->at);
        if (!(c & 0x80))
            break;
        c &= 0x7F;
        if (!c) {
            next(v);
            continue;
        }
        v->left = orig_get(v->at + 1);
        v->at += 2;
        if (c == 1) {                           /* a rest */
            v->loud = 0;
            ay(8 + n, 0);
            return;
        }
    }
    v->left = orig_get(v->at + 1);
    v->at += 2;
    p = (uint16_t)orig_get(PITCHES + c) * 57 / 10;
    ay(n * 2, (uint8_t)p);
    ay(n * 2 + 1, p >> 8);
    v->loud = 13;
    ay(8 + n, 13);
}

static void drum_beat(void)
{
    static const uint8_t deep[4] = { 0, 18, 2, 7 };
    voice_t *v = voices + 2;
    uint8_t c;

    if (--v->left) {
        v->loud = v->loud > 5 ? v->loud - 5 : 0;
        ay(10, v->loud);
        return;
    }
    while (!(c = orig_get(v->at) & 0x7F))
        next(v);
    v->left = orig_get(v->at + 1);
    v->at += 2;
    v->loud = c < 4 ? 14 : 0;
    if (c < 4)
        ay(6, deep[c]);
    ay(10, v->loud);
}

/* One frame of it. */
void tune_beat(void)
{
    if (sixty && ++fifths == 6) {
        fifths = 0;
        return;
    }
    voice_beat(0);
    voice_beat(1);
    drum_beat();
}
