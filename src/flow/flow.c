/* Bank flow: from the title to the end of a game, and back. This bank is in MMU6
 * and MMU7, so windows are in the slots below. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"
#include "sound/ay.h"
#include "view/view.h"
#include "game/game.h"
#include "game/pages.h"

/* The texts of the original, by their address. */
#define T_COPYRIGHT 0xC7FD
#define T_START 0xC814
#define T_KEYBOARD 0xC820
#define T_KEMPSTON 0xC82A
#define T_CURSOR 0xC834
#define T_INTERFACE 0xC83C
#define T_AUTHORS 0xC849
#define T_LAST_SCORE 0xC85F
#define T_GAME_OVER 0xCD19
#define T_PAUSED 0xCD52
#define T_SELECT 0xD51E
#define T_LEVELS 0xD52B         /* 8 letters each */
#define T_LOADING 0xD624
#define T_ENDING 0xD679
#define T_ENDING2 0xD68A
#define T_ENDING3 0xD69E
#define T_ENDING4 0xD6B2
#define T_THINGS 0xE8A4         /* 12 letters each */
#define T_TOO_MUCH 0xE910

#define LOGO_ROWS 56            /* of the loading screen */

uint8_t loaded;                 /* the level in RAM, 0xFF for none */

static void say(uint8_t row, uint8_t column, uint16_t from, uint8_t hue)
{
    view_text.row = row;
    view_text.column = column;
    view_text.from = from;
    view_text.hue = hue;
    view_do(VIEW_TEXT, 0);
}

static void say_number(uint8_t row, uint8_t column, uint32_t v, uint8_t n, uint8_t hue)
{
    view_text.own[n] = 0;
    for (; n; v /= 10)
        view_text.own[--n] = '0' + (uint8_t)(v % 10);
    say(row, column, 0, hue);
}

static void released(void)
{
    while (controls_read() & FIRE)
        intrinsic_halt();
}

static void prepare(void)
{
    sp_far8_ptr(orig_read, &program_read, SPO_PAGE_DISK);
    ZXN_WRITE_MMU1(PROGRAM_PAGE(AY_DATA_FROM));
    memcpy(ay_data, SP_PTR(0x2000) + PROGRAM_OFS(AY_DATA_FROM), AY_DATA_SIZE);
    files_in();
    load_group(GROUP_COMMON);
    ay_tune(TUNE_NONE);
    machine_start();
    ZXN_WRITE_MMU0(PROGRAM_PAGE(0xBE00));
    ZXN_WRITE_MMU1(PROGRAM_PAGE(0xBE00) + 1);
    rules_tables();
    ZXN_WRITE_MMU0(PAGE_PROGRAM);
    rules_under(SP_PTR(PROGRAM_OFS(0x5FD0)));
    wait_ticks(100);                    /* the loading screen */
    view_do(VIEW_AWAY, 0);
    view_do(VIEW_START, 0);
    view_do(VIEW_COMMON, 0);
    loaded = 0xFF;
}

/* ---- the title ---- */

