/* The things: how he takes, uses and drops them, and the screen with what he has. */
#include "rules.h"

#define NOTHING 0xFF

/* His pockets are 0 to 9 on the screen, and count down from 10 in `picked`. */
#define POCKET(n) (10 - (n))

/* Sounds that a thing makes by itself: pairs in page 0x96. */
#define TRUMPET 0x967E
#define ORGAN   0x9670
#define BOMBS   0x967F         /* part 2: the cells with a bomb. Bit 7: it is out */

static uint8_t leaves;          /* the pointer's screen is over */

/* The address of a thing's picture. */
static uint16_t picture_of(uint8_t id)
{
    return 0xDEF2 + id * 18;
}

void throw_set(uint8_t on)
{
    can_throw = on;
}

void thing_take(uint8_t n)
{
    uint8_t id = thing[n].id, p;

    for (p = 0; pocket[p]; ++p)
        ;
    pocket_id[POCKET(p)] = id;
    pocket[p] = picture_of(id);
    AT(P.places + 1 + (uint8_t)(id << 2))[0] |= 0x80;
    --lying;
    view_got(id);
    sound_wait(6);
    frame_wait(10);
    keys_wait();
    room_again();
}

static void pocket_empties(void)
{
    pocket[POCKET(picked)] = 0;
    picked = NOTHING;
    leaves = 1;
}

/* The first use of a thing is worth some percent. */
static void score(uint8_t id)
{
    uint8_t *s = AT(P.scores + id);

    if (*s & 0x80)
        return;
    percent += *s;
    *s |= 0x80;
    view_score();
}

static void used(uint8_t id)
{
    score(id);
    leaves = 1;
}

static void used_up(uint8_t id)
{
    score(id);
    pocket_empties();
}

static uint8_t is_at(uint8_t l, uint8_t c)
{
    return level == l && cell == c;
}

static void eat(uint8_t id)
{
    uint8_t i, v;

    for (i = 0; i != 4; ++i) {
        rnd_step();
        v = energy[i] + (rnd[0] & 0x0F) + 4 - i;
        energy[i] = v < 0x40 ? v : 0x40;
    }
    used_up(id);
}

/* A thing that hurts him. */
static void poison(uint8_t id)
{
    uint8_t i;

    fade(0x76);
    for (i = 0; i != 0x20; ++i) {
        rnd_step();
        energy_less();
    }
    used(id);
}

static void play(uint16_t at, uint8_t id)
{
    uint8_t n;

    for (; AT(at)[0] != 0xFF; at += 2) {
        if (!AT(at)[0]) {
            frame_wait(AT(at + 1)[0]);
            continue;
        }
        for (n = AT(at + 1)[0]; n; --n)
            view_tone(AT(at)[0]);
    }
    used(id);
}

/* It is done: 32 flashes, a text, and a new game. */
static void won(uint8_t id)
{
    uint8_t n;

    score(id);
    for (n = 0x20; n; --n)
        fade((n & 7) * 9);
    view_status();
    view_say(2);
    tick();
    keys_free();
    keys_wait();
    over = 3;
    leaves = 1;
}

