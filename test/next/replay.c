/* Repeats each pass that record.lua has recorded on the Next with the same rules compiled
 * for this computer, and compares the state after it.
 *   replay names                 the names and sizes of the state, for record.lua
 *   replay MEMORY PART LOG       MEMORY as for test/rules/compare.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/rules/rules.h"

uint8_t tables[0x2000];
static uint8_t flat[65536];
uint16_t sound_at;
static uint8_t the_keys, elsewhere;

#define N(v) { #v, &v, sizeof v },
static struct { const char *name; void *at; int size; } state[] = {
#include "names.h"
};
#define COUNT (int)(sizeof state / sizeof *state)

uint8_t keys_get(void) { return the_keys; }
uint8_t any_key(void) { return 0; }
uint8_t yes_key(void) { return 0; }
uint8_t orig_get(uint16_t a) { return a >= 0x8000 && a < 0xA000 ? tables[a - 0x8000] : flat[a]; }
void orig_put(uint16_t a, uint8_t v) { flat[a] = v; }
void view_waits(void) { elsewhere = 1; }
void view_sound(uint8_t n) { sound_at = WORD((two ? 0x965A : 0x91C4) + n * 2); }
void sound_step(void)           /* as src/main.c has it */
{
    uint8_t c, n;
    if (!snd) return;
    c = orig_get(sound_at++);
    if (c == 0xFF) { snd = 0; return; }
    if (c & 1) for (n = 35000U / (3500 + 27 * c); n; --n) rnd_step();
}
void frame_wait(uint8_t n) {} void view_tone(uint8_t n) {} void view_fade(uint8_t n) {} void view_ghost(void) { elsewhere = 1; }
void view_page(void) {} void view_room(void) {} void view_open(void) {} void view_status_pass(void) {} void view_say(uint8_t n) {}
void view_status(void) {} void view_got(uint8_t n) {} void view_score(void) {} void view_robin(void) {} void view_negative(void) {} void view_colour(void) {}

static int byte_of(const char **p) { int v; if (sscanf(*p, "%2x", &v) != 1) return -1; *p += 2; return v; }

int main(int c, char **v)
{
    static char line[60000]; static uint8_t was[4096], was_t[0xD80], now[4096], now_t[0xD80];
    FILE *f; int i, k, n, size = 0, last = -10, done = 0, away = 0, bad = 0;
    if (c < 4) { for (i = 0; i < COUNT; ++i) printf("%s %d\n", state[i].name, state[i].size); return 0; }
    f = fopen(v[1], "rb"); fread(flat, 1, 65536, f); fclose(f);
    memcpy(tables, flat + 0x8000, 0x2000); two = atoi(v[2]) - 1; rules_part();
    for (i = 0; i < COUNT; ++i) size += state[i].size;
    f = fopen(v[3], "r");
    while (fgets(line, sizeof line, f)) {
        const char *p; int go;
        if (sscanf(line, "log pass %d %d", &n, &go) != 2) continue;
        p = strchr(strchr(strchr(line + 9, ' ') + 1, ' ') + 1, 0); p = line + 9; for (k = 0; k < 2; ++k) p = strchr(p, ' ') + 1;
        for (i = 0; i < size; ++i) now[i] = byte_of(&p);
        ++p; for (i = 0; i < 0xD80; ++i) now_t[i] = byte_of(&p);
        if (n == last + 1 && !(last % 40 == 0)) {
            uint8_t *q = was; const char *name = 0; int b = 0;
            for (i = 0; i < COUNT; ++i) { memcpy(state[i].at, q, state[i].size); q += state[i].size; }
            memcpy(tables + 0xE00, was_t, 0xD80); elsewhere = over = 0;
            for (i = 0, q = now; i < COUNT; ++i) {
                if (!strcmp(state[i].name, "keys")) the_keys = *q;
                /* a pass with another room or screen reads the keys more than once */
                if (!strcmp(state[i].name, "pass_n") && (uint8_t)(*q - pass_n) != 1) elsewhere = 1;
                q += state[i].size;
            }
            if (!elsewhere) { rules_pass_a(); rules_pass_b(); }
            if (elsewhere) ++away;
            else {
                ++done;
                for (i = 0, q = now; i < COUNT; ++i) for (k = 0; k < state[i].size; ++k, ++q) if (((uint8_t *)state[i].at)[k] != *q) {
                    if (++b < 6) printf("  %s[%d] is %02x on the Next, and %02x here\n", state[i].name, k, *q, ((uint8_t *)state[i].at)[k]); }
                for (k = 0; k < 0xD80; ++k) if (tables[0xE00 + k] != now_t[k] && ++b < 6) printf("  table %04x is %02x on the Next, and %02x here\n", 0x8E00 + k, now_t[k], tables[0xE00 + k]);
                if (b) { printf("^ pass %d, st %d keys %02x\n", n, st, the_keys); if (++bad > 4) break; }
            }
        }
        memcpy(was, now, size); memcpy(was_t, now_t, 0xD80); last = n;
    }
    printf("%d passes repeated, %d with another room or screen left out: %s\n", done, away, bad ? "DIFFERENT" : done ? "the same" : "NOTHING");
    return bad || !done;
}
