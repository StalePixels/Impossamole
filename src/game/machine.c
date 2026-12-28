/* Main memory: the interrupt, the time, the controls, the ways into the banks. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "rules/rules.h"
#include "sound/ay.h"
#include "view/view.h"
#include "game/game.h"
#include "game/pages.h"

volatile uint8_t frames, ticks, sound_on;
uint8_t control;
uint8_t view_steps;
text_t view_text;
orig_read_t program_read = { 0, PROGRAM_POS, PROGRAM_SIZE, PAGE_PROGRAM, 0 };
static uint8_t sixty;
static uint8_t vectors[63];         /* 32-byte aligned, inside this */

__sfr __banked __at 0xFFFD ay_select;
__sfr __banked __at 0xBFFD ay_value;

static void ay_write(void)
{
    uint8_t r;

    for (r = 0; r != 13; ++r) {
        ay_select = r;
        ay_value = ay_regs[r];
    }
    if (ay_shape) {
        ay_shape = 0;
        ay_select = 13;
        ay_value = ay_regs[13];
    }
}

/* Every frame. It uses main memory only, so any page can be in any slot. */
static void frame(void)
{
    static uint8_t part;

    ++frames;
    if (sixty && ++part == 6) {     /* 50 of 60 */
        part = 0;
        return;
    }
    ++ticks;
    rules_tick();
    if (sound_on && (ay_step() || ay_shape))
        ay_write();
}

void machine_start(void)
{
    sixty = sp_video_is_60hz();
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame);
}

void wait_ticks(uint8_t n)
{
    n += ticks;
    while (ticks != n)
        intrinsic_halt();
}

uint8_t key_row(uint8_t high)
{
    return ~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F;
}

/* The same keys as the original, and its three kinds of joystick. */
uint8_t controls_read(void)
{
    uint8_t v = key_row(0xEF), out = 0;

    switch (control) {
    case 1:
        return z80_inp(0x001F) & 0x1F;
    case 0:
        if (v & 0x01) out = FIRE;
        if (key_row(0xDF) & 0x02) out |= UP;            /* O */
        else if (key_row(0xBF) & 0x04) out |= DOWN;     /* K */
        v = key_row(0xFE);
        if (v & 0x02) out |= LEFT;                      /* Z */
        else if (v & 0x04) out |= RIGHT;                /* X */
        return out;
    case 2:
        if (v & 0x01) out = FIRE;
        if (v & 0x04) out |= RIGHT;
        else if (key_row(0xF7) & 0x10) out |= LEFT;
        if (v & 0x08) out |= UP;
        else if (v & 0x10) out |= DOWN;
        return out;
    default:
        if (v & 0x01) out = FIRE;
        if (v & 0x10) out |= LEFT;
        if (v & 0x08) out |= RIGHT;
        if (v & 0x02) out |= UP;
        else if (v & 0x04) out |= DOWN;
        return out;
    }
}

void rules_do(uint8_t what)
{
    ZXN_WRITE_MMU0(PAGE_LEVEL);
    ZXN_WRITE_MMU1(PAGE_LEVEL + 1);
    ZXN_WRITE_MMU2(PAGE_LEVEL + 2);
    sp_far16_ptr(rules_entry, (void *)(uint16_t)what, SP_BANK16(BANK_RULES));
}

void view_do(uint8_t what, uint8_t a)
{
    sp_far16_ptr(view_entry, (void *)((uint16_t)a << 8 | what), SP_BANK16(BANK_VIEW));
}

void files_in(void)
{
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU1(0xFF);
    ZXN_WRITE_MMU2(10);
    ZXN_WRITE_MMU3(11);
}
