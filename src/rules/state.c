/* The state, and the random numbers. In main memory: the rules, the view, the sound and the
 * tests all use them. */
#include "rules.h"

uint8_t two;
place_t P;
level_t lev;

uint8_t rnd[3], keys, keys_was;
uint8_t win_x, win_y, win_w, win_h;
uint8_t throw_dx;
uint8_t st, way, jump_n;
uint8_t rope, pole, stair_up, stair_right;
uint8_t anim, anim_x, anim_y, anim_kind, anim_low;
uint8_t dark_wind;
uint8_t quiet;
uint8_t small_wait, foe_wait, foes_left;
uint8_t turned;
uint8_t picked, lying;
uint8_t level, cell;
uint8_t step_left, step_right;
uint8_t was_y, was_pose;
uint8_t mono;
uint8_t hits_left;

uint8_t stun, rope_on, negative, torch, eaten, f5, f6, f7;
uint8_t percent, snd, count, pass_n, was_st, face, ground, flags;
uint16_t delay, script;
uint8_t man_x, man_y, man_pose;
uint8_t door_a, door_b;
foe_t foe[2];
uint8_t bat_n, bat_x, bat_y;
uint8_t ptr_x, ptr_y;
thing_t thing[4];
shot_t shot[4];
small_t small[4];
uint8_t energy[4];
uint16_t pocket[10];
uint8_t pocket_id[11];
uint8_t can_throw, turn_add, gravity, food_off, sound_off, page_colour;
uint8_t shut, page_wish = 7;
uint16_t caption, layout;
uint8_t over;

/* 24 bits, with a new one from bits 3 of the first byte, 0 of the second and so on. */
void rnd_step(void)
{
    uint8_t v = (rnd[0] >> 3 ^ rnd[1]) & 1, c;

    c = rnd[2] >> 7;
    rnd[2] = rnd[2] << 1 | v;
    v = rnd[1] >> 7;
    rnd[1] = rnd[1] << 1 | c;
    rnd[0] = rnd[0] << 1 | v;
}