static void title(void)
{
    static const uint16_t kinds[4] = { T_KEYBOARD, T_KEMPSTON, T_CURSOR, T_INTERFACE };
    uint8_t i, k, n = 0;

    view_do(VIEW_AWAY, 0);
    files_in();
    sp_far8(loading_load, SPO_PAGE_DISK);
    view_do(VIEW_LOGO, LOGO_ROWS);
    say(8, 9, T_START, HUE_WHITE);
    for (i = 0; i != 4; ++i)
        say(9 + i, 9, kinds[i], i == control ? HUE_YELLOW : HUE_CYAN);
    say(15, 7, T_LAST_SCORE, HUE_PINK);
    say_number(15, 18, st.score, 6, HUE_WHITE);
    say(19, 5, T_AUTHORS, HUE_GREEN);
    say(22, 5, T_COPYRIGHT, HUE_CYAN);
    ay_tune(TUNE_TITLE);
    sound_on = 1;
    while (key_row(0xEF) & 0x01)
        intrinsic_halt();
    for (;;) {
        intrinsic_halt();
        if (!ay_playing)
            ay_tune(TUNE_TITLE);
        k = key_row(0xF7);              /* 1 to 4 */
        for (i = 0; i != 4; ++i)
            if (k & (1 << i) && control != i) {
                say(9 + control, 9, kinds[control], HUE_CYAN);
                control = i;
                n = 0;
            }
        if (!(n++ & 15))                /* the one that is chosen shines */
            say(9 + control, 9, kinds[control], n & 16 ? HUE_YELLOW : HUE_WHITE);
        if (key_row(0xEF) & 0x01)       /* 0 */
            break;
    }
    intrinsic_di();
    ay_tune(TUNE_NONE);
    intrinsic_ei();
}

/* ---- the choice of the level ---- */

static uint8_t levels_won(void)
{
    uint8_t i, n = 0;

    for (i = 0; i != 5; ++i)
        n += st.won[i];
    return n;
}

static void choose(void)
{
    uint8_t c, n = levels_won();

    view_do(VIEW_AWAY, 0);
    say(8, 9, T_SELECT, HUE_YELLOW);
    if (n == 4) {                       /* the last level */
        st.level = 4;
        say(11, 12, T_LEVELS + 32, HUE_WHITE);
        released();
        while (!(controls_read() & FIRE))
            intrinsic_halt();
        return;
    }
    released();
    st.level &= 3;
    for (;;) {
        while (st.won[st.level])
            st.level = (st.level + 1) & 3;
        say(11, 12, T_LEVELS + st.level * 8, HUE_WHITE);
        wait_ticks(12);
        do {
            c = controls_read();
            intrinsic_halt();
        } while (!(c & (FIRE | LEFT | RIGHT)));
        if (c & FIRE)
            return;
        if (c & RIGHT)
            st.level = (st.level + 1) & 3;
        else
            do
                st.level = (st.level - 1) & 3;
            while (st.won[st.level]);
    }
}

static uint8_t load(void)
{
    static const uint8_t grounds[5] = {
        SET_KLONDIKE_GROUND, SET_ORIENT_GROUND, SET_AMAZON_GROUND, SET_ICELAND_GROUND, SET_BERMUDA_GROUND
    };
    uint8_t l = st.level;

    view_do(VIEW_AWAY, 0);
    if (loaded != l)
        say(12, 11, T_LOADING, HUE_WHITE);
    files_in();
    load_palette(grounds[l], RPC_SELECT_LAYER_2_PALETTE_0);
    load_palette(SET_COMMON, RPC_SELECT_SPRITES_PALETTE_0);
    /* The ground changes while a level goes on, so it loads each time. */
    if (load_group(GROUP_KLONDIKE + l) != SPO_OK)
        return 1;
    loaded = l;
    view_do(VIEW_LEVEL, GROUP_KLONDIKE + l);
    view_do(VIEW_CLEAR, 0);
    return 0;
}

/* ---- the game ---- */

static void sounds(void)
{
    uint8_t i;

    intrinsic_di();
    for (i = 0; i != sound_asks; ++i)
        ay_effect(sound_ask[i]);
    intrinsic_ei();
}

static void pause(void)
{
    while (KEY_ENTER)
        intrinsic_halt();
    say(23, 0, T_PAUSED, HUE_WHITE);
    while (!KEY_ENTER)
        intrinsic_halt();
    /* C and up: all the energy. It is in the original. */
    if ((key_row(0xFE) & 0x08) && (controls_read() & UP)) {
        st.energy_max = st.energy = 34;
        view_do(VIEW_PANEL, 0);
    }
    while (KEY_ENTER)
        intrinsic_halt();
    view_do(VIEW_ROW, 23);
}

