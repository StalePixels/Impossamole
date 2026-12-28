/* The rules of the game: state and passes. No drawing, no sound chip, no keys.
 * docs/map.md explains the numbers. Two passes take seven fiftieths of a second. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define THINGS 8                /* 0 the player, 1 the shot, 2 to 7 the others */
#define FIRST_OTHER 2

/* thing_t.flags */
#define F_ON 0x01
#define F_BIG 0x02              /* 24x21, otherwise 16x16 */
#define F_STILL_X 0x04
#define F_STILL_Y 0x08
#define F_BLINK 0x10            /* not in the next picture */
#define F_ASLEEP 0x20
#define F_MIRROR 0x40
#define F_GONE 0x80

/* thing_t.dir and the controls */
#define RIGHT 0x01
#define LEFT 0x02
#define DOWN 0x04
#define UP 0x08
#define FIRE 0x10

#define SMOKE 0xFF              /* thing_t.anim of a thing that goes up in smoke */
#define HP_NEVER 0xFE           /* thing_t.hp: a shot goes through */
#define HP_WALL 0xFF            /* a shot does nothing */

typedef struct {
    uint16_t x;                 /* 32 is the left edge of the screen */
    uint8_t y;                  /* 32 is the top edge */
    uint8_t flags;
    uint16_t pic;               /* address in the original */
    uint8_t frame, anim, kind, colour, w, h;
    uint8_t hp, score, flash, a, b, back, now;
    uint8_t dx, dy, dir, sub, move, opt;
    uint8_t zx, zy, zw, zh;     /* it wakes when the player is in this box */
    uint8_t pause, shoot;
    uint8_t steps;              /* a shot that flies in a line */
    uint16_t lx, ly, adx, ady, sx, sy, err;
    /* what the pass shows */
    uint16_t shown;             /* picture, 0 for none */
} thing_t;

enum { ST_STAND, ST_WALK, ST_JUMP, ST_FALL, ST_CLIMB };
enum { SP_KICK, SP_BOMB, SP_POWER, SP_LASER };
#define SHOP_OUT 0
#define SHOP_ENTER 0xFF
#define SHOP_IN 0x7F

/* What a pass asks of the program. */
#define EV_PANEL 0x01           /* energy, weapon or money changed */
#define EV_PLACE 0x02           /* another place of the map: draw it all */
#define EV_SCROLL 0x04          /* the map moved 64 pixels to the left */
#define EV_DEAD 0x08            /* the game is over */
#define EV_CLEARED 0x10         /* the level is won, and its last smoke is gone */
#define EV_CELLS 0x20           /* cells of `changed` */
#define EV_SCORE 0x40

typedef struct {
    uint16_t pos, limit;        /* first column of the map in view, and the last that can be */
    uint8_t scroll;
    uint8_t money, gun, energy, energy_max;
    uint8_t level, dead, life, bomb;
    uint8_t won[5];
    uint8_t jump, state, knock, knock_dir;
    uint8_t c0, c1;             /* cells at the middle of the player */
    uint8_t l0, l1, l2, l3, r0, r1, r2, r3, f1, f2, h1, h2;
    uint8_t rise;               /* this pass of a jump, signed */
    uint16_t special_time;
    uint8_t special, firing, hold, throw_at, blast, rate, count, stun, shop;
    uint8_t up, below, left, right, foot_l, foot_r;
    uint8_t clock;
    uint16_t next_thing;        /* address in the original */
    uint8_t boss, boss_hp, boss_safe, boss_dead, boss_wait, boss_blink;
    uint8_t home_wait, blast_gun;
    uint8_t on_lift, lift;
    uint8_t shop_item, shop_price, shop_poor;
    uint16_t seed0, seed1, seed2;
    uint32_t score;
    uint8_t belt[2];            /* the characters of moving belts, to the left and to the right */
} state_t;

#define CELLS_W 44
#define CELLS_H 32

/* The state is in main memory (state.c), so that every bank can read it. */
extern thing_t things[THINGS];
extern state_t st;
extern uint8_t cells[CELLS_W * CELLS_H];
extern uint8_t controls, smart_key;
extern uint8_t events;
extern uint8_t sound_ask[4], sound_asks;        /* effects of this pass, in order */
extern uint16_t changed[4];                     /* cells that a pass changed, in pairs */
extern uint8_t changes;

/* Copies the tables of the original's program. The program is in reach (PROG).
 * Main memory, and rules_under too. */
void rules_tables(void);
/* 176 bytes of the program, from 0x5FD0 on. */
void rules_under(const uint8_t *from);
void rules_new_game(void);
/* The level st.level from its start. The level's block is in reach (LEV). */
void rules_level(void);
/* One pass. The answers are in `events`. */
void rules_pass(void);
/* Bank rules: sp_far16_ptr(rules_entry, (void *)RULES_*, ...). */
#define RULES_NEW_GAME 1
#define RULES_LEVEL 2
#define RULES_PASS 3
void *rules_entry(void *what);
/* The 50 Hz part: the random numbers move on. */
void rules_tick(void);         /* main memory */

#endif
