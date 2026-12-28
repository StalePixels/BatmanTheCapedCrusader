/* The start of a part: its bytes from the player's disk, unpacked, and the finished
 * pictures, which are those bytes with the masks of data/art.bin over them. Then the menus. */
#include <string.h>
#include <z80.h>

#include "dma/dma.h"
#include "../game.h"
#include "../view/arts.h"

#define ART_SIZE  196608L       /* data/art.bin */
#define ART_INKS  23            /* its last page */

/* --- from the disk ------------------------------------------------------------------
 *
 * The disk has two programs of 48K and a screen that asks for one of them. A program is
 * in pieces, because each track has a header. */
typedef struct {
    uint32_t pos;
    uint16_t len;
} piece_t;

static const piece_t pieces[2][10] = {
    { { 57856, 1024 }, { 59136, 5120 }, { 64512, 5120 }, { 69888, 5120 }, { 75264, 5120 },
      { 80640, 5120 }, { 86016, 5120 }, { 91392, 1024 }, { 108544, 4096 }, { 112896, 3072 } },
    { { 23552, 3072 }, { 26880, 5120 }, { 32256, 5120 }, { 37632, 5120 }, { 43008, 5120 },
      { 48384, 5120 }, { 53760, 4096 }, { 100864, 1024 }, { 102144, 5120 }, { 107520, 1024 } } };
static const piece_t menu_pieces[2] = { { 16128, 5120 }, { 21504, 1792 } };

/* The disk's loader puts a program here, and it starts with a routine that unpacks it. */
#define PACKED      0x610A
#define PACKED_SIZE 0x6112      /* the length of what follows PACKED_AT */
#define PACKED_AT   0x6153
/* After that the program goes down in memory. */
#define DOWN_FROM   0x6180
#define DOWN_TO     0x5B00
#define DOWN_SIZE   0x9E80

static void read(uint32_t pos, uint16_t len, uint8_t page, uint16_t off)
{
    request.file = 0;
    request.pos = pos;
    request.len = len;
    request.page = page;
    request.off = off;
    sp_far8_ptr(orig_read, &request, SPO_PAGE_DISK);
}

static uint8_t page_2, page_3;

static uint8_t *from(uint16_t a)
{
    uint8_t p = PAGE_OF(a);

    if (p != page_2) {
        page_2 = p;
        ZXN_NEXTREGA(REG_MMU2, p);
    }
    return (uint8_t *)(0x4000 | OFFSET(a));
}

static uint8_t *to(uint16_t a)
{
    uint8_t p = PAGE_OF(a);

    if (p != page_3) {
        page_3 = p;
        ZXN_NEXTREGA(REG_MMU3, p);
    }
    return (uint8_t *)(0x6000 | OFFSET(a));
}

/* The packed bytes end with the last address, and two marks. Then, from the top of memory
 * down: both marks, a value and a count stand for a run, and any other byte for itself. */
static void unpack(void)
{
    uint16_t left = *from(PACKED_SIZE) | (uint16_t)*from(PACKED_SIZE + 1) << 8;
    uint16_t s = PACKED_AT + left, d;
    uint8_t mark, second, v, n;

    d = (uint16_t)*from(s) << 8 | *from(s - 1);
    second = *from(s - 2);
    mark = *from(s - 3);
    s -= 4;
    left -= 4;
    while (left) {
        v = *from(s);
        if (v == mark && *from(s - 1) == second) {
            v = *from(s - 2);
            n = *from(s - 3);
            s -= 4;
            left -= 4;
            do {
                *to(d) = v;
                --d;
            } while (--n);
            continue;
        }
        *to(d) = v;
        --s;
        --d;
        --left;
    }
}

static void go_down(void)
{
    uint16_t s = DOWN_FROM, d = DOWN_TO, left = DOWN_SIZE, n, room;
    const uint8_t *a;
    uint8_t *b;

    while (left) {
        a = from(s);
        b = to(d);
        n = 0x2000 - OFFSET(s);
        room = 0x2000 - OFFSET(d);
        if (room < n)
            n = room;
        if (left < n)
            n = left;
        sp_dma_copy(a, b, n);
        s += n;
        d += n;
        left -= n;
    }
}

/* --- the pictures -------------------------------------------------------------------- */

