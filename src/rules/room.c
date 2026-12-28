/* The rooms: the map of a level, the way from one to the next, and what lies there. */
#include "rules.h"

#define LEVELS 0x9300           /* the place of each level's record, in page 0x91 */
#define NOWHERE 0x80            /* a map cell with no room: go on to the next */
#define LINK    0x40

static const place_t places[2] = {
    { 0x928A, 0x92D6, 0x90DE, 0x922A, 0x961E, 0x906B, 0x90CE, 0x91E7, 0x91EF, 0x91D9, 0x93E6,
      0x92AA, 0x9055, 0x9063, 0x93F2, 0x92F2, 0x959E, 6, 24 },
    { 0x927C, 0x92A8, 0x90DC, 0x921C, 0x95DC, 0x9069, 0x90CC, 0x91EA, 0x91F2, 0x91D5, 0x90F4,
      0x929C, 0x9053, 0x9061, 0x8FFD, 0x93EC, 0x955E, 8, 24 },
};

void rules_part(void)
{
    const uint8_t *start = AT(two ? 0x8E03 : 0x8E28);       /* never all 0: they would stay so */

    P = places[two];
    rnd[0] = start[0];
    rnd[1] = start[1];
    rnd[2] = start[2];
}

static void level_find(void)
{
    uint16_t at = 0x9100 | AT(LEVELS + level)[0];

    lev.wide = -AT(at)[0];
    lev.down = AT(at + 1)[0];
    at += 2 + 2 * P.handlers;
    lev.attrs = WORD(at);
    lev.chars = WORD(at + 2);
    lev.blocks = WORD(at + 4);
    lev.map = WORD(at + 6);
    lev.rooms = WORD(at + 8);
}

/* Room n of the level: the first byte of its record, which has its exits. */
static uint16_t room_record(uint8_t n)
{
    uint16_t at = lev.rooms;

    for (; n; --n) {
        while (AT(at)[0] != 0xFF || AT(at + 1)[0] != 0xFF)
            ++at;
        at += 2;
    }
    return at;
}

/* The cell behind an exit. A row of the map is a ring. */
static uint8_t cell_next(uint8_t from, uint8_t exit)
{
    uint8_t mask = lev.wide - 1, col = from & mask;

    from &= ~mask;
    switch (exit) {
    case 0: --col; break;
    case 1: ++col; break;
    case 2: from += lev.down; break;
    case 3: from -= lev.down; break;
    case 4: from -= lev.wide; break;
    case 5: from += lev.wide; break;
    case 6: from -= lev.down; break;
    case 7: from += lev.down; break;
    }
    return from + (col & mask);
}

/* What the map has in a cell. The map is inside one page of 256 bytes. */
static uint8_t map_at(uint8_t c)
{
    return AT((lev.map & 0xFF00) | (uint8_t)((uint8_t)lev.map + c))[0];
}

/* --- the special blocks ------------------------------------------------------
 *
 * The first blocks of a level say where a door, a stair, a pole or a thing that moves is.
 * x and y are in characters. 0 and 1 are doors everywhere. Each level has its own list
 * from 2 on. */
enum { B_NONE, B_TV, B_TV_LOW, B_TV_TOP, B_STAIR_UP, B_STAIR_RIGHT, B_POLE, B_LEFT, B_RIGHT, B_DOOR, B_DOOR2,
    B_BOMB, B_FLASK, B_WIND };
static const uint8_t blocks[2][4][8] = {
    { { B_TV }, { B_STAIR_UP, B_STAIR_RIGHT, B_POLE, B_POLE, B_LEFT, B_RIGHT }, { B_TV_TOP, B_TV_LOW }, { B_NONE } },
    { { B_TV, B_POLE, B_STAIR_UP }, { B_DOOR2, B_NONE, B_POLE, B_POLE, B_STAIR_UP, B_STAIR_RIGHT, B_RIGHT, B_LEFT },
      { B_BOMB, B_POLE, B_POLE, B_STAIR_UP, B_STAIR_UP, B_LEFT, B_RIGHT, B_LEFT },
      { B_DOOR, B_FLASK, B_STAIR_UP, B_STAIR_UP, B_STAIR_UP, B_STAIR_UP, B_WIND, B_DOOR } },
};
#define BOMBS 0x967F

/* The first place in the list of bombs with this cell, or 0. */
static uint16_t bomb_here(void)
{
    uint8_t i;

    for (i = 0; i != 10; ++i)
        if (AT(BOMBS + i)[0] == cell)
            return BOMBS + i;
    return 0;
}

static void anim_set(uint8_t kind, uint8_t x, uint8_t y)
{
    anim = kind;
    anim_x = x;
    anim_y = y;
    anim_low = (uint8_t)(y * (win_w >> 3) * 8 + x);
}

static void block_seen(uint8_t n, uint8_t x, uint8_t y)
{
    switch (n < 2 ? B_DOOR : blocks[two][level][n - 2]) {
    case B_TV:          anim_set(1, x + 1, y + 3); break;
    case B_TV_LOW:      anim_set(1, x, y + 2); break;
    case B_TV_TOP:      anim_set(1, x + 1, y); break;
    case B_STAIR_UP:    stair_up = x + 3; break;
    case B_STAIR_RIGHT: stair_right = x; break;
    case B_POLE:        pole = y + 2; break;
    case B_LEFT:        step_left = x << 3; break;
    case B_RIGHT:       step_right = (x + 2) << 3; break;
    case B_DOOR:        door_a = x << 3; break;
    case B_DOOR2:       door_a = (x + 2) << 3; break;
    case B_BOMB:        if (bomb_here()) anim_set(2, x + 3, y + 2); break;
    case B_FLASK:       anim = 3; anim_x = (x + 1) << 3; break;
    case B_WIND:        dark_wind = x; break;
    }
}

