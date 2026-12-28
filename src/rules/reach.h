/* Where the rules find the original's bytes. On the Next, the level's block is
 * at MMU0 to MMU2, and the program from 0xBE00 at MMU0 and
 * MMU1 while rules_tables runs. */
#ifndef REACH_H
#define REACH_H

#ifdef HOST
extern uint8_t memory[65536];
#define LEV(a) (memory + (uint16_t)(a))
#define PROG(a) (memory + (uint16_t)(a))
#else
#define LEV(a) ((uint8_t *)((uint16_t)(a) - 0x6C00))
#define PROG(a) ((uint8_t *)((uint16_t)(a) - 0xBE00))
#endif

#endif
