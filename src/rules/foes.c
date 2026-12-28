/* The foes: two large ones, four small ones, and what they shoot. */
#include "rules.h"

uint8_t hunter_here(void);

#define FREE 0xFF
#define HUNTER_POSE 0x20

/* Two spans, each with its start and its width: 1 when they do not touch. */
uint8_t apart(uint8_t a, uint8_t wa, uint8_t b, uint8_t wb)
{
    return (uint8_t)(a + wa) < b || (uint8_t)(b + wb) < a;
}

void foes_none(void)
{
    uint8_t i;

    foe[0].kind = foe[1].kind = FREE;
    for (i = 0; i != 4; ++i) {
        small[i].kind = small[i].x = 0xFF;
        shot[i].dx = shot[i].x = shot[i].y = 0xFF;
    }
}

/* Where a foe comes in: the first way of the room, from a random one on. */
static uint8_t door_get(void)
{
    uint8_t n = two ? rnd[0] >> 6 : pass_n & 3;

    while (!(flags & AT(P.doors + (uint8_t)(n * 3))[0]))
        n = (n + 1) & 3;
    switch (n) {
    case 0:  return win_w - 0x10;
    case 1:  return 0xF8;
    case 2:  return door_a;
    default: return door_b;
    }
}

static foe_t *foe_free(void)
{
    return foe[0].kind & 0x80 ? foe : foe + 1;
}

/* A foe that is in the room already. */
static void foe_waits(uint8_t kind, uint8_t pose)
{
    foe_t *f = foe_free();
    uint8_t room = win_w - 0x20;

    f->kind = kind;
    do {
        rnd_step();
    } while (rnd[1] >= room);
    f->x = (room >> 2) + (rnd[1] >> 1);
    f->pose = (pass_n & 1) + pose;
    f->dx = 1;
}

void foes_enter(void)
{
    if (quiet & 0x80)
        return;
    if (hunter_here())
        foe_waits(2, HUNTER_POSE);
    if (rnd[0] & 0x48)
        return;
    ++foes_left;
    foe_waits(0, 0x24);
}

static void foe_comes(uint8_t at_once)
{
    foe_t *f;
    uint8_t pose;

    if (!at_once) {
        if (foe_wait != 1) {
            --foe_wait;
            return;
        }
        if (rnd[2] & 3)
            return;
    }
    f = foe_free();
    if (!(f->kind & 0x80) || (uint8_t)(foes_left - 1) & 0x80)
        return;
    --foes_left;
    f->x = door_get();
    f->kind = rnd[0] & 1 ? 2 : 0;
    pose = (uint8_t)(man_x + 0x10) < (uint8_t)(f->x + 0x10) ? 0x24 : 0x25;
    if (two && level == 3 && !(pass_n & 3))
        pose -= 4;
    f->pose = pose;
    f->dx = 1;
    foe_wait = 0x0C;
}

static void small_comes(void)
{
    small_t *s;
    uint8_t i, x;

    if (small_wait) {
        --small_wait;
        return;
    }
    if (rnd[2] & 0xF0)
        return;
    for (i = 4, s = small; i && !(s->kind & 0x80); --i)
        ++s;
    if (!i)
        return;
    x = door_get() + 8;
    if (x)
        x -= two ? 8 : 4;
    if ((uint8_t)(man_x + (two ? 8 : 0x10)) < x) {      /* only behind his back */
        if (!(face & 4))
            return;
        s->kind = 0;
    } else {
        if (face & 4)
            return;
        s->kind = 1;
    }
    s->x = x;
    small_wait = 0x0B;
}

void foes_come(void)
{
    if (quiet & 0x80)
        return;
    foe_comes(0);
    if (two && level == 1 && cell == 1) {
        foes_left = 1;
        foe_comes(1);
        return;
    }
    if (level >= 2)
        small_comes();
}

/* --- the large ones ---------------------------------------------------------- */

static void turn_to_man(foe_t *f)
{
    if (!two && negative)
        return;
    f->pose = (f->pose & 0xFE) + ((uint8_t)(man_x + 0x10) >= (uint8_t)(f->x + 0x10));
}

static void look(foe_t *f)
{
    if (pass_n & 1)
        return;
    f->dx = pass_n & 3;
    turn_to_man(f);
}

