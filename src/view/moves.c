/* What moves: each thing is a few sprites with patterns of their own.
 *
 * After a pass of the rules, v_moves works out where everything goes and which picture it
 * has. v_frame then shows it between the last place and the new one, on every frame. */
#include "view.h"
#include "arts.h"

__sfr __banked __at 0x303B port_slot;
__sfr __at 0x57 port_attribute;
__sfr __at 0x5B port_pattern;

/* The things, the nearest first, as the original draws them: the last one is on top. */
#define SHOTS  0
#define THINGS 4
#define SMALLS 8
#define BAT    12
#define SHELF  13
#define FOE_B  14
#define FOE_A  15
#define MAN    16
#define ANIM   17
#define BODIES 18

typedef struct {
    uint8_t cols, rows, pattern;
} form_t;

static const form_t forms[BODIES] = {
    { 1, 1, 47 }, { 1, 1, 47 }, { 1, 1, 47 }, { 1, 1, 47 },
    { 1, 1, 43 }, { 1, 1, 44 }, { 1, 1, 45 }, { 1, 1, 46 },
    { 2, 2, 27 }, { 2, 2, 31 }, { 2, 2, 35 }, { 2, 2, 39 },
    { 1, 1, 26 }, { 2, 3, 18 }, { 2, 3, 12 }, { 2, 3, 6 }, { 2, 3, 0 }, { 2, 1, 24 },
};

typedef struct {
    uint8_t on, was_on, mirror;
    int16_t x, y, from_x, from_y;
    uint8_t page;               /* of the picture that it has now */
    uint16_t off;
    uint8_t has_page;           /* and of that in the pattern memory */
    uint16_t has_off;
} body_t;

static body_t bodies[BODIES];
static uint8_t pointer_on;
static uint16_t man_climbs;     /* the first picture of the climb that he has now */

#define POSES     0x8F00        /* 6 bytes each: x, y, picture, rows and mirror, table */
#define PHASES    0x9000        /* the tables of pictures for a step */
#define POSE_CLIMBS 0x1A        /* and 0x1B */
#define CLIMB     0xD7C0
#define CLIMB_LEN 0x0120

/* Finished pictures: where they are in their page. */
#define THINGS_PAGE (PAGE_PART + 6)
#define TV_AT       0x1800      /* after the 24 things */
#define LIGHT_AT    0x1C00      /* part 2: that of a bomb */
#define SMALL_PAGE  (PAGE_PART + 7)
#define TAPE_AT     0x1000
#define ITEMS_PAGE  (PAGE_COMMON + 5)
#define SPIN_AT     0x0B00      /* after 11 icons */
#define POINTER_AT  0x0F00
#define SHELF_AT    0x1100

static const uint16_t foe_frames[10] = {
    0xEA80, 0xEC00, 0xED80, 0xEF00, 0xF080, 0xF200, 0xF380, 0xF500, 0xF680, 0xF800 };

uint8_t frame_find(uint16_t src, uint8_t *page, uint16_t *off)
{
    uint8_t i;

    if (src >= foe_frames[0]) {
        for (i = 0; i != 10; ++i)
            if (foe_frames[i] == src) {
                *page = PAGE_PART + 4 + (i > 4);
                *off = (i > 4 ? i - 5 : i) * 1536;
                return 1;
            }
        return 0;
    }
    for (i = 0; i != MAN_FRAMES; ++i)
        if (man_frames[i].src == src) {
            *page = PAGE_COMMON + man_frames[i].page;
            *off = man_frames[i].off;
            return 1;
        }
    return 0;
}

void sprites_off(void)
{
    uint8_t i;

    port_slot = 0;
    for (i = 0; i != 128; ++i) {
        port_attribute = 0;
        port_attribute = 0;
        port_attribute = 0;
        port_attribute = 0x40;
        port_attribute = 0;
    }
    for (i = 0; i != BODIES; ++i) {
        bodies[i].on = bodies[i].was_on = 0;
        bodies[i].has_page = 0;
    }
    pointer_on = 0;
}

static body_t *b;

static void place(uint8_t n, int8_t x, int8_t y, uint8_t page, uint16_t off)
{
    b = bodies + n;
    b->on = 1;
    b->mirror = 0;
    b->x = x;
    b->y = y;
    b->page = page;
    b->off = off;
}

