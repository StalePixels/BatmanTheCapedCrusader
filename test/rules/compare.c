/* Runs the rules of the original and those of src/rules side by side, with the same keys,
 * and compares the state after each pass.
 *
 *   compare MEMORY PART SEED PASSES [LEVEL CELL]
 *
 * MEMORY is the unpacked part, from tools/map/orig.py. Now and then both go to another
 * room, or to the one that is given, and things lie there. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "../../src/rules/rules.h"

uint8_t tables[0x2000];
static u8 flat[65536], rhi;
static uint32_t seed;
static uint32_t rn(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }

/* --- the original's places in both parts ------------------------------------- */
enum { LOOP, SCREEN, KEYS, ANY, ANY2, STEP, RND, AGAIN, NEW, ENDS };
static const u16 code[2][ENDS] = {
    { 0xB170, 0xB22F, 0x9DFE, 0x9E50, 0xB21A, 0x9E8F, 0x9D12, 0xA66B, 0xB163 },
    { 0xB56F, 0xB638, 0x9CC2, 0x9D14, 0xB623, 0x9D55, 0x7971, 0xA8D2, 0xB569 } };
static const u16 tune_at[2] = { 0x8E2D, 0x8E2B };

typedef struct { const char *name; void *mine; int size; u16 at[2]; } var_t;
static u8 bytes[64];
static const var_t vars[] = {
#define V(v, a, b) { #v, &v, sizeof v, { a, b } }
    V(rnd, 0x8E28, 0x8E03), V(keys, 0x8E2B, 0x8E29), V(keys_was, 0x8E2C, 0x8E2A),
    V(win_x, 0x8E37, 0x8E33), V(win_y, 0x8E38, 0x8E34), V(win_w, 0x8E39, 0x8E35), V(win_h, 0x8E3A, 0x8E36),
    V(throw_dx, 0x8E3D, 0x8E39), V(st, 0x8E3F, 0x8E3B), V(way, 0x8E40, 0x8E3C), V(jump_n, 0x8E41, 0x8E3D),
    V(rope, 0x8E42, 0x8E3E), V(pole, 0x8E43, 0x8E3F), V(stair_up, 0x8E44, 0x8E40), V(stair_right, 0x8E45, 0x8E41),
    V(anim, 0, 0x8E44), V(dark_wind, 0, 0x8E45), V(quiet, 0x8E48, 0x8E47), V(small_wait, 0x8E49, 0x8E48),
    V(turned, 0x8E4A, 0x8FFA), V(picked, 0x8E4B, 0x8E4A), V(lying, 0x8E4C, 0x8E49), V(level, 0x8E4D, 0x8E4B),
    V(cell, 0x8E4E, 0x8E4C), V(foes_left, 0x8E4F, 0x8E4F), V(foe_wait, 0x8FF8, 0x8E46),
    V(step_left, 0x91E2, 0x8E4D), V(step_right, 0x91E3, 0x8E4E), V(was_y, 0x91E4, 0x8FF8), V(was_pose, 0x91E5, 0x8FF9),
    V(mono, 0x91E6, 0x8FFB), V(hits_left, 0, 0x8FFC),
    V(stun, 0x9000, 0x9000), V(rope_on, 0x9001, 0x9001), V(negative, 0x9002, 0x9002), V(torch, 0x9003, 0x9003),
    V(eaten, 0x9004, 0x9004), V(f5, 0x9005, 0x9005), V(f6, 0x9006, 0x9006), V(f7, 0x9007, 0x9007),
    V(percent, 0x9008, 0x9008), V(snd, 0x9009, 0x9009), V(count, 0x900A, 0x900A), V(pass_n, 0x900B, 0x900B),
    V(was_st, 0x900C, 0x900C), V(face, 0x900D, 0x900D), V(ground, 0x900E, 0x900E), V(flags, 0x900F, 0x900F),
    V(delay, 0x9010, 0x9010), V(script, 0x9012, 0x8E90), V(man_x, 0x9015, 0x9013), V(man_y, 0x9016, 0x9014),
    V(man_pose, 0x9017, 0x9015), V(door_a, 0x94FC, 0x92FD), V(door_b, 0x94FD, 0x92FC), V(foe, 0x901A, 0x9018),
    V(bat_n, 0x9026, 0x9024), V(bat_x, 0x9027, 0x9025), V(bat_y, 0x9028, 0x9026), V(ptr_x, 0x902B, 0x9029), V(ptr_y, 0x902C, 0x902A),
    V(thing, 0x902E, 0x902C), V(shot, 0x903A, 0x9038), V(small, 0x91BE, 0x91CE), V(energy, 0x9216, 0x9204),
    V(pocket, 0x9138, 0x9138), V(gravity, 0xB492, 0x9FA4),
};

