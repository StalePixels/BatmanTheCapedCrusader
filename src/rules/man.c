/* Batman: what the keys make him do, pass by pass. */
#include "rules.h"

enum { STANDS, LEFT, RIGHT, ACTS, CLIMBS, HURT, FALLS, STEPS_LEFT, STEPS_RIGHT, JUMPS };

/* The eight sides of `face`: 0 back, 2 right, 4 front, 6 left. Pose 2 + face shows it. */
#define SIDE_BACK  0
#define SIDE_RIGHT 2
#define SIDE_FRONT 4
#define SIDE_LEFT  6

#define POSE_DUCK_LEFT  0x15
#define POSE_DUCK_RIGHT 0x18

/* Moves of the arms and legs: poses, bit 7 at the last. */
#define PUNCH_LEFT  0x9530
#define PUNCH_RIGHT 0x9538
#define THROW_LEFT  0x9540
#define THROW_RIGHT 0x9546
#define KICK_LEFT   0x954C
#define KICK_RIGHT  0x9555

void man_hit(void)
{
    stun = 6;
    if (st == HURT)
        return;
    was_st = st;
    was_y = man_y;
    was_pose = man_pose;
    man_y = ground - 0x30;
    man_pose = (pass_n & 1) + 0x1E;
    st = HURT;
}

/* One step around towards a direction of the keys. */
static void turn(uint8_t dir)
{
    uint8_t to = AT(P.turns + dir)[0], by;

    if (to & 0x80)
        return;
    by = turn_add ? to + face : to - face;
    if (!by)
        return;
    face = (face + (by & 4 ? 0xFF : 1)) & 7;
    man_pose = face + 2;
}

static void turn_keys(void)
{
    turn(keys & 0x0F);
}

static void duck(uint8_t pose)
{
    turned = pose;
    man_pose = pose;
}

static void act(uint16_t at)
{
    st = ACTS;
    script = at;
}

static void walk_left(void)
{
    if (face != SIDE_LEFT) {
        turn_keys();
        return;
    }
    if (flags & 2) {
        if (man_x == 0xF8) {
            room_leave(0);
            return;
        }
    } else if (!man_x || step_left == man_x) {  /* a fault: with an exit, no step stops him */
        return;
    }
    man_pose = 0;
    st = LEFT;
    count = 2;
}

static void walk_right(void)
{
    if (face != SIDE_RIGHT) {
        turn_keys();
        return;
    }
    if (flags & 1) {
        if ((uint8_t)(win_w - 0x10) == man_x) {
            room_leave(1);
            return;
        }
    } else if ((uint8_t)(win_w - 0x18) == man_x) {
        return;
    }
    if (step_right == man_x)
        return;
    man_pose = 1;
    st = RIGHT;
    count = 2;
}

/* On to a rope or a stair, when he is at its column. */
static void climb_on(uint8_t col, uint8_t pose)
{
    if (man_x >> 3 != col)
        return;
    man_y -= 8;
    man_pose = pose;
    st = CLIMBS;
}

static void up_right(void)
{
    if (stair_up)
        climb_on(stair_up - 3, 0x1B);
    else if (rope)
        climb_on(rope_on - 3, 0x1B);
}

static void up_left(void)
{
    if (stair_right)
        climb_on(stair_right + 1, 0x1A);
    else if (rope)
        climb_on(rope_on + 1, 0x1A);
}

static void door(uint8_t at, uint8_t exit)
{
    at += 0x10;
    if (man_x >= at || (uint8_t)(man_x + 0x18) < at)
        return;
    room_leave(flags & 0x40 ? exit + 2 : exit);
}

static void up(void)
{
    if (face != SIDE_BACK) {
        turn_keys();
        return;
    }
    up_right();
    up_left();
    if (flags & 0x10)
        door(door_a, 4);
}

static void down(void)
{
    if (face != SIDE_FRONT) {
        turn_keys();
        return;
    }
    if (flags & 0x20)
        door(door_b, 5);
}

