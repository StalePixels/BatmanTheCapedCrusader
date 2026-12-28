/* The pages of the program, and what main memory and the banks call of each other. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>
#include "spooge.h"
#include "mem/mem.h"
#include "rules/rules.h"

/* 16K banks of code */
#define BANK_LOAD  12           /* pages 24, 25 */
#define BANK_RULES 22           /* 44, 45 */
#define BANK_VIEW  23           /* 46, 47 */

/* 8K pages of data */
#define PAGE_L2_A   SPO_PAGE_L2 /* 18 to 23 */
#define PAGE_L2_B   32          /* to 37 */
#define PAGE_MEM    48          /* the part's memory from 0x4000 on, to 53 */
#define PAGE_TABLES (PAGE_MEM + 2)      /* 0x8000 to 0x9FFF of it, in MMU0 for the rules */
#define PAGE_COMMON 54          /* finished pictures of both parts, to 60 */
#define PAGE_PART   61          /* and of the part that is played, to 68 */
#define PAGE_INKS   69          /* the palettes and the fills of the levels */
#define PAGE_FONT   70          /* the letters of the Spectrum's ROM */
#define ART_COMMON  7
#define ART_PART    8

#define PAGE_OF(a)  (PAGE_MEM - 2 + (uint8_t)((uint16_t)(a) >> 13))
#define OFFSET(a)   ((uint16_t)(a) & 0x1FFF)
#define MAP(slot, page) sp_mmu_##slot(page)
#define sp_mmu_0(p) ZXN_NEXTREGA(REG_MMU0, p)
#define sp_mmu_1(p) ZXN_NEXTREGA(REG_MMU1, p)
#define sp_mmu_2(p) ZXN_NEXTREGA(REG_MMU2, p)
#define sp_mmu_3(p) ZXN_NEXTREGA(REG_MMU3, p)

/* main.c */
extern volatile uint8_t frames; /* counts the interrupts */
extern uint8_t sixty;           /* the video has 60 frames a second */
extern uint8_t arg;             /* of a call to the view */
extern uint16_t arg16;
extern uint8_t part;            /* 0 to 16: how far the time is between two passes */
extern uint8_t hidden;          /* the first page of the Layer 2 picture that does not show */
extern orig_read_t request;

void rom_in(void);              /* the memory as the file calls need it */
void tables_in(void);           /* and as the rules do */
void silence(void);

/* tune.c */
void tune_start(void);
void tune_beat(void);

/* bank load */
void *load_start(void);         /* once */
void *load_part(void);          /* the part in `two` */
void *disk_menu(void);          /* asks for the part */
void *title(void);              /* the menu of the part: the keys */

/* bank view */
void *v_start(void);
void *v_ghost(void);
void *v_page(void);
void *v_room(void);
void *v_open(void);
void *v_fade(void);
void *v_status(void);
void *v_status_pass(void);
void *v_got(void);
void *v_say(void);
void *v_say_at(void);           /* the text at arg16 */
void *v_robin(void);
void *v_score(void);
void *v_colour(void);
void *v_negative(void);
void *v_moves(void);            /* after a pass: where everything goes */
void *v_still(void);            /* it is there at once */
void *v_frame(void);            /* a picture of the way, at `part` */
void *v_flip(void);
void *v_logo(void);
void *v_clear(void);
void *v_menu(void);             /* the disk's menu, from page 11 */
void *v_menu_off(void);
void *v_inks_title(void);
void *v_line(void);
void *v_same(void);
void *v_keys(void);
void *v_key(void);

#define VIEW(f)  sp_far16((sp_far16_fn_t)(f), SP_BANK16(BANK_VIEW))
#define LOAD(f)  sp_far16((sp_far16_fn_t)(f), SP_BANK16(BANK_LOAD))
#define RULES(f) sp_far16((sp_far16_fn_t)(f), SP_BANK16(BANK_RULES))

#endif