/* Reads pages of data/art.bin, one after the other. It is at the end of the program. */
static void art_read(uint8_t first, uint8_t count, uint8_t page)
{
    rom_in();
    sp_nex_data_seek((uint32_t)((int32_t)((uint32_t)first << 13) - ART_SIZE));
    for (; count; --count, ++page) {
        ZXN_NEXTREGA(REG_MMU3, page);
        sp_nex_data_read((void *)0x6000, 0x2000);
    }
}

/* for (n = 8; n; --n, ++to, bits <<= 1) if (bits & 0x80) *to ^= with; */
static void bits_over(uint8_t *to, uint8_t bits, uint8_t with) __naked __z88dk_callee
{
    (void)to;
    (void)bits;
    (void)with;
__asm
    pop bc
    pop hl                      ; to
    pop de                      ; e = bits, d = with
    push bc
    ld b,8
bits_dot:
    sla e
    jr nc,bits_not
    ld a,(hl)
    xor d
    ld (hl),a
bits_not:
    inc hl
    djnz bits_dot
    ret
__endasm;
}

static void art_make(const art_t *a, uint8_t first)
{
    uint16_t s, n;
    uint8_t x, y, v, m, at, step;
    uint8_t *d, *row;

    for (; a->page != ART_END; ++a) {
        s = a->src;
        ZXN_NEXTREGA(REG_MMU3, first + a->page);
        page_3 = first + a->page;
        d = (uint8_t *)(0x6000 + a->off);
        if (a->kind == ART_LINEAR) {
            for (n = (uint16_t)a->rows << 8 | a->wide; n; --n, ++s, d += 8)
                bits_over(d, *from(s), 0xFF);
            continue;
        }
        step = a->kind == ART_MASKED ? 2 : 1;
        for (y = 0; y != a->rows; ++y) {
            row = d + (uint16_t)((y >> 4) * a->across) * 256 + ((y & 15) << 4);
            if (a->kind == ART_FRAME) {
                if (y == 8)
                    break;
                for (x = 0; x != 4; ++x) {      /* 3 bytes for 4, and every second row back */
                    static const uint8_t of[8] = { 0, 1, 1, 2, 5, 4, 4, 3 };

                    v = *from(s + (y >> 1) * 6 + of[x + (y & 1) * 4]);
                    bits_over(row + (uint16_t)(x >> 1) * 256 + (x & 1) * 8, v, 0xFF);
                }
                continue;
            }
            for (x = 0; x != a->wide; ++x) {
                at = a->kind != ART_PLAIN && y & 1 ? a->wide - 1 - x : x;
                if (step == 2) {
                    m = *from(s++);
                    v = *from(s++);
                    bits_over(row + (uint16_t)(at >> 1) * 256 + (at & 1) * 8, m & ~v, 0x55);
                } else {
                    v = *from(s++);
                }
                bits_over(row + (uint16_t)(at >> 1) * 256 + (at & 1) * 8, v, 0xFF);
            }
        }
    }
}

/* The part in `two`. */
void *load_part(void)
{
    uint8_t i;
    uint16_t a = PACKED;
    const piece_t *p = pieces[two];

    rom_in();
    for (i = 0; i != 10; ++i, ++p) {
        read(p->pos, p->len, PAGE_OF(a), OFFSET(a));
        a += p->len;
    }
    page_2 = page_3 = 0;
    unpack();
    go_down();
    art_read(0, ART_COMMON, PAGE_COMMON);
    art_read(ART_COMMON + (two ? ART_PART : 0), ART_PART, PAGE_PART);
    page_2 = 0;
    art_make(arts_common, PAGE_COMMON);
    art_make(two ? arts_part2 : arts_part1, PAGE_PART);
    rom_in();
    tables_in();
    return 0;
}

void *load_start(void)
{
    rom_in();
    ZXN_NEXTREG(REG_MMU3, PAGE_FONT);
    memcpy((void *)0x6000, (const void *)0x3D00, 768);
    art_read(ART_INKS, 1, PAGE_INKS);
    rom_in();
    return 0;
}

/* --- the menus ------------------------------------------------------------------------ */

extern uint8_t key_map[12], stick;

/* Bits 0 to 4: the keys 1 to 5. */
static uint8_t numbers(void)
{
    return ~z80_inp(0xF7FE) & 31;
}

