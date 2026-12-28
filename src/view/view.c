/* The page and its panels, on the two pictures of Layer 2. */
#include "dma/dma.h"
#include "sprite/sprite.h"
#include "view.h"
#include "arts.h"

const uint8_t hues[8] = { GREY, BLUE, RED, MAGENTA, GREEN, CYAN, GOLD, GREY };

/* The faint shade of each index of the level's palette. */
static uint8_t faint_room[511];
#define FAINT ((uint8_t *)(((uint16_t)faint_room + 255) & 0xFF00))
static uint8_t shown_level;     /* the level of the panel that shows */
static uint8_t inverted;

/* --- the palettes ------------------------------------------------------------ */

#define INKS     0x2000         /* PAGE_INKS in MMU1 */
#define FIGURES  8              /* the palettes of the sprites are after the 8 of the levels */
#define FILLS    (INKS + 10 * 512)
#define L2_INKS  RPC_SELECT_LAYER_2_PALETTE_0
#define SPR_INKS RPC_SELECT_SPRITES_PALETTE_0

/* A colour as a shade of grey, 0 to 7: green counts most. */
static uint8_t grey_of(uint8_t high, uint8_t low)
{
    return ((high >> 5) + (high >> 1 & 14) + ((high << 1 | low) & 7)) >> 2;
}

static void ink(uint8_t high, uint8_t low)
{
    if (mono) {
        uint8_t v = grey_of(high, low);

        high = v << 5 | v << 2 | v >> 1;
        low = v & 1;
    }
    ZXN_NEXTREGA(REG_PALETTE_VALUE_16, high);
    ZXN_NEXTREGA(REG_PALETTE_VALUE_16, low);
}

static void inks(uint8_t n, uint8_t select, uint8_t from, uint8_t to)
{
    const uint8_t *p = (const uint8_t *)(INKS + n * 512 + from * 2);
    uint8_t v;

    MAP(1, PAGE_INKS);
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, select);
    ZXN_NEXTREGA(REG_PALETTE_INDEX, from);
    do {
        v = *p++;
        if (inverted && n >= FIGURES && from >= 72 && from < 104)
            ink(~v, ~*p++ & 1);
        else
            ink(v, *p++);
    } while (from++ != to);
}

/* The page: 7 shades that go up to its own colour. */
void inks_page(void)
{
    static const uint8_t full[8] = { 0, 2, 0xA0, 0xA2, 0x14, 0x16, 0xB4, 0xB6 };
    uint8_t i, c = full[page_colour], r = c >> 5, g = c >> 2 & 7, b = (c & 3) << 1;

    ZXN_NEXTREGA(REG_PALETTE_CONTROL, L2_INKS);
    ZXN_NEXTREGA(REG_PALETTE_INDEX, PAPER);
    if (b == 4)
        b = 5;
    for (i = 0; i != 8; ++i) {
        uint8_t k = i + 9, x = page_colour ? 0 : (7 - i) >> 1;

        ink((uint8_t)((r * k >> 4) + x) << 5 | ((g * k >> 4) + x) << 2 | (uint8_t)((b * k >> 4) + x) >> 1, ((b * k >> 4) + x) & 1);
    }
    if (mono) {
        r = grey_of(c, c >> 1 & 1);
        c = r << 5 | r << 2 | r >> 1;
    }
    ZXN_NEXTREGA(REG_FALLBACK_COLOR, c);
}

void inks_figures(uint8_t select)
{
    inks(FIGURES + two, select, 16, 255);
}

void inks_level(void)
{
    const uint8_t *p = (const uint8_t *)(INKS + (two * 4 + level) * 512);
    uint8_t *f = FAINT;
    uint8_t i = 0, v;

    inks(two * 4 + level, L2_INKS, 16, 255);
    do {                                        /* 7 shades, up to that of the page */
        v = *p;
        p += 2;
        *f++ = PAPER + 1 + ((uint8_t)((v >> 5) + (v >> 1 & 14) + (v << 1 & 6)) >> 2);
    } while (++i);
    FAINT[0] = PAPER + 1;
    shown_level = level;
}