static void goes_away(foe_t *f)
{
    f->kind = FREE;
    if (two && level != 1)
        return;
    if ((f->pose & 0xFC) != HUNTER_POSE)
        return;
    f->kind = 0;
    f->pose ^= 1;
}

static void walk(foe_t *f)
{
    uint8_t x;

    if (f->pose & 1) {
        f->x += f->dx;
        x = f->x + 8;
        if ((uint8_t)(win_w - 8) < x) {
            goes_away(f);
            return;
        }
        if (flags & 1 || (uint8_t)(win_w - 0x18) >= x)
            return;
    } else {
        f->x -= f->dx;
        x = f->x + 0x28;
        if (x < 0x20) {
            goes_away(f);
            return;
        }
        if (flags & 2 || x >= 0x30)
            return;
    }
    f->pose ^= 1;
}

/* After a blow: back and forth between the walls. */
static void bounce(foe_t *f)
{
    uint8_t out;

    out = f->dx & 0x80;
    f->x += f->dx;
    out = out ? f->x >= 0xE0 : (uint8_t)(win_w - 0x18) < f->x;
    if (out)
        f->dx = -f->dx;
}

static void stands_up(foe_t *f)
{
    uint8_t to = 0;

    if (rnd[1] & 0x18) {
        f->kind = pass_n & 2;
        f->dx = 2;
    } else {
        f->n = door_get();
        f->dx = 4;
        f->kind = 4;
        to = (uint8_t)(f->n + 0x10) >= f->x;
    }
    f->pose = (f->pose & 0xFE) + to;
    f->y = ground - 0x30;
}

static void shoots(foe_t *f)
{
    shot_t *s = shot;
    uint8_t i, dx = f->pose & 1 ? 8 : 0xF8;

    for (i = 0; i != 4; ++i, ++s)
        if (!s->dx) {
            s->dx = dx;
            s->x = f->x + 0x0A + dx;
            s->y = f->y + (two ? 0x12 : 0x10);
            sound_ask(0x0A);
            return;
        }
}

static void foe_pass(foe_t *f)
{
    uint8_t slow = rnd[0] & (two ? 3 : 7);

    switch (f->kind) {
    case 0:                                     /* has a gun */
        if (slow) {
            walk(f);
            return;
        }
        look(f);
        if (rnd[2] & 7)
            return;
        ++f->kind;
        f->n = 4;
        return;
    case 1:                                     /* shoots */
        f->y = ground - 0x32 + ((f->n & 1) << 1);
        if (--f->n)
            return;
        f->dx = pass_n & 3;
        --f->kind;
        if (!(rnd[2] & 3)) {
            ++f->kind;
            ++f->n;
        }
        shoots(f);
        return;
    case 2:                                     /* fights */
        if (slow) {
            walk(f);
            return;
        }
        if (f->x & 0x0E)
            return;
        look(f);
        ++f->kind;
        f->pose += 2;
        f->n = 4;
        sound_ask(9);
        return;
    case 3:                                     /* strikes */
        if (--f->n)
            return;
        if (st != 4 && !apart(man_x, 0x18, f->x + (f->pose & 1 ? 0x14 : 0xFC), 8))
            man_hit();
        --f->kind;
        f->pose -= 2;
        turn_to_man(f);
        return;
    case 4:                                     /* runs to a door */
        if ((f->x & 0xF8) == f->n)
            goes_away(f);
        else
            walk(f);
        return;
    case 5:                                     /* spins */
        bounce(f);
        f->pose ^= 1;
        if (!--f->n)
            stands_up(f);
        return;
    case 6:                                     /* flies */
        bounce(f);
        if (!--f->n)
            stands_up(f);
        else
            f->y = ground - AT(P.jump + f->n)[0] - 6;
        return;
    }
}

/* --- the small ones ----------------------------------------------------------- */