/* Tables that the game changes: [from, to). */
static const u16 areas[2][8][2] = {
    { { 0x90DE, 0x90F6 }, { 0x922A, 0x928A }, { 0x93F2, 0x93F5 }, { 0x96BE, 0x9B70 }, { 0, 0 } },
    { { 0x90DC, 0x90F4 }, { 0x921C, 0x927C }, { 0x8FFD, 0x9000 }, { 0x967F, 0x9B00 }, { 0, 0 } } };

/* --- what happens in a pass, from the original to ours ------------------------ */
typedef struct { u8 kind, a, r[3]; } event_t;
static event_t *queue; static unsigned put_at, got_at;
#define MAX 4000000
static void put_event(u8 kind, u8 a)
{
    u16 at = two ? 0x8E03 : 0x8E28;
    event_t *e = queue + put_at++;
    if (put_at >= MAX) { printf("too many events\n"); exit(2); }
    e->kind = kind; e->a = a; memcpy(e->r, &M[at], 3);
}
static int strays;
static event_t *get_event(u8 kind)
{
    static event_t none;
    if (got_at == put_at || queue[got_at].kind != kind) {
        printf("ours asks for %s, the original has %s (%u of %u)\n", kind == KEYS ? "keys" : kind == ANY ? "any key" : "a frame",
            got_at == put_at ? "nothing more" : queue[got_at].kind == KEYS ? "keys" : queue[got_at].kind == ANY ? "any key" : "a frame", got_at, put_at);
        if (++strays > 3) exit(1);
        none.a = 0;
        return &none;
    }
    return queue + got_at++;
}
uint8_t keys_get(void) { return get_event(KEYS)->a; }
uint8_t any_key(void) { return get_event(ANY)->a; }
static u8 yes;
uint8_t yes_key(void) { return yes; }
void sound_step(void) { event_t *e = get_event(STEP); snd = e->a; memcpy(rnd, e->r, 3); }
void frame_wait(uint8_t n) { (void)n; }
uint8_t orig_get(uint16_t a) { return a >= 0x8000 && a < 0xA000 ? tables[a - 0x8000] : flat[a]; }
void orig_put(uint16_t a, uint8_t v) { if (a >= 0x8000 && a < 0xA000) tables[a - 0x8000] = v; else flat[a] = v; }
void view_waits(void) {} void view_sound(uint8_t n) {} void view_tone(uint8_t n) {} void view_fade(uint8_t n) {} void view_ghost(void) {}
void view_page(void) {} void view_room(void) {} void view_open(void) {} void view_status(void) {} void view_status_pass(void) {}
void view_got(uint8_t n) {} void view_say(uint8_t n) {} void view_score(void) {} void view_robin(void) {} void view_negative(void) {} void view_colour(void) {}