/* --- to the hidden picture ---------------------------------------------------- */

#define SCREEN2(x, y) (0x4000 | (uint16_t)((y) & 31) << 8 | (uint8_t)(x))
#define ROW(y) MAP(2, hidden + ((uint8_t)(y) >> 5))

void rect(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t v)
{
    for (; h; --h, ++y) {
        ROW(y);
        sp_dma_fill((void *)SCREEN2(x, y), w, v);
    }
}

/* A box of a comic: a black line with cut corners, and a shadow on the page. */
void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t fill)
{
    rect(x + 1, y + h + 2, w + 2, 2, PAPER + 2);
    rect(x + w + 2, y + 1, 2, h + 1, PAPER + 2);
    rect(x - 1, y - 2, w + 2, h + 4, 0);
    rect(x - 2, y - 1, w + 4, h + 2, 0);
    if (fill)
        rect(x, y, w, h, fill);
}

/* A tile of 16 x 16. */
void tile16(uint8_t page, uint16_t off, uint8_t x, uint8_t y, uint8_t rows)
{
    const uint8_t *s = (const uint8_t *)(0x2000 + off);
    uint8_t *d, i;

    MAP(1, page);
    for (; rows; --rows, ++y) {
        ROW(y);
        d = (uint8_t *)SCREEN2(x, y);
        for (i = 16; i; --i, ++d, ++s)
            if (*s != CLEAR)
                *d = *s;
    }
}

void figure_draw(uint16_t src, uint8_t x, uint8_t y)
{
    uint8_t page, i;
    uint16_t off;

    if (!frame_find(src, &page, &off))
        return;
    for (i = 0; i != 6; ++i, off += 256)
        tile16(page, off, x + (i & 1) * 16, y + (i >> 1) * 16, 16);
}

void same(void)
{
    uint8_t i, shows = hidden == PAGE_L2_A ? PAGE_L2_B : PAGE_L2_A;

    for (i = 0; i != 6; ++i) {
        MAP(1, shows + i);
        MAP(2, hidden + i);
        sp_dma_copy((const void *)0x2000, (void *)0x4000, 0x2000);
    }
}

void flip(void)
{
    uint8_t was = frames;

    while (was == frames)
        ;
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, hidden >> 1);
    hidden = hidden == PAGE_L2_A ? PAGE_L2_B : PAGE_L2_A;
}

void *v_flip(void)
{
    flip();
    return 0;
}

void *v_clear(void)
{
    rect(0, 0, 256, 192, 0);
    return 0;
}

/* --- the panel of a room ------------------------------------------------------- */

static uint8_t fill_at[8][8];   /* the index of each fill, for the 8 rows of a row of tiles */
static uint8_t fill_y;          /* the row that fill_at is for */
static uint8_t has_fill[16];    /* a bit for each tile of the level */
static uint8_t tiles_of = 0xFF; /* the level that has_fill is for */

static void fills_find(void)
{
    const uint8_t *p = (const uint8_t *)0x2000;
    uint8_t c, i, n;

    if (tiles_of == two * 4 + level)
        return;
    tiles_of = two * 4 + level;
    MAP(1, PAGE_PART + level);
    for (c = 0; c != 128; ++c) {
        n = 0;
        for (i = 64; i; --i, ++p)
            if (*p && *p < 8)
                n = 1;
        if (n)
            has_fill[c >> 3] |= 1 << (c & 7);
        else
            has_fill[c >> 3] &= ~(1 << (c & 7));
    }
}

/* The shades of the fills in the row of tiles at y: they go from the top to the bottom. */
static void fills_row(uint8_t y)
{
    const uint8_t *f = (const uint8_t *)(FILLS + (two * 4 + level) * 32);
    uint8_t i, j;

    if (y == fill_y)
        return;
    fill_y = y;
    MAP(1, PAGE_INKS);
    for (i = 0; i != 8; ++i, f += 4)
        if (f[0])
            for (j = 0; j != 8; ++j)
                fill_at[j][i] = f[0] + f[1] + (int8_t)((int16_t)((int8_t)(f[2] - f[1]) * (y + j)) / win_h);
}