static void small_pass(small_t *s)
{
    uint8_t x, out, to = man_x + 0x10;

    if (two && s->kind < 2 && !(rnd[1] & 0xDE)) {
        x = s->x + (s->kind ? 2 : 0xFE);        /* it turns, and still goes the old way */
        out = s->kind;
        s->kind ^= 1;
    } else {
        out = s->kind == 1 || s->kind == 2;     /* to the right */
        x = s->x + (out ? 2 : 0xFE);
        if (s->kind & 2)                        /* struck */
            x += out ? 6 : 0xFA;
    }
    s->x = x;
    if (x >= (out ? (uint8_t)(win_w - (two ? 0x10 : 0x0C)) : 0xE8)) {
        s->kind = FREE;
        return;
    }
    if (x >= to || (uint8_t)(x + 0x10) < to)
        return;
    if (!two) {
        if (negative)
            return;
        if (f7) {
            s->kind ^= 1;
            return;
        }
    }
    if (st == 4 || st == 9)
        return;
    man_hit();
    s->kind = FREE;
}

void foes_pass(void)
{
    uint8_t i;

    if (quiet & 0x80)
        return;
    for (i = 0; i != 2; ++i) {
        rnd_step();
        if (!(foe[i].kind & 0x80))
            foe_pass(foe + i);
    }
    for (i = 0; i != 4; ++i)
        if (!(small[i].kind & 0x80)) {
            small_pass(small + i);
            if (two)
                rnd_step();
        }
}

/* --- what flies --------------------------------------------------------------- */

void shots_pass(void)
{
    shot_t *s = shot;
    uint8_t i, x;

    for (i = 0; i != 4; ++i, ++s) {
        if (!s->dx)
            continue;
        x = s->x + s->dx;
        if (x >= win_w) {
            s->dx = 0;
            continue;
        }
        s->x = x;
        x += 0x10;
        if (turned || (uint8_t)(man_x + 0x14) >= x || (uint8_t)(man_x + 0x24) < x)
            continue;
        man_hit();
        s->dx = 0;
    }
}

/* Part 2: when all bombs are out, the hunter of level 1 loses the thing 1 at last. */
static void boss_hit(foe_t *f, uint8_t at)
{
    uint8_t i;
    uint16_t to;

    if (!two || level != 1 || (f->pose & 0xFC) != HUNTER_POSE)
        return;
    for (i = 0; i != 10; ++i)
        if (!(AT(0x967F + i)[0] & 0x80))
            return;
    if ((uint8_t)(hits_left - 1) & 0x80)
        return;
    if (--hits_left)
        return;
    to = P.places + 4;
    AT(to + 1)[0] = cell;
    AT(to + 2)[0] = at < 8 ? 0 : at - 8;
    AT(to + 3)[0] = ground - 8;
    things_here();
    sound_wait(4);
}

/* A blow or the batarang at x: 1 when it meets a foe. */
static uint8_t foe_struck(uint8_t x, uint8_t w)
{
    foe_t *f = foe;
    uint8_t i, at, v, hit = 0;

    for (i = 0; i != 2; ++i, ++f) {
        if (f->kind >= 4)
            continue;
        at = f->x + 0x10;
        if (apart(x, w, at, 0x18))
            continue;
        boss_hit(f, at);
        way = ~way;
        f->kind = (pass_n & 1) + 5;
        v = rnd[2] & 3;
        if (two ? face & 4 : (uint8_t)(man_x + 0x10) >= at)
            v = -v;
        f->dx = v;
        f->pose &= 0xFD;
        f->n = 8;
        hit = 1;
        sound_ask(2);
    }
    return hit;
}

void bat_pass(void)
{
    if (bat_n & 0x80)
        return;
    if (bat_n) {
        if (!--bat_n)
            sound_ask(7);
        return;
    }
    bat_x += throw_dx;
    if (foe_struck(bat_x + 0x0E, 1)) {
        bat_n = 0xFF;
        sound_ask(2);
    }
}

void blows_pass(void)
{
    small_t *s = small;
    uint16_t at = P.hits;
    uint8_t n, i, x;

    for (n = 0; AT(at)[0] != man_pose; at += 2)
        if (++n == 6)
            return;
    x = man_x + AT(at + 1)[0] + 0x10;
    if (n < 2)
        for (i = 0; i != 4; ++i, ++s) {
            if (s->kind & 0x80 || apart(x, 0x10, s->x + 0x10, 0x10))
                continue;
            s->kind = (two ? face >> 2 & 1 : s->kind & 1) + 2;
            small_wait += 0x18;
            sound_ask(2);
            return;
        }
    foe_struck(x, 0x10);
}
