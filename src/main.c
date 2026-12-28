/* The start, the time, the sound of the game, and what the rules ask for. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "game.h"

__sfr __banked __at 0xFFFD ay_select;
__sfr __banked __at 0xBFFD ay_value;

volatile uint8_t frames;
uint8_t sixty;
uint8_t arg, part;
uint16_t arg16;
uint8_t hidden = PAGE_L2_B;
orig_read_t request;

/* For the tests. */
uint16_t passes_made, pictures_made;
uint8_t playing;
uint8_t test_go, test_level, test_cell, test_x;     /* the next pass starts in another room */

static uint8_t vectors[32 + 31];

/* --- the sound of the game ------------------------------------------------------
 *
 * The original plays a byte of a sound until the next interrupt: half a wave is as many
 * loops of 27 T-states as the byte says, and an odd byte is noise. Here the bytes wait in
 * a queue, each with its time, and the interrupt gives them to the AY. */
#define QUEUE 8
static volatile uint8_t queue_in, queue_out;
static uint8_t queue_byte[QUEUE], queue_time[QUEUE];
static int8_t left;             /* of the byte that plays. A frame at 50 Hz is 12 */
static uint8_t sounds;
uint16_t sound_at;               /* the next byte. Not static: a test reads it */
static uint8_t paced;           /* two bytes for the 3 frames of a pass */

static void ay(uint8_t reg, uint8_t v)
{
    ay_select = reg;
    ay_value = v;
}

static void tone(uint8_t c)
{
    uint16_t p;

    if (!c) {
        ay(8, 0);
        return;
    }
    if (c & 1) {
        ay(6, c > 0x78 ? 31 : 16 + (c >> 3));
        ay(7, 0x37);
    } else {
        p = ((uint16_t)c * 7 >> 2) + 2;
        ay(0, (uint8_t)p);
        ay(1, p >> 8);
        ay(7, 0x3E);
    }
    ay(8, 13);
}

static void frame_interrupt(void)
{
    ++frames;
    if (!sounds)
        return;
    left -= sixty ? 10 : 12;
    while (left <= 0) {
        if (queue_in == queue_out) {
            left = 0;
            sounds = 0;
            ay(8, 0);
            return;
        }
        left += queue_time[queue_out];
        tone(queue_byte[queue_out]);
        queue_out = (queue_out + 1) & (QUEUE - 1);
    }
}

static uint8_t waiting(void)
{
    return (queue_in - queue_out) & (QUEUE - 1);
}

static void sound_put(uint8_t c)
{
    if (paced) {                                /* a pass never waits for the sound */
        if (waiting() > 4 || (!c && !sounds))
            return;
    } else {
        while (waiting() > 1)
            ;
    }
    queue_byte[queue_in] = c;
    queue_time[queue_in] = paced ? 18 : 12;
    queue_in = (queue_in + 1) & (QUEUE - 1);
    sounds = 1;
}

void silence(void)
{
    uint8_t i;

    for (i = 8; i != 11; ++i)
        ay(i, 0);
}

void view_sound(uint8_t n)
{
    sound_at = WORD((two ? 0x965A : 0x91C4) + n * 2);
}

void sound_step(void)
{
    uint8_t c = 0, n;

    if (snd) {
        c = orig_get(sound_at++);
        if (c == 0xFF) {
            snd = 0;
            c = 0;
        } else if (c & 1) {                     /* noise takes random numbers */
            for (n = 35000U / (3500 + 27 * c); n; --n)
                rnd_step();
        }
    }
    sound_put(c);
}

void view_tone(uint8_t half)
{
    sound_put(half);
}

void view_waits(void)
{
    paced = 0;
}

/* --- the memory ------------------------------------------------------------------ */

void rom_in(void)
{
    ZXN_NEXTREG(REG_MMU0, 0xFF);
    ZXN_NEXTREG(REG_MMU1, 0xFF);
    ZXN_NEXTREG(REG_MMU2, 10);
    ZXN_NEXTREG(REG_MMU3, 11);
}

void tables_in(void)
{
    ZXN_NEXTREGA(REG_MMU0, PAGE_TABLES);
}