/* In the shop, the thing that the player stands at takes the place of the bar. */
static void shop_text(void)
{
    static uint8_t shown;
    uint8_t i = st.shop_item;

    if (st.shop_poor) {
        st.shop_poor = 0;
        view_do(VIEW_ROW, 0);
        view_do(VIEW_PANEL, 0);
        say(0, 15, T_TOO_MUCH, HUE_WHITE);
        released();
        shown = 0xFF;
    }
    if (i == shown)
        return;
    shown = i;
    view_do(VIEW_ROW, 0);
    view_do(VIEW_PANEL, 0);
    if (!i)
        return;
    say(0, 15, 0xE914, HUE_WHITE);      /* spaces */
    say(0, 15, T_THINGS + (i - 1) * 12, HUE_WHITE);
    if (st.shop_price)
        say_number(0, 28, st.shop_price, 3, HUE_YELLOW);
}

#define PLAY_WON 0
#define PLAY_OVER 1
#define PLAY_QUIT 2

static uint8_t play(void)
{
    uint8_t n, step, now, start, odd = 0;

    rules_do(RULES_LEVEL);
    view_do(VIEW_PLACE, 0);
    view_do(VIEW_PANEL, 0);
    start = ticks;
    for (;;) {
        controls = controls_read();
        smart_key = KEY_SPACE;
        rules_do(RULES_PASS);
        sounds();
        if (events & EV_CLEARED)
            return PLAY_WON;
        odd ^= 1;
        n = events & EV_SCROLL ? 16 : 3 + odd;      /* two passes in seven */
        view_steps = n;
        view_do(events & EV_PLACE ? VIEW_PLACE : VIEW_PASS, 0);
        if (events & (EV_PANEL | EV_SCORE))
            view_do(VIEW_PANEL, 0);
        shop_text();
        if (events & EV_PLACE) {
            if (events & EV_DEAD)
                return PLAY_OVER;
            start = ticks;
            continue;
        }
        for (step = 0; step != n;) {
            now = ticks;
            while (ticks == now && (uint8_t)(ticks - start) <= step)
                intrinsic_halt();
            now = ticks - start;
            if (now > n)
                now = n;
            if (events & EV_SCROLL)
                while (step != now)
                    view_do(VIEW_FRAME, ++step);
            else {
                step = now;
                view_do(VIEW_FRAME, step);
            }
        }
        start += n;
        if ((uint8_t)(ticks - start) > 8)           /* too late: from now on */
            start = ticks;
        if (events & EV_DEAD)
            return PLAY_OVER;
        if (KEY_Q)
            return PLAY_QUIT;
        if (KEY_ENTER) {
            pause();
            start = ticks;
        }
    }
}

static void game_over(void)
{
    uint16_t n;

    view_do(VIEW_AWAY, 0);
    say(10, 11, T_GAME_OVER, HUE_YELLOW);
    released();
    for (n = 1150; n && !(controls_read() & FIRE); --n)
        intrinsic_halt();
}

static void ending(void)
{
    uint16_t n;

    view_do(VIEW_AWAY, 0);
    say(6, 8, T_ENDING, HUE_RED);
    say(8, 8, T_ENDING2, HUE_PINK);
    say(10, 8, T_ENDING3, HUE_GREEN);
    say(12, 8, T_ENDING4, HUE_CYAN);
    for (n = 1400; n; --n)
        intrinsic_halt();
    while (!controls_read())
        intrinsic_halt();
}

void *game_run(void)
{
    uint8_t r;

    prepare();
    for (;;) {
        r = PLAY_QUIT;
        title();
        rules_do(RULES_NEW_GAME);
        do {
            choose();
            if (load())
                break;
            r = play();
            if (r == PLAY_WON)
                wait_ticks(240);
        } while (r == PLAY_WON && levels_won() != 5);
        if (r == PLAY_OVER)
            game_over();
        else if (r == PLAY_WON)
            ending();
    }
}
