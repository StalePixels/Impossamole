/* Bank view: what the player sees. It reads the state and never changes it. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>

/* view_do(what, a) */
#define VIEW_START 0            /* the tilemap, the font, the layers */
#define VIEW_COMMON 1           /* the common pictures, after load_group */
#define VIEW_LEVEL 2            /* the pictures of a level, after load_group; a is the group */
#define VIEW_PLACE 3            /* the whole place, and the things in it */
#define VIEW_PASS 4             /* what a pass changed; then a VIEW_FRAME for each frame */
#define VIEW_FRAME 5            /* a of view_steps is done; call it after a halt */
#define VIEW_PANEL 6            /* score, weapon, money, energy */
#define VIEW_TEXT 7             /* view_text */
#define VIEW_CLEAR 8            /* no texts */
#define VIEW_AWAY 9             /* no things, no ground: for a page of texts */
#define VIEW_ROW 10             /* clears row a of the texts */
#define VIEW_LOGO 11            /* the picture on Layer 2 keeps its first a rows */

void *view_entry(void *what);

extern uint8_t view_steps;      /* main memory: frames of this pass */

/* A text of the original, or digits of ours. Main memory. */
typedef struct {
    uint8_t row, column, hue;
    uint16_t from;              /* address in the original; it ends with bit 7. 0: `own` */
    char own[8];                /* digits, ends with 0 */
} text_t;
extern text_t view_text;

/* hues of a text */
#define HUE_WHITE 0
#define HUE_YELLOW 1
#define HUE_CYAN 2
#define HUE_GREEN 3
#define HUE_PINK 4
#define HUE_RED 5
#define HUE_BLUE 6

#endif