/* x as the original has it: 0xE0 and more is left of the room. */
static int16_t left_of(uint8_t x)
{
    return x >= 0xE8 ? (int16_t)x - 256 : x;
}

/* A large figure in a pose. The picture has the shift of x in it, up to 8 pixels. */
static void pose_set(uint8_t n, uint8_t pose, uint8_t x, uint8_t y)
{
    uint16_t at = POSES + (uint8_t)(pose * 6), src;
    uint8_t v, page, mirror;
    uint16_t off;

    x += AT(at)[0];
    y += AT(at + 1)[0];
    src = WORD(at + 2);
    mirror = AT(at + 4)[0] & 0x80;
    v = mirror ? ~x : x;
    src += WORD(PHASES + (uint8_t)(AT(at + 5)[0] + (v >> 1 & 0x0E)));
    if (pose == POSE_CLIMBS || pose == POSE_CLIMBS + 1) {
        man_climbs = CLIMB + (uint16_t)(man_y >> 3 & 3) * CLIMB_LEN;
        src = man_climbs;
    }
    if (!frame_find(src, &page, &off))
        return;
    b = bodies + n;
    b->on = 1;
    b->mirror = mirror ? 8 : 0;
    b->x = left_of(x) & 0xFFF8;
    b->y = y >= 0xC0 ? (int16_t)y - 256 : y;
    if (mirror && (pose == POSE_CLIMBS || pose == POSE_CLIMBS + 1))
        b->x -= 8;                              /* the picture is 24 wide, and starts at the left */
    b->page = page;
    b->off = off;
}

void *v_moves(void)
{
    uint8_t i, blind = is_blind(), hides = 0, x, k;
    body_t *p = bodies;

    for (i = 0; i != BODIES; ++i, ++p) {
        p->was_on = p->on;
        p->from_x = p->x;
        p->from_y = p->y;
        p->on = 0;
    }
    if (!blind) {
        if (anim == 1) {
            k = pass_n & 1;
            if (f6 && !two)
                place(ANIM, 0, 0, SMALL_PAGE, TAPE_AT + k * 512);
            else
                place(ANIM, 0, 0, THINGS_PAGE, TV_AT + k * 512);
            b->x = (uint16_t)anim_x << 3;
            b->y = (uint16_t)anim_y << 3;
        } else if (anim == 2) {
            place(ANIM, 0, 0, THINGS_PAGE, LIGHT_AT + (pass_n & 1) * 256);
            b->x = (uint16_t)anim_x << 3;
            b->y = (uint16_t)anim_y << 3;
        }
        pose_set(MAN, man_pose, man_x, man_y);
        for (i = 0; i != 2; ++i)
            if (!(foe[i].kind & 0x80) && !(quiet & 0x80))
                pose_set(FOE_A - i, foe[i].pose, foe[i].x, foe[i].y);
        if (!(bat_n & 0x80) && !bat_n) {
            place(BAT, 0, 0, ITEMS_PAGE, SPIN_AT + (uint16_t)(bat_x >> 2 & 3) * 256);
            b->x = left_of(bat_x);
            b->y = bat_y;
        }
        for (i = 0; i != 4; ++i) {
            if (!(small[i].kind & 0x80)) {
                x = small[i].x;
                k = x >> 2 & 1;
                if (two) {
                    if (level != 2)
                        k += 4;
                    if (small[i].kind & 1)
                        k += 2;
                    place(SMALLS + i, 0, 0, SMALL_PAGE, (uint16_t)k * 512);
                } else {
                    if (!(small[i].kind & 1))
                        k += 2;
                    place(SMALLS + i, 0, 0, SMALL_PAGE, (uint16_t)k * 1024);
                }
                b->x = left_of(x & 0xF8);
                b->y = ground - (two ? 0x0C : 0x18);
            }
            if (shot[i].dx && shot[i].dx != 0xFF) {
                place(SHOTS + i, 0, 0, 0xFF, 0);
                b->x = left_of(shot[i].x & 0xF8);
                b->y = shot[i].y;
            }
        }
    }
    if (two && flags & 0x80 && !torch)
        hides = 1;
    for (i = 0; i != 4; ++i)
        if (!(thing[i].id & 0x80) && !hides) {
            place(THINGS + i, 0, 0, THINGS_PAGE, (uint16_t)thing[i].id << 8);
            b->x = thing[i].x & 0xF8;
            b->y = thing[i].y;
        }
    if (flags & 0x20) {
        place(SHELF, 0, 0, ITEMS_PAGE, SHELF_AT);
        b->x = door_b;
        b->y = ground - 0x30;
    }
    return 0;
}