/* --- the keys ------------------------------------------------------------------ */
static u8 held, any_down; static int on_screen, aim_x, aim_y, aims;
static long hold;
static int calm;        /* waits for a key go both ways */
/* A thing, and the room where it does something. */
static const struct { u8 part, id, l, c, x; } special[] = {
    { 0, 0, 1, 0x23, 0x40 }, { 0, 1, 3, 0x25, 0x40 }, { 0, 2, 3, 5, 0x40 }, { 0, 4, 3, 0x29, 0x60 }, { 0, 4, 3, 9, 0x60 },
    { 0, 5, 2, 0x15, 0x40 }, { 0, 6, 0, 0x0B, 0x40 }, { 0, 14, 0, 0x11, 0x40 }, { 0, 7, 2, 0x27, 0x40 }, { 0, 8, 1, 0x0C, 0x40 },
    { 0, 9, 2, 0xFF, 0x40 }, { 0, 3, 3, 0xFF, 0x40 }, { 0, 3, 2, 0xFF, 0x40 }, { 0, 16, 3, 0xFF, 0x40 }, { 0, 17, 1, 0xFF, 0x40 }, { 0, 15, 3, 0xFF, 0x40 }, { 0, 10, 2, 0xFF, 0x40 },
    { 0, 11, 1, 0xFF, 0x40 }, { 1, 4, 2, 0x1B, 0x40 }, { 1, 4, 2, 0x0C, 0x40 }, { 1, 11, 1, 0xFF, 0x40 },
    { 1, 0, 3, 0x0C, 0x40 }, { 1, 0, 3, 4, 0x40 }, { 1, 1, 1, 1, 0x40 }, { 1, 2, 3, 0xFF, 0x40 }, { 1, 3, 2, 0xFF, 0x40 }, { 1, 4, 2, 0xFF, 0x40 },
    { 1, 5, 2, 0xFF, 0x40 }, { 1, 6, 0, 3, 0x40 }, { 1, 7, 1, 0xFF, 0x40 }, { 1, 13, 3, 0xFF, 0x40 }, { 1, 14, 1, 0xFF, 0x40 },
    { 1, 15, 1, 0xFF, 0x40 }, { 1, 16, 3, 0xFF, 0x40 }, { 1, 17, 2, 0xFF, 0x40 }, { 1, 10, 1, 0xFF, 0x40 },
};
static int plan;
static u8 aim_at(int n)
{
    int x = M[two ? 0x9029 : 0x902B], y = M[two ? 0x902A : 0x902C], ax = M[0x9100 + 2 * n], ay = M[0x9101 + 2 * n];
    return (x < ax - 3 ? 1 : x > ax + 3 ? 2 : 0) | (y < ay - 3 ? 4 : y > ay + 3 ? 8 : 0);
}
static u8 choose(void)
{
    if (plan) {
        if (!on_screen) { if (plan > 1 || rn() % 200 == 0) { plan = 0; return 0; } return M[0x900D] == 4 && rn() % 3 ? 20 : 4; }
        if (plan == 1) { u8 k = aim_at(7); if (k) return held = k; if (held == 16) { held = 0; plan = 2; return 0; } return held = 16; }
        if (plan == 2) { u8 k = aim_at(4); if (k) return held = k; if (held == 16) { held = 0; plan = 0; return 0; } return held = 16; }
    }
    if (calm) { --calm; return 0; }
    if (on_screen) {
        int x = M[two ? 0x9029 : 0x902B], y = M[two ? 0x902A : 0x902C]; u8 k = 0;
        if (!aims) {
            int n = rn() % 100;
            n = n < 40 ? 7 + rn() % 10 : n < 70 ? 4 : n < 78 ? 3 : n < 88 ? 0 : n < 92 ? 2 + (rn() % 6 == 0 ? 0 : 1) : 1 + rn() % 6;
            if (n == 2 && rn() % 4) n = 0;
            aim_x = M[0x9100 + 2 * n]; aim_y = M[0x9101 + 2 * n]; aims = 60;
        }
        --aims;
        if (x < aim_x - 3) k |= 1; else if (x > aim_x + 3) k |= 2;
        if (y < aim_y - 3) k |= 4; else if (y > aim_y + 3) k |= 8;
        if (!k) { if (held & 16) { held = 0; aims = 0; return 0; } return held = 16; }
        return held = k;
    }
    if (hold-- <= 0) {
        static const u8 likely[] = { 1, 1, 1, 2, 2, 2, 4, 8, 9, 10, 25, 26, 17, 18, 21, 22, 5, 6, 20, 0, 24, 8, 8, 4, 4 };
        held = rn() % 5 ? likely[rn() % sizeof likely] : rn() & 31;
        hold = rn() % 24 + 1;
    }
    return held;
}
static u8 read_r(void) { return rhi; }
static u8 port_in(u16 p) { return 0xFF; }

static void copy_state(int to_original) { }

