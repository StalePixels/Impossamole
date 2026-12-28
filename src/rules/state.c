/* Main memory: the state of the game, which the rules change and the view reads. */
#include <stdint.h>

#include "rules.h"

thing_t things[THINGS];
state_t st;
uint8_t cells[CELLS_W * CELLS_H];
uint8_t controls, smart_key, events;
uint8_t sound_ask[4], sound_asks;
uint16_t changed[4];
uint8_t changes;

void rules_tick(void)
{
    if (!++st.seed1)
        ++st.seed2;
}