void *v_still(void)
{
    uint8_t i;

    for (i = 0; i != BODIES; ++i) {
        bodies[i].from_x = bodies[i].x;
        bodies[i].from_y = bodies[i].y;
        bodies[i].was_on = bodies[i].on;
    }
    return 0;
}

/* A shot is a short light line, all ours. */
static void send_shot(void)
{
    static const uint8_t line[3] = { GOLD + 2, GOLD + 7, GOLD + 2 };
    uint8_t x, y;

    for (y = 0; y != 16; ++y)
        for (x = 0; x != 16; ++x)
            port_pattern = y < 3 && x < 8 ? line[y] : CLEAR;
}

/* The pictures that changed go to the pattern memory. */
static void send(void)
{
    const form_t *f = forms;
    uint8_t n, i;

    b = bodies;
    for (n = 0; n != BODIES; ++n, ++b, ++f) {
        if (!b->on || (b->has_page == b->page && b->has_off == b->off))
            continue;
        b->has_page = b->page;
        b->has_off = b->off;
        port_slot = f->pattern;
        if (b->page == 0xFF) {
            send_shot();
            continue;
        }
        MAP(1, b->page);
        b_src = 0x2000 + b->off;
        i = f->cols * f->rows;
        if (two && n >= SMALLS && n < SMALLS + 4)
            i = 2;
        for (; i; --i, b_src += 256)
            send_tile();
    }
}

static uint8_t between(int16_t d)
{
    return d > -20 && d < 20;
}

void *v_frame(void)
{
    const form_t *f = forms;
    uint8_t n, c, r, p, high;
    int16_t x, y, sx, sy;

    send();
    port_slot = 0;
    b = bodies;
    for (n = 0; n != BODIES; ++n, ++b, ++f) {
        x = b->x;
        y = b->y;
        if (b->on && b->was_on) {
            sx = x - b->from_x;
            sy = y - b->from_y;
            if (between(sx) && between(sy)) {
                x = b->from_x + ((sx * part) >> 4);
                y = b->from_y + ((sy * part) >> 4);
            }
        }
        x += win_x + 32;
        y += win_y + 32;
        p = f->pattern;
        high = two && n >= SMALLS && n < SMALLS + 4 ? 1 : n == ANIM && anim == 2 ? 1 : f->rows;
        for (r = 0; r != f->rows; ++r)
            for (c = 0; c != f->cols; ++c, ++p) {
                sx = x + ((b->mirror ? f->cols - 1 - c : c) << 4);
                sy = y + (r << 4);
                port_attribute = (uint8_t)sx;
                port_attribute = (uint8_t)sy;
                port_attribute = b->mirror | (sx >> 8 & 1);
                port_attribute = b->on && r < high && sx > 0 && sy > 0 && sy < 224 && !(n == ANIM && anim == 2 && c) ? 0xC0 | p : 0x40;
                port_attribute = 0;
            }
    }
    return 0;
}

/* The pointer of the screen with his things. */
void pointer_draw(void)
{
    uint8_t i;
    uint16_t x = ptr_x + 32;

    if (!pointer_on) {
        pointer_on = 1;
        port_slot = 0;
        MAP(1, ITEMS_PAGE);
        b_src = 0x2000 + POINTER_AT;
        send_tile();
        b_src += 256;
        send_tile();
    }
    port_slot = 0;
    for (i = 0; i != 2; ++i, x += 16) {
        port_attribute = (uint8_t)x;
        port_attribute = ptr_y + 32;
        port_attribute = x >> 8;
        port_attribute = 0xC0 | i;
        port_attribute = 0;
    }
}