/* Reads the record of the room in `cell`. */
void room_find(void)
{
    uint16_t at;
    uint8_t v, size, x, y, n;

    rope = pole = stair_up = stair_right = 0;
    anim = anim_low = 0;
    dark_wind = 0;
    bat_n = step_left = step_right = 0xFF;
    level_find();
    at = room_record(map_at(cell));
    flags = AT(at++)[0];
    if (flags & 0x20)
        door_b = AT(at++)[0];
    v = AT(at)[0];
    win_x = ((v & 0xF0) >> 1) + 8;
    win_y = ((v & 0x0F) + 1) << 3;
    v = AT(at + 2)[0];
    quiet = v;
    delay = AT(at + 1)[0] | (uint16_t)(v & 7) << 8;
    layout = WORD(at + 3);
    caption = at + 5;
    size = orig_get(layout);
    win_w = (size & 0x1C) << 3;
    win_h = ((size & 3) + 1) << 5;
    ground = win_h - (v & 0x60);
    at = layout + 1;
    for (y = 0; y != win_h >> 3; y += 4)
        for (x = 0; x != win_w >> 3; x += 4) {
            n = orig_get(at++);
            if (n < P.handlers + 2)
                block_seen(n, x, y);
        }
    if (level == 3 && (cell == 0x25 || cell == 0x05) && rope_on)
        rope = rope_on;
}

/* The things that lie in this room, 4 at most. */
void things_here(void)
{
    uint16_t at = P.places;
    uint8_t n;

    lying = 0;
    for (n = 0; n != 4; ++n)
        thing[n].id = 0xFF;
    for (n = 0; n != P.things; ++n, at += 4)
        if (AT(at)[0] == level && AT(at + 1)[0] == cell && lying != 4) {
            thing[lying].id = n;
            thing[lying].x = AT(at + 2)[0];
            thing[lying].y = AT(at + 3)[0];
            ++lying;
        }
}

static void room_show(void)
{
    uint8_t y = ground - 0x30;

    tick();
    things_here();
    view_room();
    tick();
    sound_wait(1);
    tick();
    view_open();
    foe[0].y = foe[1].y = y;
    if (two && flags & 0x20 && AT(0x9744)[0] != 0x92 && level == 3 && cell == 4) {
        flags = 0x84;                           /* this shelf is not to be used yet */
        dark_wind = 0;
    }
}

/* An empty page, then the room. */
void room_again(void)
{
    fade(0x52);
    page_colour = page_wish;
    view_page();
    room_find();
    room_show();
}

void room_link(uint8_t n)
{
    uint16_t at = P.links + (uint8_t)((n & 0x3F) << 2);

    level = AT(at)[0];
    cell = AT(at + 1)[0];
    man_x = AT(at + 2)[0];
    man_y = AT(at + 3)[0];
    room_again();
}

/* Batman goes out by an exit: 0 left, 1 right, 2 down, 3 up, 4 to 7 doors. */
void room_leave(uint8_t exit)
{
    uint8_t to;

    view_ghost();
    foes_left = rnd[0] & 3;
    small_wait = 0x0C;
    foe_wait = 6;
    foes_none();
    level_find();
    do {
        cell = cell_next(cell, exit);
        to = map_at(cell);
    } while (to & NOWHERE);
    if (to & LINK) {
        room_link(to);
        return;
    }
    room_find();
    if (exit == 2 || exit == 3) {
        man_y = exit == 2 ? 0xE8 : win_h - 0x18;
    } else {
        man_y = ground - 0x30;
        man_x = exit == 0 ? win_w - 0x18 : exit == 1 ? 0xF8 : exit & 1 ? door_a : door_b;
    }
    foes_enter();
    room_show();
}

/* --- the hunter -------------------------------------------------------------- */

/* One foe walks through the rooms of its level, and waits in them for Batman. */
#define hunter_level AT(P.hunter)[0]
#define hunter_cell  AT(P.hunter + 1)[0]
#define hunter_flags AT(P.hunter + 2)[0]

/* WORKAROUND(z88dk or-byte-tests-stale-hl): the plain form is one return with both reads
 * in it. zsdcc loses a pointer in HL when it compares *p with a global variable. */
uint8_t hunter_here(void)
{
    uint8_t l = hunter_level, c = hunter_cell;

    return l == level && c == cell;
}

void hunter_pass(void)
{
    uint16_t way_at;
    uint8_t to, v;

    if (hunter_here() || hunter_level != level || pass_n & 0x0F)
        return;
    way_at = P.hunter_way + (rnd[0] & 6);
    if (!(hunter_flags & AT(way_at)[0]))
        return;
    to = hunter_cell;
    do {
        to = cell_next(to, AT(way_at + 1)[0]);
        v = map_at(to);
    } while (v & NOWHERE);
    if (v & LINK || to == cell)
        return;
    hunter_cell = to;
    hunter_flags = AT(room_record(v))[0];
}

/* --- part 2: what moves by itself -------------------------------------------- */

/* The shelf by which one goes down is not still in the tower. */
void tank_pass(void)
{
    uint8_t x;

    if (f5 || level != 3 || cell >= 0x38)
        return;
    x = door_b + AT(P.slide + (rnd[2] & 3))[0];
    if (x & 0x80 || x >= (uint8_t)(win_w - 0x18))
        return;
    door_b = x;
}
