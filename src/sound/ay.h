/* The music and the effects, from the original's own data. docs/map.md has the
 * format. All of this runs from main memory, in the frame interrupt. */
#ifndef AY_H
#define AY_H

#include <stdint.h>

/* The original's music data, 0x5E80 to 0x65A6 of the program. */
#define AY_DATA_FROM 0x5E80
#define AY_DATA_SIZE 0x0727
extern uint8_t ay_data[AY_DATA_SIZE];

#define TUNE_TITLE 0
#define TUNE_NONE 1

void ay_tune(uint8_t n);
void ay_effect(uint8_t n);
/* One fiftieth of a second. Fills ay_regs. Returns 0 when nothing sounds and
 * the registers stay as they are. */
uint8_t ay_step(void);
extern uint8_t ay_regs[14];
extern uint8_t ay_shape;        /* 1: the envelope starts again, with ay_regs[13] */
extern uint8_t ay_playing;      /* the tune goes on */

#endif