/* The disk's own screen: 1 or 2. Then the loading screen again, as the original has it. */
void *disk_menu(void)
{
    uint8_t v;

    for (v = 100; v && !any_key(); --v)         /* the loading screen */
        frame_wait(1);
    read(menu_pieces[0].pos, 5120, 11, 0);
    read(menu_pieces[1].pos, 1792, 11, 5120);
    two = 0;
    VIEW(v_menu);
    do {
        v = numbers() & 3;
    } while (v != 1 && v != 2);
    two = v == 2;
    VIEW(v_menu_off);
    frame_wait(60);
    return 0;
}

/* The keys that the original has for each choice, in its order. */
#define KEYS_OWN     0x8098     /* up, down, left, right, fire, and one more */
#define KEYS_CURSOR  0x80A4
#define KEYS_SINCLAIR 0x80AE

static void keys_set(uint8_t n)
{
    static const uint8_t order[5] = { 1, 2, 3, 4, 0 };      /* of the own ones in key_map */
    uint8_t i;

    stick = n == 2;
    key_map[0] = AT(KEYS_OWN + 10)[0];
    key_map[1] = AT(KEYS_OWN + 11)[0];
    if (n == 3 || n == 4) {
        memcpy(key_map + 2, AT(n == 3 ? KEYS_SINCLAIR : KEYS_CURSOR), 10);
        return;
    }
    for (i = 0; i != 5; ++i) {
        key_map[2 + order[i] * 2] = AT(KEYS_OWN + i * 2)[0];
        key_map[3 + order[i] * 2] = AT(KEYS_OWN + 1 + i * 2)[0];
    }
}

static void say_now(uint16_t at)
{
    arg16 = at;
    VIEW(v_say_at);
}

static void menu_draw(void)
{
    static const uint16_t menus[2] = { 0x8163, 0x8165 };

    VIEW(v_clear);
    arg = 1;
    VIEW(v_logo);
    arg = 0;
    VIEW(v_logo);
    say_now(menus[two]);
    VIEW(v_line);
    VIEW(v_flip);
}

/* The keys of the player, one after the other. No key counts twice. */
#define KEY_NAMES 0x8070        /* 5 for each half row, from SPACE's on */
static void keys_new(void)
{
    static const uint16_t texts[2] = { 0x826E, 0x8276 };
    uint8_t i, j, row, bit, high, v, used;

    VIEW(v_same);
    VIEW(v_keys);
    say_now(texts[two]);
    arg = '?';
    VIEW(v_flip);
    VIEW(v_same);
    for (arg16 = 0; arg16 != 5; ++arg16)
        VIEW(v_key);
    for (i = 0; i != 5; ++i) {
        while (any_key())
            ;
        for (;;) {
            high = 0x7F;
            for (row = 0; row != 8; ++row, high = high >> 1 | 0x80) {
                v = ~z80_inp((uint16_t)high << 8 | 0xFE) & 31;
                if (v)
                    break;
            }
            if (row == 8)
                continue;
            for (bit = 0; !(v & 1); v >>= 1)
                ++bit;
            used = 0;
            for (j = 0; j != i; ++j)
                if (AT(KEYS_OWN + j * 2)[0] == high && AT(KEYS_OWN + 1 + j * 2)[0] == (uint8_t)~(1 << bit))
                    used = 1;
            if (!used)
                break;
        }
        AT(KEYS_OWN + i * 2)[0] = high;
        AT(KEYS_OWN + 1 + i * 2)[0] = ~(1 << bit);
        arg = AT(KEY_NAMES + row * 5 + bit)[0];
        arg16 = i;
        VIEW(v_key);
    }
    while (any_key())
        ;
    frame_wait(50);
}

void *title(void)
{
    uint8_t v, n;

    VIEW(v_clear);
    say_now(0x8119);                            /* the name of the mix */
    VIEW(v_flip);
    VIEW(v_inks_title);
    for (n = 250; n && !any_key(); --n)
        frame_wait(1);
    while (any_key())
        ;
    menu_draw();
    tune_start();
    for (;;) {
        n = frames;
        while (n == frames)
            ;
        tune_beat();
        v = numbers();
        if (v == 16) {
            silence();
            keys_new();
            menu_draw();
            tune_start();
        } else if (v == 1 || v == 2 || v == 4 || v == 8) {
            break;
        }
    }
    silence();
    keys_set(v == 8 ? 4 : v == 4 ? 3 : v);
    while (any_key())
        ;
    return 0;
}
