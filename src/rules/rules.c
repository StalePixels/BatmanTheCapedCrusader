/* The pass: the order in which all of the rules run, and what they share. */
#include "rules.h"

void keys_read(void)
{
    ++pass_n;
    keys_was = keys;
    keys = keys_get();
}

void tick(void)
{
    keys_read();
    rnd_step();
    sound_step();
}

void sound_start(uint8_t n)
{
    snd = n;
    view_sound(n);
}

void sound_ask(uint8_t n)
{
    if (!sound_off && snd <= n)
        sound_start(n);
}

void sound_wait(uint8_t n)
{
    view_waits();
    sound_start(n);
    do {
        sound_step();
    } while (snd);
}

/* Six steps, with a sound. */
void fade(uint8_t kind)
{
    uint8_t i;

    view_waits();
    sound_start(5);
    for (i = 0; i != 6; ++i) {
        sound_step();
        view_fade(kind);
    }
}

/* Until no key is down. */
void keys_free(void)
{
    view_waits();
    do {
        frame_wait(1);
        keys_read();
    } while (keys || any_key());
}

/* And then until one is. */
void keys_wait(void)
{
    keys_free();
    do {
        frame_wait(1);
        keys_read();
    } while (!keys);
}

void energy_less(void)
{
    uint8_t *e = energy + (rnd[0] & 3);

    if (*e)
        --*e;
}

#define BOMBS 0x967F

/* A new game. */
void rules_start(void)
{
    uint16_t i;

    over = 0;
    if (!two && negative)
        view_negative();
    for (i = 0; i != 0x60; ++i)
        AT(P.places + i)[0] = AT(P.places_new + i)[0];
    if (two) {
        AT(0x9744)[0] = 2;
        AT(0x96A9)[0] = 0xA0;
        hits_left = 12;
    } else {
        AT(0x96BE)[0] = 3;
        AT(0x9765)[0] = 3;
        AT(0x9B0A)[0] = 0x82;
        orig_put(0x7690, 3);
    }
    face = 6;
    st = 6;
    man_pose = 0x1A;
    foes_none();
    gravity = 0xFF;
    food_off = 1;
    for (i = 0; i != 4; ++i)
        energy[i] = 0x40;
    room_link(0);
    if (!two) {
        shut = 0x25;
        orig_put(0x6B9D, 0x25);
        orig_put(0x6B9E, 0x25);
        orig_put(0x6B8D, 0);
        orig_put(0x6B8E, 0);
    }
    throw_set(0);
    stun = rope_on = negative = torch = eaten = f5 = f6 = f7 = 0;
    percent = snd = count = pass_n = 0;
    for (i = 0; i != 24; ++i)
        AT(P.scores + i)[0] &= 0x7F;
    if (two)
        for (i = 0; i != 10; ++i)
            AT(BOMBS + i)[0] &= 0x7F;
    for (i = 0; i != 10; ++i)
        pocket[i] = 0;
}

void rules_pass_a(void)
{
    tick();
}

void rules_pass_b(void)
{
    uint8_t v;

    if (!bat_n && (uint8_t)(win_w - 6) < bat_x) {
        bat_n = 0xFF;
        sound_ask(8);
    }
    sound_step();
    shots_pass();
    if (two)
        blows_pass();
    man_pass();
    if (over)
        return;
    bat_pass();
    hunter_pass();
    foes_come();
    foes_pass();
    if (two)
        tank_pass();
    else
        blows_pass();
    v = energy[0] | energy[1] | energy[2] | energy[3];
    if (v >= 0x10)
        return;
    if (v) {
        if (!(pass_n & (two ? 0x28 : 0x14)))
            sound_start(6);
        return;
    }
    snd = 0;
    view_status();
    view_say(1);
    tick();
    keys_free();
    keys_wait();
    over = 2;
}