static void use_1(uint8_t id)
{
    uint16_t a;
    uint8_t i;

    switch (id) {
    case 0:                                     /* the pass */
        if (is_at(1, 0x23)) {
            AT(0x96BE)[0] = 0x13;
            used_up(id);
        }
        return;
    case 1:                                     /* the rope */
        if (is_at(3, 0x25) && !rope_on) {
            rope_on = 4;
            used_up(id);
        }
        return;
    case 2:                                     /* the dart */
        if (is_at(3, 5)) {
            AT(P.places)[0] = 3;
            orig_put(0x7690, 4);
            used_up(id);
        }
        return;
    case 3:                                     /* the torch */
        if (flags & 0x80) {
            torch = ~torch;
            used(id);
        }
        return;
    case 4:                                     /* the key of the lift */
        if ((is_at(3, 0x29) || is_at(3, 9)) && man_x == 0x60) {
            i = f5;
            shut = i;
            orig_put(0x6B9D, i);
            orig_put(0x6B9E, i);
            i ^= 0x25;
            orig_put(0x6B8D, i);
            orig_put(0x6B8E, i);
            f5 = i;
            cell = i ? 0x29 : 9;
            man_y = i ? 0x50 : 0x10;
            used(id);
        }
        return;
    case 5:                                     /* the key of the door */
        if (is_at(2, 0x15)) {
            AT(0x9B0A)[0] = 0x92;
            used(id);
        }
        return;
    case 6:                                     /* the disk of the cave: two new captions */
        if (is_at(0, 0x0B)) {
            for (a = 0; a != 0x13; ++a)
                AT(0x9910 + a)[0] = AT(0x969B + a)[0];
            used_up(id);
        }
        return;
    case 14:
        if (is_at(0, 0x11)) {
            for (a = 0; a != 0x10; ++a)
                AT(0x98F0 + a)[0] = AT(0x96AE + a)[0];
            used_up(id);
        }
        return;
    case 7:                                     /* the disk of the game */
        if (is_at(2, 0x27))
            won(id);
        return;
    case 8:                                     /* the pick */
        if (is_at(1, 0x0C)) {
            AT(0x9765)[0] = 0x13;
            used(id);
        }
        return;
    case 9:                                     /* the tape */
        if (anim_low && level == 2) {
            f6 = level;
            used_up(id);
        }
        return;
    case 10:                                    /* the batarang */
        throw_set(1);
        used(id);
        return;
    case 11:
        play(TRUMPET, id);
        return;
    case 12: case 13:
        poison(id);
        return;
    case 15:
        eaten = 0xFF;
        eat(id);
        return;
    case 16:
        f7 = ~f7;
        used(id);
        return;
    case 17:                                    /* the nose: all is negative */
        view_negative();
        negative = 0xFF;
        used_up(id);
        return;
    default:
        eat(id);
        return;
    }
}

static void use_2(uint8_t id)
{
    uint8_t i;

    switch (id) {
    case 0:                                     /* the card */
        if (is_at(3, 0x0C) || is_at(3, 4)) {
            AT(0x9744)[0] = 0x92;
            used_up(id);
        }
        return;
    case 1:                                     /* the rope: Robin comes up */
        if (is_at(1, 1))
            won(id);
        return;
    case 2:                                     /* the shades */
        if (level == 3 && flags & 0x80) {
            f7 = ~f7;
            used(id);
        }
        return;
    case 3:                                     /* the torch */
        if (flags & 0x80) {
            torch = ~torch;
            used(id);
        }
        return;
    case 4:                                     /* the cutter: a bomb is out */
        if (anim == 2) {
            for (i = 0; AT(BOMBS + i)[0] != cell; ++i)
                ;
            AT(BOMBS + i)[0] |= 0x80;
            anim = 0;
            used(id);
        }
        return;
    case 5:                                     /* the mask */
        negative = 0xFF;
        used(id);
        return;
    case 6:                                     /* the bulb */
        if (is_at(0, 3)) {
            AT(0x96A9)[0] = 0x20;
            used_up(id);
        }
        return;
    case 7:                                     /* the teeth: he can eat */
        food_off = 0;
        used_up(id);
        return;
    case 8: case 12:
        poison(id);
        return;
    case 9:
        return;
    case 10:                                    /* the batarang */
        throw_set(1);
        used(id);
        return;
    case 11:
        play(ORGAN, id);
        return;
    case 13:                                    /* the tools: the lift stands still */
        if (!f5 && level == 3 && flags & 0x80) {
            f5 = flags;
            used(id);
        }
        return;
    case 14:                                    /* the camera */
        view_say(3);
        keys_wait();
        used(id);
        return;
    case 15:
        eaten = 0xFF;
        eat(id);
        return;
    case 16:                                    /* the coin: the card comes out */
        if (anim == 3) {
            AT(P.places)[0] = level;
            AT(P.places + 1)[0] = cell;
            AT(P.places + 2)[0] = anim_x;
            AT(P.places + 3)[0] = ground - 0x18;
            used_up(id);
        }
        return;
    case 17:                                    /* the ear hears Robin */
        view_say(4);
        i = 0;
        do {
            sound_step();
            view_robin();
            rnd_step();
        } while (--i);
        used_up(id);
        return;
    default:
        if (!food_off)
            eat(id);
        return;
    }
}

