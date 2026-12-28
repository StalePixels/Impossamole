/* What the view remembers from pass to pass. In main memory (state.c). */
#ifndef VIEW_STATE_H
#define VIEW_STATE_H

#include <stdint.h>

#include "rules/rules.h"

typedef struct {
    uint16_t pic;                       /* in the patterns that show */
    uint8_t set, big;
    uint16_t x0, x1;                    /* from and to, in this pass */
    uint8_t y0, y1;
    uint8_t on, mirror;
} show_t;

extern show_t shows[THINGS];

#define BELTS_MAX 96
extern uint8_t belts[BELTS_MAX];        /* row, column in turn */

#endif
