/* Which finished picture is made from which bytes of the original. */
#ifndef ARTS_H
#define ARTS_H

#include <stdint.h>

enum { ART_LINEAR, ART_PLAIN, ART_TURNED, ART_MASKED, ART_FRAME, ART_END = 0xFF };

/* ART_LINEAR: 256 * rows + wide bytes, 8 pixels each, one after the other. The others are
 * in tiles of 16 x 16 pixels, `across` of them side by side. */
typedef struct {
    uint8_t page;
    uint16_t off;
    uint8_t kind;
    uint16_t src;
    uint8_t wide, rows, across;
} art_t;

typedef struct {
    uint16_t src;
    uint8_t page;
    uint16_t off;
} frame_t;

extern const art_t arts_common[], arts_part1[], arts_part2[];
extern const frame_t man_frames[];
#define MAN_FRAMES 24

#endif
