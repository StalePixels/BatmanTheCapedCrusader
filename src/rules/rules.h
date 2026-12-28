/* The rules of both parts: their state, and what they need from the program.
 *
 * The rules change the state and never the picture. They compile on a computer too, for
 * test/rules, so nothing here knows the Next. docs/map.md describes the game. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* The tables of the original, 0x8000 to 0x9FFF, are mapped at TABLES while the rules run.
 * AT(a) is the byte that the original has at address a. */
#ifdef __Z88DK
#define TABLES 0x0000
#define AT(a) ((uint8_t *)((uint16_t)(a) - 0x8000 + TABLES))
#else
extern uint8_t tables[0x2000];
#define AT(a) (tables + (uint16_t)((a) - 0x8000))
#endif
#define WORD(a) (AT(a)[0] | (uint16_t)AT(a)[1] << 8)

/* --- the part that is played ------------------------------------------------ */

/* Where each table is. The two parts have the same tables at other addresses. */
typedef struct {
    uint16_t exits;             /* column and row steps of the exits 0 to 3 */
    uint16_t links;             /* bit 6 of a map cell: level, cell, x, y */
    uint16_t scores;            /* percent for the use of each thing. Bit 7: done */
    uint16_t places;            /* of the things now: level, cell, x, y */
    uint16_t places_new;        /* and at the start */
    uint16_t cursor;            /* steps of the pointer for 16 directions */
    uint16_t turns;             /* the side for 16 directions */
    uint16_t fall;              /* what an air exit does, for both flags */
    uint16_t slide;             /* steps on a rope for up and down */
    uint16_t jump;              /* heights of a jump */
    uint16_t hits;              /* pose and reach of each blow */
    uint16_t doors;             /* where the enemies come in: flag, handler */
    uint16_t foes_do, small_do; /* handlers of the enemies */
    uint16_t hunter;            /* the one that goes through the rooms */
    uint16_t hunter_way;
    uint16_t names;             /* of the things, bit 7 at the end of each */
    uint8_t handlers;           /* special blocks of a level */
    uint8_t things;             /* that can lie somewhere */
} place_t;

extern uint8_t two;             /* 0: part 1. 1: part 2 */
extern place_t P;

/* A level's record. */
typedef struct {
    uint8_t wide;               /* columns of its map */
    uint8_t down;               /* cells from a row to the next */
    uint16_t attrs, chars, blocks, map, rooms;
} level_t;
extern level_t lev;

/* --- the state --------------------------------------------------------------- */

typedef struct { uint8_t kind, x, y, pose, dx, n; } foe_t;
typedef struct { uint8_t dx, x, y; } shot_t;
typedef struct { uint8_t kind, x; } small_t;
typedef struct { uint8_t id, x, y; } thing_t;

extern uint8_t rnd[3], keys, keys_was;
extern uint8_t win_x, win_y, win_w, win_h;      /* the panel on the screen */
extern uint8_t throw_dx;
extern uint8_t st;              /* what Batman does: 0 to 9 */
extern uint8_t way, jump_n;
extern uint8_t rope, pole;      /* the column of a rope, that of a pole */
extern uint8_t stair_up, stair_right;
extern uint8_t anim, anim_x, anim_y, anim_kind;
extern uint8_t anim_low;
extern uint8_t dark_wind;       /* part 2: a hall of mirrors */
extern uint8_t quiet;           /* bit 7: no enemies here */
extern uint8_t small_wait, foe_wait, foes_left;
extern uint8_t turned;
extern uint8_t picked, lying;
extern uint8_t level, cell;
extern uint8_t step_left, step_right;
extern uint8_t was_y, was_pose;
extern uint8_t mono;
extern uint8_t hits_left;       /* part 2 */

extern uint8_t stun, rope_on, negative, torch, eaten, f5, f6, f7;
extern uint8_t percent, snd, count, pass_n, was_st, face, ground, flags;
extern uint16_t delay, script;
extern uint8_t man_x, man_y, man_pose;
extern uint8_t door_a, door_b;
extern foe_t foe[2];
extern uint8_t bat_n, bat_x, bat_y;
extern uint8_t ptr_x, ptr_y;
extern thing_t thing[4];
extern shot_t shot[4];
extern small_t small[4];
extern uint8_t energy[4];
extern uint16_t pocket[10];     /* the picture of what is in it, or 0 */
extern uint8_t pocket_id[11];   /* from 1 */
extern uint8_t can_throw, turn_add, gravity, food_off, sound_off, page_colour;
extern uint8_t page_wish;       /* the colour that he chose for the page */
extern uint8_t shut;            /* part 1: the doors of the lift */
extern uint16_t caption, layout;

extern uint8_t over;            /* the game starts again: 1 at once, 2 all is lost, 3 it is won */

/* --- what the program does for the rules -------------------------------------- */

void view_waits(void);          /* from here on each sound_step is a frame, until the pass ends */
uint8_t keys_get(void);         /* fire, up, down, left, right: bits 4 to 0 */
uint8_t any_key(void);
uint8_t yes_key(void);
void sound_step(void);          /* the time up to the next frame. Clears snd at its end */
void frame_wait(uint8_t n);
uint8_t orig_get(uint16_t a);   /* any byte of the part */
void orig_put(uint16_t a, uint8_t v);

void view_sound(uint8_t n);      /* sound n starts, or 0: silence */
void view_tone(uint8_t half);    /* one frame of a tone */
void view_fade(uint8_t kind);   /* a step of the way to another screen */
void view_ghost(void);          /* the panel stays on the page as a faint picture */
void view_page(void);           /* an empty page */
void view_room(void);           /* the panel of the room, not shown yet */
void view_open(void);           /* shows it */
void view_status(void);
void view_status_pass(void);
void view_got(uint8_t id);
void view_say(uint8_t n);       /* 0: quit? 1: all is lost 2: it is won 3, 4: part 2 */
void view_robin(void);          /* part 2: he moves in his ropes */
void view_score(void);
void view_negative(void);
void view_colour(void);         /* of the page: item 1 of the pointer's screen */

/* --- the rules --------------------------------------------------------------- */

void rules_part(void);          /* the part in `two` */
void rules_start(void);
void rules_pass_a(void);        /* up to the picture */
void rules_pass_b(void);        /* and after it */

/* Between the files. */
void rnd_step(void);
void keys_read(void);
void tick(void);
void sound_ask(uint8_t n);      /* when nothing more important plays */
void sound_start(uint8_t n);
void sound_wait(uint8_t n);
void fade(uint8_t kind);
void keys_wait(void);
void keys_free(void);
uint8_t apart(uint8_t a, uint8_t wa, uint8_t b, uint8_t wb);
void energy_less(void);
void room_leave(uint8_t exit);
void room_again(void);          /* page, room and all */
void room_find(void);
void room_link(uint8_t n);
void things_here(void);
void man_hit(void);
void man_pass(void);
void foes_none(void);
void foes_enter(void);
void hunter_pass(void);
void foes_come(void);
void foes_pass(void);
void shots_pass(void);
void bat_pass(void);
void blows_pass(void);
void tank_pass(void);
void status_run(void);
void thing_take(uint8_t n);
void throw_set(uint8_t on);

#endif
