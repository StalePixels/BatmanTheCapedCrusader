/* The screens that are not a room: what he has, and the messages. */
#include "sprite/sprite.h"
#include "view.h"

void pointer_draw(void);

/* The texts of each part, and where v_say puts them. */
enum { SAY_QUIT, SAY_LOST, SAY_WON, SAY_PHOTO, SAY_EAR };
static const uint16_t texts[2][5] = {
    { 0xB202, 0xB1D5, 0xB127, 0, 0 }, { 0xB60B, 0xB5DE, 0xB3B1, 0xB335, 0xB2E8 } };
static const uint16_t got_texts[2] = { 0xACCD, 0xAF08 };

#define PLACES   0x9100         /* x and y of the 7 pictures, then of the 10 pockets */
#define PICTURES 0x912A         /* the bytes of the 7 pictures */
#define LOWER    0x914C         /* and of those under the 4 bars */
#define FIRST_ICON 0xE0A2
#define BOMBS    0x967F
#define BOMBS_AT 0x9689

#define BAR_TOP  0x70
#define BAR_LOW  0xB0

static uint8_t was_energy[4], was_picked, was_blink;

static void icon(uint16_t src, uint8_t x, uint8_t y)
{
    tile16(PAGE_COMMON + 5, (uint16_t)(uint8_t)((src - FIRST_ICON) / 36) << 8, x, y, 16);
}

static void digits(void)
{
    letter('0' + percent / 100, 14, 2, 0x4F);
    letter('0' + percent / 10 % 10, 15, 2, 0x4F);
    letter('0' + percent % 10, 16, 2, 0x4F);
    letter('%', 17, 2, 0x4F);
}

static void bar(uint8_t n)
{
    static const uint8_t ramps[4] = { RED, GOLD, GREEN, CYAN };
    uint8_t x = 0x61 + (n << 4), v = energy[n], y;

    if (v > 0x40)
        v = 0x40;
    rect(x, BAR_TOP, 14, 0x40 - v, GREY + 1);
    for (y = BAR_LOW - v; y != BAR_LOW; ++y) {
        rect(x, y, 14, 1, ramps[n] + 3 + ((uint8_t)(BAR_LOW - y) >> 4));
        rect(x + 2, y, 3, 1, ramps[n] + 5 + ((uint8_t)(BAR_LOW - y) >> 5));
    }
    was_energy[n] = energy[n];
}

static void lower(uint8_t n, uint8_t on)
{
    uint8_t x = 0x60 + (n << 4);

    if (on)
        icon(WORD(LOWER + n * 2), x, BAR_LOW);
    else
        rect(x, BAR_LOW, 16, 16, 0);
}

/* The frame around the pocket that he has chosen. `n` counts from 10 down. */
static void chosen(uint8_t n, uint8_t v)
{
    uint16_t at = PLACES + 14 + (uint8_t)((10 - n) << 1);
    uint8_t x = AT(at)[0], y = AT(at + 1)[0];

    if (n & 0x80)
        return;
    rect(x - 3, y - 3, 22, 1, v);
    rect(x - 3, y + 10, 22, 1, v);
    rect(x - 3, y - 3, 1, 14, v);
    rect(x + 18, y - 3, 1, 14, v);
}

/* A box of the status screens. */
static void frame(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t fill)
{
    rect(x + 1, y - 2, w - 2, h + 4, GREY + 7);
    rect(x - 2, y + 1, w + 4, h - 2, GREY + 7);
    rect(x - 1, y - 1, w + 2, h + 2, GREY + 7);
    rect(x, y, w, h, fill);
}

static void status_draw(void)
{
    uint16_t at = PLACES;
    uint8_t i;

    rect(0, 0, 256, 192, 0);
    frame(104, 8, 48, 24, BLUE + 3);
    digits();
    for (i = 0; i != 7; ++i, at += 2)
        icon(WORD(PICTURES + i * 2), AT(at)[0], AT(at + 1)[0]);
    for (i = 0; i != 10; ++i, at += 2)
        if (pocket[i])
            tile16(PAGE_PART + 6, (uint16_t)pocket_id[10 - i] << 8, AT(at)[0], AT(at + 1)[0], 8);
    for (i = 0; i != 4; ++i) {
        bar(i);
        lower(i, 1);
    }
    if (two)
        for (i = 0; i != 10; ++i)
            tile16(PAGE_PART + 7, AT(BOMBS + i)[0] & 0x80 ? 0x1100 : 0x1000,
                AT(BOMBS_AT + i * 2)[0], AT(BOMBS_AT + 1 + i * 2)[0], 16);
}

static void status_inks(void)
{
    page_colour = 0;
    inks_page();
    inks_figures(RPC_SELECT_LAYER_2_PALETTE_0);
}

void *v_status(void)
{
    sprites_off();
    status_draw();
    flip();
    status_inks();
    sp_spr_clip_set(0, 255, 0, 191);
    same();
    was_picked = 0xFF;
    was_blink = 0;
    return 0;
}

/* Small changes go straight to the picture that shows. */
static void shown(void)
{
    hidden = hidden == PAGE_L2_A ? PAGE_L2_B : PAGE_L2_A;
}