static void jump(uint8_t side, uint8_t step, uint8_t pose, uint8_t to)
{
    if (face != side) {
        turn_keys();
        return;
    }
    if (step != 0xFF)
        return;
    way = to;
    st = JUMPS;
    jump_n = 8;
    man_pose = pose;
}

/* Fire with a side: a blow, or the batarang when he has it in his hand. */
static void strike(uint8_t side)
{
    uint8_t left = side == SIDE_LEFT;

    if (face != side) {
        turn_keys();
        return;
    }
    if (!can_throw) {
        act(left ? PUNCH_LEFT : PUNCH_RIGHT);
        return;
    }
    if (!(bat_n & 0x80))
        return;
    bat_x = left ? man_x - 0x10 : man_x + 0x20;
    throw_dx = left ? 0xF8 : 8;
    bat_n = 4;
    bat_y = man_y + 8;
    act(left ? THROW_LEFT : THROW_RIGHT);
}

static void kick(uint8_t side, uint8_t pose, uint16_t move)
{
    if (face != side) {
        turn_keys();
        return;
    }
    if (man_pose != pose)
        act(move);
}

static uint8_t pocket_free(void)
{
    uint8_t p;

    for (p = 0; p != 10; ++p)
        if (!pocket[p])
            return 1;
    return 0;
}

/* The thing that he stands at, or 4. */
static uint8_t thing_near(void)
{
    uint8_t i;

    for (i = 0; i != 4; ++i) {
        if (thing[i].id & 0x80)
            return 4;
        if (!apart(man_x + 8, 8, thing[i].x, 8) && !apart(man_y, 0x2C, thing[i].y, 8))
            return i;
    }
    return 4;
}

/* Fire and down: takes a thing that lies here, or shows what he has. */
static void take(void)
{
    uint8_t i = thing_near();

    if (i != 4 && pocket_free()) {
        thing_take(i);
        return;
    }
    if (face != SIDE_FRONT) {
        turn_keys();
        return;
    }
    status_run();
    if (!over)
        room_again();
}

static void gets_up(void)
{
    if (man_pose == POSE_DUCK_LEFT)
        man_pose = 0x0A;
    if (man_pose == POSE_DUCK_RIGHT)
        man_pose = 0x0E;
}

static void stands(void)
{
    static uint8_t set;         /* zsdcc warns of the switch when it knows the range */

    set = keys & 0x1F;
    switch (set) {
    case 0: case 3:
        gets_up();
        return;
    case 1: case 13:
        walk_right();
        return;
    case 2: case 14:
        walk_left();
        return;
    case 4: case 7:
        down();
        return;
    case 5:
        if (face == SIDE_RIGHT)
            duck(POSE_DUCK_RIGHT);
        else
            turn_keys();
        return;
    case 6:
        if (face == SIDE_LEFT)
            duck(POSE_DUCK_LEFT);
        else
            turn_keys();
        return;
    case 8: case 11: case 24: case 27:
        up();
        return;
    case 9:
        up_right();
        return;
    case 10:
        up_left();
        return;
    case 17: case 29:
        strike(SIDE_RIGHT);
        return;
    case 18: case 30:
        strike(SIDE_LEFT);
        return;
    case 20: case 23:
        take();
        return;
    case 21:
        kick(SIDE_RIGHT, 0x19, KICK_RIGHT);
        return;
    case 22:
        kick(SIDE_LEFT, 0x18, KICK_LEFT);
        return;
    case 25:
        jump(SIDE_RIGHT, step_right, 0x13, 0);
        return;
    case 26:
        jump(SIDE_LEFT, step_left, 0x12, 0xFF);
        return;
    }
}

/* Half a stride. At a pole he goes over to it. */
static void stride(uint8_t dx, uint8_t col, uint8_t ahead, uint8_t to)
{
    man_x += dx;
    if (!--count) {
        st = STANDS;
        man_pose = man_pose ? 0x0E : 0x0A;
        stands();
        return;
    }
    if (pole && col && (uint8_t)((man_x >> 3) + ahead) == col)
        st = to;
}