uint8_t orig_get(uint16_t a)
{
    ZXN_NEXTREGA(REG_MMU1, PAGE_OF(a));
    return *(const uint8_t *)(0x2000 | OFFSET(a));
}

void orig_put(uint16_t a, uint8_t v)
{
    ZXN_NEXTREGA(REG_MMU1, PAGE_OF(a));
    *(uint8_t *)(0x2000 | OFFSET(a)) = v;
}

/* --- the keys --------------------------------------------------------------------- */

/* The half row and the bits of each key: one more that counts as a key, fire, up, down,
 * left, right. */
uint8_t key_map[12];
uint8_t stick;                  /* a Kempston joystick */

uint8_t keys_get(void)
{
    const uint8_t *k = key_map;
    uint8_t i, v = 0;

    if (stick)
        return z80_inp(0x1F) & 31;
    for (i = 6; i; --i, k += 2) {
        v <<= 1;
        if ((z80_inp((uint16_t)k[0] << 8 | 0xFE) | k[1]) != 0xFF)
            v |= 1;
    }
    return v;
}

uint8_t any_key(void)
{
    return ~z80_inp(0x00FE) & 31;
}

uint8_t yes_key(void)
{
    return !(z80_inp(0xDFFE) & 16);
}

/* --- time -------------------------------------------------------------------------- */

void frame_wait(uint8_t n)
{
    static uint8_t fifth;
    uint8_t was;

    for (; n; --n) {
        was = frames;
        while (was == frames)
            ;
        if (sixty && ++fifth == 5) {
            fifth = 0;
            was = frames;
            while (was == frames)
                ;
        }
    }
}

/* A pass of the rules is 3 frames at 50 Hz: 18 units of time. */
#define PASS 18
static uint8_t clock, seen;

static void pass_shown(void)
{
    uint8_t n;

    do {
        while (seen == frames)
            ;
        n = frames - seen;
        seen += n;
        clock += n > 4 ? PASS : (sixty ? 5 : 6) * n;
        part = clock >= PASS ? 16 : (uint8_t)(clock * 16) / PASS;
        VIEW(v_frame);
        ++pictures_made;
    } while (clock < PASS);
    clock -= PASS;
    if (clock > PASS)                           /* it cannot catch up with more */
        clock = 0;
}

/* --- what the rules ask of the view -------------------------------------------------- */

void view_ghost(void)       { VIEW(v_ghost); }
void view_page(void)        { VIEW(v_page); }
void view_room(void)        { VIEW(v_room); }
void view_open(void)        { VIEW(v_open); }
void view_status(void)      { VIEW(v_status); }
void view_status_pass(void) { VIEW(v_status_pass); }
void view_score(void)       { VIEW(v_score); }
void view_robin(void)       { VIEW(v_robin); }
void view_colour(void)      { VIEW(v_colour); }
void view_negative(void)    { VIEW(v_negative); }

void view_fade(uint8_t kind)
{
    arg = kind;
    VIEW(v_fade);
}

void view_got(uint8_t id)
{
    arg = id;
    VIEW(v_got);
}

void view_say(uint8_t n)
{
    arg = n;
    VIEW(v_say);
}

/* --- the game ------------------------------------------------------------------------ */

static void play(void)
{
    paced = 0;
    RULES(rules_start);
    VIEW(v_moves);
    VIEW(v_still);
    seen = frames;
    clock = 0;
    while (!over) {
        if (test_go) {
            test_go = 0;
            level = test_level;
            cell = test_cell;
            RULES(room_again);
            st = 0;
            man_x = test_x;
            man_y = ground - 0x30;
            man_pose = 0x0A;
        }
        paced = 1;
        RULES(rules_pass_a);
        RULES(rules_pass_b);
        ++passes_made;
        VIEW(v_moves);
        if (!paced) {                           /* it was somewhere else: no way to show */
            VIEW(v_still);
            seen = frames;
            clock = 0;
        }
        pass_shown();
    }
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);          /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    sixty = sp_video_is_60hz();
    LOAD(load_start);
    VIEW(v_start);
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame_interrupt);
    LOAD(disk_menu);
    LOAD(load_part);
    RULES(rules_part);
    LOAD(title);
    playing = 1;
    for (;;)
        play();
}