/* The original up to the top of its loop. */
static u16 from[64], to[64]; static int jumps;
static int original(void)
{
    unsigned long long stop = ticks + 4000000000ull;
    const u16 *c = code[two];
    int first = 1; long screens = 0;
    for (;;) {
        u16 pc = Z.pc, last;
        if (pc == c[LOOP] && !first) return 0;
        if (pc == c[NEW]) return 1;
        first = 0;
        if (pc == c[SCREEN]) { on_screen = 1; if (++screens > 20000) { printf("lost on the screen\n"); exit(2); } }
        else if (pc == c[AGAIN]) on_screen = 0;
        if (pc == c[KEYS]) {
            /* the whole routine, with our keys */
            u16 k = two ? 0x8E29 : 0x8E2B; u8 v = choose();
            ++M[0x900B]; M[k + 1] = M[k]; M[k] = v;
            Z.r[7] = v; put_event(KEYS, v); Z.pc = pop(); continue;
        }
        if (pc == c[ANY]) { u8 v = rn() % 3 == 0; put_event(ANY, v); Z.r[7] = 0; Z.pc += v ? -8 : 7; continue; }
        if (pc == c[ANY2]) { u8 v = rn() % 3 == 0; put_event(ANY, v); if (!v) continue; yes = rn() % 4 == 0; Z.pc = yes ? c[NEW] : two ? 0xB634 : 0xB22B; if (yes) return 1; continue; }
        if (pc == (two ? 0x9D70 : 0x9EAA)) { Z.pc = pop(); continue; }   /* a tone that a thing plays */
        if (pc == c[STEP]) {
            u16 t = tune_at[two]; 
            if (M[0x9009]) {
                u16 a = rd16(t); u8 v = M[a];
                if (v == 0xFF) M[0x9009] = 0;
                else { wr16(t, a + 1); if (v & 1) { int n = rn() % 20; u16 q = two ? 0x8E03 : 0x8E28;
                    while (n--) { u8 b = (M[q] >> 3 ^ M[q + 1]) & 1, d = M[q + 2] >> 7; M[q + 2] = M[q + 2] << 1 | b; b = M[q + 1] >> 7; M[q + 1] = M[q + 1] << 1 | d; M[q] = M[q] << 1 | b; } } }
            }
            put_event(STEP, M[0x9009]); Z.pc = pop(); continue;
        }
        if (M[pc] == 0xED && M[(u16)(pc + 1)] == 0x4F) { rhi = Z.r[7]; Z.pc += 2; continue; }
        last = pc;
        step();
        if (Z.halted) Z.halted = 0;
        if (Z.pc < last || Z.pc > last + 4) { ++jumps; from[jumps & 63] = last; to[jumps & 63] = Z.pc; }
        if (Z.pc < 0x4000 || ticks > stop) { int q; printf("the original is lost at %04x after", Z.pc); for (q = 1; q < 65; ++q) printf(" %04x>%04x", from[jumps + q & 63], to[jumps + q & 63]); printf("\n"); exit(3); }
    }
}

static int diff(long pass)
{
    int i, k, bad = 0; const u16 (*a)[2];
    for (i = 0; i < (int)(sizeof vars / sizeof *vars); ++i) {
        const var_t *v = vars + i; u16 at = v->at[two];
        if (!at) continue;
        for (k = 0; k < v->size; ++k) {
            if ((v->mine == &foe) && foe[k / 6].kind == 0xFF && (k % 6)) continue;
            if (((u8 *)v->mine)[k] != M[at + k]) { printf("  %s[%d] is %02x, the original has %02x\n", v->name, k, ((u8 *)v->mine)[k], M[at + k]); bad = 1; }
        }
    }
    for (a = areas[two]; (*a)[0]; ++a) for (k = (*a)[0]; k < (*a)[1]; ++k) if (tables[k - 0x8000] != M[k]) {
        printf("  table %04x is %02x, the original has %02x\n", k, tables[k - 0x8000], M[k]); bad = 1; }
    if (!two && !!anim_low != !!M[0x8E46]) { printf("  anim_low %02x, the original has %02x\n", anim_low, M[0x8E46]); bad = 1; }
    if (got_at != put_at) { printf("  %u events not used: next %d\n", put_at - got_at, queue[got_at].kind); bad = 1; }
    if (bad) printf("^ pass %ld, level %d cell %02x, st %d keys %02x pose %02x\n", pass, level, cell, st, keys, man_pose);
    return bad;
}

