/* The pages of the game: docs/memory.md of SPO/OGE has those of the start-up.
 * All are below 96, so a Next with 1 MB is enough. gfx/pictures.json gives out
 * 48 to 59: change both together. */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES 16           /* pages 32, 33 */
#define BANK_VIEW 17            /* pages 34, 35 */
#define BANK_FLOW 18            /* pages 36, 37 */

#define PAGE_LEVEL 48           /* 3: the block of the level, from 0x6C00 */
#define PAGE_GROUND 51          /* 2: its characters, 64 bytes each */
/* 53 to 56: the pictures of the level, 57 to 59: those of every level */
#define PAGE_PROGRAM 60         /* 5: the program of the original, from 0x5E00 */
#define PAGE_TILES 65           /* 10: the pictures as sprite patterns */
#define PAGE_L2_B 80            /* 6: the second Layer 2, bank 40 */
#define L2_BANK_A 9
#define L2_BANK_B 40

#define PROGRAM_FROM 0x5E00
#define PROGRAM_PAGE(a) (PAGE_PROGRAM + (uint8_t)(((a) - PROGRAM_FROM) >> 13))
#define PROGRAM_OFS(a) (((a) - PROGRAM_FROM) & 0x1FFF)

/* where the program is in the tape */
#define PROGRAM_POS 7087UL
#define PROGRAM_SIZE 0x9F00

#endif