/* --- the pointer's screen ------------------------------------------------------ */

static void drop(uint8_t id)
{
    uint16_t at;
    uint8_t x;

    if (lying == 4)
        return;
    if (id == 10)
        throw_set(0);
    if (id == 3)
        torch = 0;
    if (two) {
        if (id == 2)
            f7 = 0;
        if (id == 5)
            negative = 0;
    } else if (id == 16) {
        f7 = 0;
    }
    at = P.places + (uint8_t)(id << 2);
    x = man_x + 8;
    AT(at)[0] = level;
    AT(at + 1)[0] = cell;
    AT(at + 2)[0] = x < (uint8_t)(win_w - 8) ? x : man_x;
    AT(at + 3)[0] = man_y + 0x28;
    pocket_empties();
}

/* The seven pictures at the top. */
static void picture_hit(uint8_t n)
{
    uint8_t id = picked & 0x80 ? NOTHING : pocket_id[picked];

    switch (n) {
    case 6:                                     /* back to the game */
        leaves = 1;
        return;
    case 5:                                     /* sound on and off */
        sound_off = !sound_off;
        sound_start(3);
        return;
    case 4:                                     /* ends the game */
        fade(0x5B);
        view_say(0);
        keys_free();
        while (!any_key())
            ;
        if (yes_key()) {
            over = 1;
            leaves = 1;
        } else {
            leaves = 2;
        }
        return;
    case 3:
        if (!(id & 0x80))
            drop(id);
        return;
    case 2:
        if (id & 0x80)
            return;
        sound_start(8);
        if (two)
            use_2(id);
        else
            use_1(id);
        return;
    case 1:
        mono = ~mono;
        sound_start(4);
        return;
    case 0:
        view_colour();
        sound_start(4);
        return;
    }
}

static void pocket_hit(uint8_t n)
{
    if (picked == n || !pocket[POCKET(n)])
        return;
    picked = n;
    sound_start(2);
}

#define PLACES 0x9100           /* x and y of the 7 pictures and the 10 pockets */

/* The first place under the pointer, or 0. They count down. */
static uint8_t pointed(uint16_t at, uint8_t n)
{
    for (; n; --n, at += 2)
        if (!apart(ptr_x, 8, AT(at)[0], 8) && !apart(ptr_y, 8, AT(at + 1)[0], 8))
            break;
    return n;
}

static void clicks(void)
{
    uint8_t n;

    if (!(keys & 0x10) || keys_was & 0x10)
        return;
    n = pointed(PLACES, 7);
    if (n) {
        picture_hit(n - 1);
        return;
    }
    n = pointed(PLACES + 14, 10);
    if (n)
        pocket_hit(n);
}

void status_run(void)
{
    uint16_t at;
    uint8_t v;

    view_waits();
    do {
        fade(0x49);
        win_x = win_y = 0;
        page_colour = 0;
        picked = NOTHING;
        ptr_x = 0x78;
        ptr_y = 0x40;
        leaves = 0;
        view_status();
        tick();
        for (;;) {
            tick();
            clicks();
            if (leaves)
                break;
            at = P.cursor + (uint8_t)((keys & 0x0F) << 1);
            v = ptr_x + AT(at)[0];
            if (v < 0xF0)
                ptr_x = v;
            v = ptr_y + AT(at + 1)[0];
            if (v < 0x84)
                ptr_y = v;
            v = energy[pass_n & 3];
            if (v && v < 9 && !(pass_n & 0x10))
                sound_ask(1);
            view_status_pass();
        }
    } while (leaves == 2);
}
