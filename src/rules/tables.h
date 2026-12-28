/* The tables of the original's program, as rules_tables copies them. They are in
 * main memory (tables.c), and so is the copy: the bank of the rules is full. */
#ifndef TABLES_H
#define TABLES_H

#include <stdint.h>

#include "rules.h"

typedef struct {
    uint8_t jump[24], throws[22], kick[6], blast[24], blast_pic[8], power[15], laser[15];
    uint8_t turn_to[8], turn_of[11], walk[24], smoke[14], shop[60], price[9], reach[9], hurt[12];
    uint8_t fall[22], dirs[11], bounce[18], boss0[8], boss1[6], boss2[4], sub[5], start[22], score[40];
} tables_t;

extern tables_t t;

/* The records that make the last monster of each level. */
extern const uint8_t boss_parts[5][4];

/* The cells below the play area. The original has bytes of its music there, and
 * they are walls or not to a player who comes in from below. */
extern uint8_t under[4 * CELLS_W];

#endif
