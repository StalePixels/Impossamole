/* What main memory has for the banks and for the flow of the game. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#include "spooge.h"

extern volatile uint8_t frames;     /* frames of the display */
extern volatile uint8_t ticks;      /* fiftieths of a second */
extern volatile uint8_t sound_on;   /* the interrupt plays */

void machine_start(void);           /* the interrupt, the time */
uint8_t controls_read(void);        /* RIGHT, LEFT, DOWN, UP, FIRE */
extern uint8_t control;             /* 0 keyboard, 1 Kempston, 2 cursor, 3 Interface 2 */
uint8_t key_row(uint8_t high);      /* 1 for each key that is down */
#define KEY_ENTER (key_row(0xBF) & 0x01)
#define KEY_SPACE (key_row(0x7F) & 0x01)
#define KEY_Q (key_row(0xFB) & 0x01)
void wait_ticks(uint8_t n);

void rules_do(uint8_t what);        /* RULES_*, with the level in reach */
void view_do(uint8_t what, uint8_t a);
void files_in(void);                /* the slots as the file calls need them */

/* The program of the original in the tape, for orig_read. */
extern orig_read_t program_read;

/* Bank flow: sp_far16(game_run, SP_BANK16(BANK_FLOW)). It does not come back. */
void *game_run(void);

#endif