void *v_status_pass(void)
{
    uint8_t i, blink = 0;

    pointer_draw();
    shown();
    if (picked != was_picked) {
        chosen(was_picked, 0);
        chosen(picked, GOLD + 6);
        was_picked = picked;
    }
    for (i = 0; i != 4; ++i)
        if (!energy[i] || (energy[i] < 9 && pass_n & 0x10))
            blink |= 1 << i;
    for (i = 0; i != 4; ++i)
        if ((blink ^ was_blink) & 1 << i)
            lower(i, !(blink & 1 << i));
    was_blink = blink;
    shown();
    return 0;
}

void *v_score(void)
{
    shown();
    digits();
    shown();
    return 0;
}

/* The colour of the page, one on from the last. */
void *v_colour(void)
{
    page_wish = (page_wish + 1) & 7;
    return 0;
}

/* He has something new: thing `arg`. */
void *v_got(void)
{
    uint16_t at = P.names;
    uint8_t n = arg, c, len = 0;

    sprites_off();
    same();
    box(52, 68, 152, 64, GREY + 7);
    say(got_texts[two]);
    for (; n; --n)
        while (!(AT(at++)[0] & 0x80))
            ;
    while (!(AT(at + len)[0] & 0x80))
        ++len;
    ++len;
    say_x = 16 - (len >> 1) - (len & 1);
    for (; len; --len, ++at) {
        c = AT(at)[0] & 0x7F;
        letter(c, say_x++, 14, 0x78);
    }
    tile16(PAGE_PART + 6, (uint16_t)arg << 8, 120, 96, 8);
    flip();
    return 0;
}

void *v_say(void)
{
    static const uint16_t shot_of[3] = { 0xCC80, 0xEC00, 0xEA80 };
    static const uint8_t shot_x[3] = { 0x70, 0x60, 0x88 };
    uint8_t i;

    sprites_off();
    if (arg == SAY_QUIT)
        status_inks();
    if (arg == SAY_LOST || arg == SAY_WON)
        same();
    say(texts[two][arg]);                       /* the others start with an empty screen */
    if (arg == SAY_LOST)
        figure_draw(0xC800, 0x70, 0x30);
    if (arg == SAY_PHOTO) {
        frame(80, 56, 88, 72, GREY + 6);
        for (i = 0; i != 3; ++i)
            figure_draw(shot_of[i], shot_x[i], i ? 0x4A : 0x48);
    }
    if (arg == SAY_EAR)
        frame(108, 60, 40, 56, 0);
    flip();
    if (arg == SAY_EAR) {
        same();
        v_robin();
    }
    return 0;
}

/* Part 2: Robin in his ropes. */
void *v_robin(void)
{
    uint8_t i;
    uint16_t off = rnd[0] & 3 ? 0x1200 : 0x1800;

    shown();
    for (i = 0; i != 6; ++i, off += 256)
        tile16(PAGE_PART + 7, off, 112 + (i & 1) * 16, 64 + (i >> 1) * 16, 16);
    shown();
    return 0;
}

/* --- the menus -------------------------------------------------------------------- */

#define SECOND 0x04             /* the second palette of Layer 2 is the one that shows */

/* The screen of the disk that asks for the part, in page 11: a letter is lighter to its
 * foot. It has the other palette, so that the loading screen can come back. */
void *v_menu(void)
{
    const uint8_t *s = (const uint8_t *)0x2000;
    uint8_t x, y, v, m, attr, ink;
    uint8_t *d;

    for (y = 0; y != 192; ++y) {
        MAP(1, 11);
        MAP(2, hidden + (y >> 5));
        d = (uint8_t *)(0x4000 | (uint16_t)(y & 31) << 8);
        for (x = 0; x != 32; ++x) {
            v = s[(uint16_t)(y & 0xC0) << 5 | (uint16_t)(y & 7) << 8 | (uint16_t)(y & 0x38) << 2 | x];
            attr = s[0x1800 + ((uint16_t)(y & 0xF8) << 2) + x];
            ink = attr & 7 ? hues[attr & 7] + 3 + ((y & 7) >> 1) : 0;
            for (m = 0x80; m; m >>= 1)
                *d++ = v & m ? ink : 0;
        }
    }
    inks_figures(RPC_SELECT_LAYER_2_PALETTE_1);
    flip();
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_1 | SECOND);
    return 0;
}

void *v_menu_off(void)
{
    flip();
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_0);
    return 0;
}

void *v_inks_title(void)
{
    inks_figures(RPC_SELECT_SPRITES_PALETTE_0);
    status_inks();
    return 0;
}

/* The dots under the name of the part. */
void *v_line(void)
{
    uint8_t x = two ? 0x20 : 0x38, n = two ? 96 : 72;

    for (; n; --n, x += 2)
        rect(x, 0x51, 1, 1, (two ? CYAN : GREEN) + 5);
    return 0;
}

void *v_same(void)
{
    same();
    return 0;
}

/* Room for the names of the keys, under the logo. */
void *v_keys(void)
{
    rect(0, 88, 256, 104, 0);
    return 0;
}

/* The key `arg` for direction arg16. */
void *v_key(void)
{
    shown();
    letter(arg, 20, 14 + (uint8_t)arg16, 0x46);
    shown();
    return 0;
}
