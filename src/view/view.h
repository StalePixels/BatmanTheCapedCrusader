/* What the files of the view share. While the view runs, the tables of the original are in
 * MMU0, as for the rules. MMU1 to MMU3 are free for it. */
#ifndef VIEW_H
#define VIEW_H

#include "../game.h"

#define CLEAR 227

/* Indexes that every palette has: ramps of 8 shades. */
#define PAPER   8               /* the page and the faint panels */
#define GREY    16
#define BLUE    24
#define GOLD    32
#define RED     40
#define GREEN   48
#define CYAN    56
#define MAGENTA 64
#define PAGE_SHADE (PAPER + 7)

/* view.c */
extern const uint8_t hues[8];   /* the ramp of each colour of the Spectrum */
void rect(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t v);
void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t fill);
void tile16(uint8_t page, uint16_t off, uint8_t x, uint8_t y, uint8_t rows);
void figure_draw(uint16_t src, uint8_t x, uint8_t y);
void same(void);                /* the hidden picture becomes that which shows */
void flip(void);
void inks_page(void);
void inks_figures(uint8_t select);
void inks_level(void);
uint8_t is_blind(void);

/* moves.c */
void sprites_off(void);
uint8_t frame_find(uint16_t src, uint8_t *page, uint16_t *off);

/* text.c */
void say(uint16_t at);
void letter(uint8_t c, uint8_t col, uint8_t row, uint8_t attr);
extern uint8_t say_x, say_y, say_attr;

/* blit.asm. src and dst are b_src and b_dst. */
extern uint16_t b_src, b_dst;
extern uint8_t b_n;
void tile_copy(void);           /* 8 x 8 bytes to a picture of 256 bytes a row */
void lut_row(void);             /* b_n pixels at b_dst through the table at b_src */
void send_tile(void);           /* 256 bytes to the pattern memory */

#endif