int main(int c, char **v)
{
    FILE *f = fopen(v[1], "rb");
    long n, passes = atol(v[4]); int fixed_l = -1, fixed_c = 0, bad = 0;
    static long visits[4][256]; int rooms = 0, games = 0, i, was_l, was_c; unsigned poses = 0;
    if (c > 6) { fixed_l = atoi(v[5]); fixed_c = strtol(v[6], 0, 16); }
    queue = malloc(MAX * sizeof *queue);
    fread(M, 1, 65536, f); fclose(f);
    memcpy(flat, M, 65536); memcpy(tables, M + 0x8000, 0x2000);
    seed = atol(v[3]) * 7919 + 1;
    two = atoi(v[2]) - 1;
    rules_part();
    if (memcmp(rnd, M + (two ? 0x8E03 : 0x8E28), 3) || !(rnd[0] | rnd[1] | rnd[2])) { printf("the random numbers do not start as in the original\n"); return 1; }
    turn_add = 0;
    /* the original's start-up copies and tables */
    memcpy(M + 0xFF08, M + 0xE600, 0xA0);
    Z.pc = code[two][NEW]; Z.sp = 0xFFF2;
    for (n = 0; n < passes; ++n) {
        int again;
        if (Z.pc == code[two][NEW]) {
            ++games; put_at = got_at = 0; on_screen = 0;
            step(); again = original();
            rules_start();
            if (diff(n)) { if (++bad > 3) return 1; }
            continue;
        }
        if (rn() % 60 == 0) {                   /* another room, with things in it */
            u8 L, C, m; uint16_t rec; int k, sp = -1;
            if (fixed_l < 0 && rn() % 2) do sp = rn() % (sizeof special / sizeof *special); while (special[sp].part != two);
            do { L = rn() & 3; C = rn() % 88; if (fixed_l >= 0) { L = fixed_l; C = fixed_c; } if (sp >= 0) { L = special[sp].l; if (special[sp].c != 0xFF) C = special[sp].c; }
                rec = 0x9100 | tables[0x1300 + L]; rec += 2 + 2 * P.handlers; m = tables[(WORD(rec + 6) - 0x8000) + C];
            } while (m & 0xC0 || C >= (two ? (int[]){26,56,56,88} : (int[]){24,56,80,64})[L]);
            put_at = got_at = 0; on_screen = 0;
            for (k = 0; k < 4; ++k) { int id = rn() % 24; u16 q = P.places + 4 * id; if (rn() & 1) { M[q] = L; M[q + 1] = C; M[q + 2] = (rn() % 16) * 8; M[q + 3] = 0x58; memcpy(AT(q), &M[q], 4); } }
            if (two && rn() % 4 == 0) { for (k = 0; k < 10; ++k) M[0x967F + k] = *AT(0x967F + k) |= 0x80; M[0x8FFC] = hits_left = 2; }
            if (rn() % 3 == 0) for (k = 0; k < 4; ++k) M[(two ? 0x9204 : 0x9216) + k] = energy[k] = 0x40;
            M[two ? 0x8E4B : 0x8E4D] = level = L; M[two ? 0x8E4C : 0x8E4E] = cell = C;
            M[two ? 0x9013 : 0x9015] = man_x = (rn() % 16) * 8; M[two ? 0x8E3B : 0x8E3F] = st = 0;
            plan = 0;
            if (sp >= 0) { int id = special[sp].id; plan = 1; M[0x9138] = pocket[0] = 0; M[0x9138] = pocket[0] = 0xDEF2 + 18 * id; M[0x9139] = pocket[0] >> 8; M[0x915D] = pocket_id[10] = id; M[two ? 0x9013 : 0x9015] = man_x = special[sp].x; }
            push(code[two][LOOP]); Z.pc = code[two][AGAIN]; Z.sp = 0xFFF0; wr16(0xFFF0, code[two][LOOP]);
            original(); room_again();
            M[two ? 0x9014 : 0x9016] = man_y = ground - 0x30;
            M[two ? 0x9015 : 0x9017] = man_pose = 0x0A; M[0x900D] = face = 2 * (rn() & 3);
            if (diff(n)) { if (++bad > 3) return 1; }
        }
        put_at = got_at = 0; was_l = level; was_c = cell;
        again = original();
        rules_pass_a(); rules_pass_b();
        if (again != !!over) { printf("over is %d, the original has %d, pass %ld\n", over, again, n); return 1; }
        if (over) continue;
        if (diff(n)) { if (++bad > 3) return 1; }
        ++visits[level][cell]; poses |= 1u << st;
    }
    for (i = 0; i < 1024; ++i) if (visits[i >> 8][i & 255]) ++rooms;
    printf("%ld passes, %d games, %d cells, states %03x: %s\n", passes, games, rooms, poses, bad ? "DIFFERENT" : "the same");
    return bad != 0;
}