static void tile_draw(uint8_t c, uint8_t x, uint8_t y)
{
    uint8_t *d, i, j, v;
    const uint8_t *s, *f;

    ROW(win_y + y);
    b_dst = SCREEN2(win_x + x, win_y + y);
    if (!(has_fill[c >> 3] & 1 << (c & 7))) {
        b_src = 0x2000 + ((uint16_t)c << 6);
        tile_copy();
        return;
    }
    fills_row(y);
    MAP(1, PAGE_PART + level);
    d = (uint8_t *)b_dst;
    s = (const uint8_t *)(0x2000 + ((uint16_t)c << 6));
    for (j = 0; j != 8; ++j, d += 248) {
        f = fill_at[j];
        for (i = 8; i; --i) {
            v = *s++;
            *d++ = v && v < 8 ? f[v] : v;
        }
    }
}

/* One of the sides is a wall where the room has no exit. */
static void wall(uint8_t col)
{
    uint8_t y, v = 0x7F, i, x = win_x + (col << 3);
    uint8_t *d;

    for (y = win_y; y != (uint8_t)(win_y + win_h); ++y) {
        ROW(y);
        d = (uint8_t *)SCREEN2(x, y);
        for (i = 0x80; i; i >>= 1)
            *d++ = v & 0x66 & i ? GREY + 5 : GREY + 1;
        v = v >> 1 | v << 7;
    }
}

static void rope_draw(uint8_t col)
{
    uint8_t y, v = 0xEE, i;
    uint8_t *d;

    for (y = win_y; y != (uint8_t)(win_y + win_h); ++y) {
        ROW(y);
        d = (uint8_t *)SCREEN2(win_x + (col << 3), y);
        for (i = 0x80; i; i >>= 1, ++d)
            if (i & 0x3C)
                *d = v & i ? GOLD + 5 : GOLD + 1;
        v = v >> 1 | v << 7;
    }
}

/* The caption: letters of 5 rows with a width of their own, black on white. */
#define LETTERS 0x9400
#define WIDTHS  0x94D2
static void caption_draw(void)
{
    uint16_t at = caption;
    uint8_t c = AT(at)[0], x, y, v, i;
    uint8_t *d;

    if (c & 0x80)
        return;
    rect(win_x, win_y, c << 3, 8, GREY + 7);
    rect(win_x, win_y + 8, (c << 3) + 1, 1, 0);
    rect(win_x + (c << 3), win_y, 1, 8, 0);
    x = win_x + 2;
    for (++at; !(AT(at)[0] & 0x80); ++at) {
        c = AT(at)[0] - 0x31;
        for (y = 0; y != 5; ++y) {
            v = AT(LETTERS + (uint8_t)(c * 5) + y)[0];
            ROW(win_y + 1 + y);
            d = (uint8_t *)SCREEN2(x, win_y + 1 + y);
            for (i = 0; i != 8; ++i, ++d, v <<= 1)
                if (!(v & 0x80))
                    *d = 0;
        }
        x += AT(WIDTHS + c)[0];
    }
}

/* It is dark here, or too bright: nothing shows but what lies here. */
uint8_t is_blind(void)
{
    if (!(flags & 0x80))
        return 0;
    return !((two && level == 3 ? f7 : torch) & 0x80);
}

#define BOMB_OUT 0x1C           /* the block for a bomb that is not there any more */