/* Down along the pole, turning to its side. */
static void pole_step(uint8_t dx, uint8_t side, uint8_t dir, uint8_t pose)
{
    if (side == SIDE_RIGHT)
        turn_add = 1;
    man_x += dx;
    if (face != side) {
        turn(dir);
        return;
    }
    if (side == SIDE_RIGHT)
        turn_add = 0;
    man_x += dx + dx;
    man_y += 8;
    man_pose = pose;
    st = CLIMBS;
}

static void climbs(void)
{
    uint8_t v = keys >> 2 & 3, y;

    turned = P.slide + v;
    v = AT(P.slide + v)[0];
    if (!v || pass_n & 1)
        return;
    man_y += v;
    y = man_y & 0xF8;
    if (pole && y >> 3 == pole) {               /* the top: he steps off */
        man_y = y;
        man_pose = stair_up ? 1 : 0;
        st = stair_up ? RIGHT : LEFT;
        face = stair_up ? SIDE_RIGHT : SIDE_LEFT;
        count = 8;
        return;
    }
    if ((uint8_t)(ground - 0x30) == y && (!(flags & 4) || keys & 3)) {
        face = SIDE_FRONT;
        man_pose = 6;
        st = STANDS;
        return;
    }
    switch (flags & 0x0C) {
    case 4:
        if (y == 0xF8)
            man_y = 0;
        else if ((uint8_t)(win_h - 8) == y)
            room_leave(2);
        return;
    case 8:
        if (y == 0xD8)
            room_leave(3);
        return;
    case 12:
        if ((uint8_t)(win_h - 8) == y)
            room_leave(2);
        else if (y == 0xD8)
            room_leave(3);
        return;
    }
}

/* From above, into the first room. */
static void falls(void)
{
    if (!(pass_n & 1))
        ++gravity;
    man_y = (man_y + gravity) & 0xFE;
    if (man_y != 0x50)
        return;
    man_pose = POSE_DUCK_LEFT;
    sound_ask(1);
    st = STANDS;
}

static void hurt(void)
{
    sound_ask(4);
    energy_less();
    if (--stun)
        return;
    st = was_st;
    man_y = was_y;
    man_pose = was_pose;
}

static void jumps(void)
{
    if (way & 0x80) {
        man_x -= 2;
        if ((uint8_t)(man_x - 0x18) >= 0xD8)
            way = 0;
    } else {
        man_x += 2;
        if ((uint8_t)(win_w - 0x28) < man_x)
            way = 0xFF;
    }
    if (--jump_n) {
        man_y = ground - AT(P.jump + jump_n)[0];
        return;
    }
    man_x &= 0xF8;
    man_y -= 6;
    duck(man_pose & 1 ? POSE_DUCK_RIGHT : POSE_DUCK_LEFT);
    st = STANDS;
}

static void acts(void)
{
    uint8_t v = AT(script)[0];

    ++script;
    man_pose = v & 0x7F;
    if (v & 0x80)
        st = STANDS;
}

static void man_does(void)
{
    switch (st) {
    case STANDS:      stands(); return;
    case LEFT:        stride(0xFC, stair_up, 0, STEPS_LEFT); return;
    case RIGHT:       stride(4, stair_right, 3, STEPS_RIGHT); return;
    case ACTS:        acts(); return;
    case CLIMBS:      climbs(); return;
    case HURT:        hurt(); return;
    case FALLS:       falls(); return;
    case STEPS_LEFT:  pole_step(0xFC, SIDE_RIGHT, 1, 0x1B); return;
    case STEPS_RIGHT: pole_step(4, SIDE_LEFT, 2, 0x1A); return;
    case JUMPS:       jumps(); return;
    }
}

void man_pass(void)
{
    if (two && level == 2 && !negative)         /* the air of the sewer, without a mask */
        energy_less();
    turned = 0;
    if (!pass_n)
        energy_less();
    if (pass_n & 1) {
        if (!two && negative && !--negative)
            view_negative();
        if (eaten) {
            --eaten;
            if (two)
                return;                         /* he is slow */
            man_does();                         /* he is fast */
            if (over)
                return;
        }
    }
    man_does();
}