void *v_room(void)
{
    uint8_t block[16];
    uint16_t at = layout + 1, from;
    uint8_t x, y, b, i;

    same();
    box(win_x, win_y, win_w, win_h, is_blind() && two && level == 3 ? GREY + 7 : 0);
    if (!is_blind()) {
        fills_find();
        fill_y = 0xFF;
        for (y = 0; y != win_h; y += 32)
            for (x = 0; x != win_w; x += 32) {
                b = orig_get(at++);
                if (two && level == 2 && b == 2 && anim != 2)
                    b = BOMB_OUT;
                from = lev.blocks + ((uint16_t)b << 4);
                for (i = 0; i != 16; ++i)
                    block[i] = orig_get(from + i);
                for (i = 0; i != 16; ++i) {
                    MAP(1, PAGE_PART + level);
                    tile_draw(block[i] & 0x7F, x + ((i & 3) << 3), y + ((i & 12) << 1));
                }
            }
        if (!(flags & 1))
            wall((win_w >> 3) - 1);
        if (!(flags & 2))
            wall(0);
        if (rope)
            rope_draw(rope);
    }
    caption_draw();
    return 0;
}

void *v_open(void)
{
    uint8_t was = frames;

    while (was == frames)
        ;
    inks_level();
    inks_figures(SPR_INKS);                     /* it can be all one colour now */
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, hidden >> 1);
    hidden = hidden == PAGE_L2_A ? PAGE_L2_B : PAGE_L2_A;
    sp_spr_clip_set(win_x, win_x + win_w - 1, win_y, win_y + win_h - 1);
    return 0;
}

void *v_ghost(void)
{
    uint8_t y;

    sprites_off();
    same();
    b_src = (uint16_t)FAINT;
    b_n = win_w;
    for (y = win_y; y != (uint8_t)(win_y + win_h); ++y) {
        ROW(y);
        b_dst = SCREEN2(win_x, y);
        lut_row();
    }
    flip();
    return 0;
}

void *v_page(void)
{
    rect(0, 0, 256, 192, PAGE_SHADE);
    sprites_off();
    flip();
    inks_page();
    return 0;
}

/* --- the way to another screen -------------------------------------------------- */

/* A step covers some cells of 8 x 8, by a pattern of the original. Its right half is the
 * mirror of the left. */
#define FADES 0xE246
static uint8_t fade_step;

void *v_fade(void)
{
    uint8_t row, col, v, c, shade = hues[arg >> 3 & 7] + (arg & 0x38 ? 4 : 0);
    uint8_t shows = hidden == PAGE_L2_A ? PAGE_L2_B : PAGE_L2_A;
    uint16_t at, bits;

    sprites_off();
    if (fade_step == 6)
        fade_step = 0;
    at = FADES + fade_step * 48;
    ++fade_step;
    hidden = hidden == PAGE_L2_A ? PAGE_L2_B : PAGE_L2_A;     /* on the one that shows */
    for (row = 0; row != 24; ++row, at += 2) {
        bits = (uint16_t)orig_get(at) << 8 | orig_get(at + 1);
        for (col = 0; bits; ++col, bits <<= 1) {
            if (!(bits & 0x8000))
                continue;
            for (c = col; bits & 0x8000; ++col)     /* the cells side by side at once */
                bits <<= 1;
            v = (col - c) << 3;
            rect(c << 3, row << 3, v, 8, shade);
            rect((32 - col) << 3, row << 3, v, 8, shade);
        }
    }
    hidden = shows == PAGE_L2_A ? PAGE_L2_B : PAGE_L2_A;
    return 0;
}

void *v_negative(void)
{
    inverted = !inverted;
    inks_figures(SPR_INKS);
    return 0;
}

/* The logo of the title, at arg: 1 is its shadow. */
void *v_logo(void)
{
    const uint8_t *s = (const uint8_t *)0x2000;
    uint8_t x, y, v, x0 = arg ? 56 : 48, y0 = arg ? 24 : 16;
    uint8_t *d;

    MAP(1, PAGE_COMMON + 6);
    for (y = 0; y != 40; ++y) {
        ROW(y0 + y);
        d = (uint8_t *)SCREEN2(x0, y0 + y);
        for (x = 152; x; --x) {
            v = *s++;
            *d++ = arg && v ? GREY + 2 : v;
        }
    }
    return 0;
}

void *v_start(void)
{
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x41);     /* sprites over Layer 2, the first on top */
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, CLEAR);
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, CLEAR);
    sp_spr_clip_set(0, 255, 0, 191);
    sprites_off();
    return 0;
}
