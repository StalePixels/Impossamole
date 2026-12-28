#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "copper/copper.h"
#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"
#include "game/pages.h"
#include "view/view.h"
#include "view/skies.h"
#include "view/state.h"

/* NextRegs that z88dk has no names for */
#define NR_CLIP_TILEMAP 0x1B
#define NR_LAYERS 0x69
#define NR_TILEMAP 0x6B
#define NR_TILEMAP_MAP 0x6E
#define NR_TILEMAP_DEFS 0x6F
#define NR_LAYER_2_MODE 0x70

/* The sprite ports. */
__sfr __banked __at 0x303B sprite_slot;
__sfr __at 0x57 sprite_attribute;

/* The slots while this bank runs. Nothing here puts them back: main memory maps
 * what it needs. */
#define L2 ((uint8_t *)0x0000)          /* MMU0: 32 lines of Layer 2 */
#define TILES ((uint8_t *)0x2000)       /* MMU1: sprite patterns */
#define GROUND ((uint8_t *)0x4000)      /* MMU2, MMU3: the characters */
#define MAP ((uint8_t *)0x6000)         /* MMU3: page 11, the tilemap */
#define DEFS ((uint8_t *)0x6C00)

#define ROWS 23                         /* of characters below the panel */
#define TOP_CELL (5 * CELLS_W + 4)      /* the first cell that shows */
#define SMALL_SIZE 256
#define BIG_SIZE 1024
#define SHOWN_MAX 80

typedef struct {
    uint16_t at;                        /* offset in the level's block */
    uint8_t page, slot;                 /* slot * 256 in that page */
} tile_t;

static tile_t tiles[SHOWN_MAX];
static uint8_t tile_count, common_count, next_page, next_slot;

static uint8_t base;                    /* Layer 2 column of the left edge */
static uint8_t scrolling;
static uint8_t bank;                    /* of the Layer 2 that shows */
static uint8_t belt_count;

/* ---- inner loops ---- */

/* A character, 64 bytes, to Layer 2. dst is in one page, its low byte is a
 * multiple of 8. */
static void char_put(const uint8_t *src, uint8_t *dst) __naked __preserves_regs(iyl,iyh) __z88dk_callee
{
    (void)src;
    (void)dst;
__asm
    pop bc
    pop hl
    pop de
    push bc
    ld b,d
    ld c,0xFF
    REPT 8
    ld d,b
    ld a,e
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ld e,a
    inc b
    ENDR
    ret
__endasm;
}

/*
static void char_put(const uint8_t *src, uint8_t *dst)
{
    uint8_t y;

    for (y = 0; y != 8; ++y, src += 8, dst += 256)
        memcpy(dst, src, 8);
}
*/

/* The left or the right half of a character: src is its first or fifth byte. */
static void half_put(const uint8_t *src, uint8_t *dst) __naked __preserves_regs(iyl,iyh) __z88dk_callee
{
    (void)src;
    (void)dst;
__asm
    pop bc
    pop hl
    pop de
    push bc
    ld b,d
    ld c,0xFF
    REPT 8
    ld d,b
    ld a,e
    ldi
    ldi
    ldi
    ldi
    ld e,a
    ld a,l
    add a,4
    ld l,a
    inc b
    ENDR
    ret
__endasm;
}

/*
static void half_put(const uint8_t *src, uint8_t *dst)
{
    uint8_t y;

    for (y = 0; y != 8; ++y, src += 8, dst += 256)
        memcpy(dst, src, 4);
}
*/

/* n * 256 bytes to the pattern port. n is not 0. */
static void patterns_out(const uint8_t *src, uint8_t n) __naked __preserves_regs(iyl,iyh) __z88dk_callee
{
    (void)src;
    (void)n;
__asm
    pop de
    pop hl
    dec sp
    pop af
    push de
    ld d,a
    ld c,0x5B
patterns_out_page:
    ld b,0
patterns_out_byte:
    REPT 8
    outi
    ENDR
    jp nz,patterns_out_byte
    dec d
    jr nz,patterns_out_page
    ret
__endasm;
}

/*
static void patterns_out(const uint8_t *src, uint8_t n)
{
    uint16_t i;

    for (i = (uint16_t)n << 8; i; --i)
        sprite_pattern = *src++;
}
*/

/* ---- pictures ---- */

static void tile_room(uint8_t slots)
{
    if (next_slot + slots > 32) {
        ++next_page;
        next_slot = 0;
    }
}

/* The pictures of a group as patterns. `first` is the address of its region. */
static void cut(uint16_t n, uint8_t count)
{
    pic_t pic;
    const uint8_t *s;
    uint8_t *d, y, big;

    for (; count; --count, ++n) {
        pic_get(n, &pic);
        big = pic.w == 24;
        tile_room(big ? 4 : 1);
        ZXN_WRITE_MMU3(pic.page);
        ZXN_WRITE_MMU1(next_page);
        s = MAP + pic.off;
        d = TILES + ((uint16_t)next_slot << 8);
        if (big) {
            memset(d, PIC_TRANSPARENT, BIG_SIZE);
            for (y = 0; y != 21; ++y, s += 24, d += 16) {
                if (y == 16)
                    d += 256;
                memcpy(d, s, 16);
                memcpy(d + 256, s + 16, 8);
            }
        } else
            memcpy(d, s, SMALL_SIZE);
        tiles[tile_count].at = pic.src;
        tiles[tile_count].page = next_page;
        tiles[tile_count].slot = next_slot;
        ++tile_count;
        next_slot += big ? 4 : 1;
    }
}

static void common(void)
{
    tile_count = next_slot = 0;
    next_page = PAGE_TILES;
    cut(PICS_COMMON, PICS_COMMON_COUNT);
    common_count = tile_count;
}

/* The colours of the ground again at 128 on, with the bit that puts them in
 * front of the sprites. */
static void front_colours(void)
{
    uint8_t i, a, b;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
    for (i = 0; i != 128; ++i) {
        ZXN_NEXTREGA(REG_PALETTE_INDEX, i);
        a = ZXN_READ_REG(REG_PALETTE_VALUE_8);
        b = ZXN_READ_REG(REG_PALETTE_VALUE_16);
        ZXN_NEXTREGA(REG_PALETTE_INDEX, i | 128);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, a);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, (b & 1) | 0x80);
    }
}

/* The copper gives the sky, colour 1, its own shade in each 8 lines. */
static void sky(uint8_t n)
{
    static uint16_t list[23 * 4 + 1];
    uint16_t *c = list;
    uint8_t i;

    for (i = 0; i != 23; ++i) {
        *c++ = SP_COPPER_WAIT(i * 8 + 7, 40);
        *c++ = SP_COPPER_MOVE(REG_PALETTE_INDEX, 1);
        *c++ = SP_COPPER_MOVE(REG_PALETTE_VALUE_16, skies[n][i][0]);
        *c++ = SP_COPPER_MOVE(REG_PALETTE_VALUE_16, skies[n][i][1]);
    }
    *c = SP_COPPER_HALT;
    sp_copper_load(0, list, 23 * 4 + 1);
    sp_copper_mode(SP_COPPER_FRAME);
}

static void level(uint8_t group)
{
    static const uint16_t first[5] = {
        PICS_KLONDIKE, PICS_ORIENT, PICS_AMAZON, PICS_ICELAND, PICS_BERMUDA
    };
    static const uint8_t count[5] = {
        PICS_KLONDIKE_COUNT, PICS_ORIENT_COUNT, PICS_AMAZON_COUNT, PICS_ICELAND_COUNT, PICS_BERMUDA_COUNT
    };
    uint8_t *p, i, n = group - GROUP_KLONDIKE;
    const uint8_t *kinds;

    tile_count = common_count;
    next_page = PAGE_TILES + 5;
    next_slot = 0;
    cut(first[n] + 2, count[n] - 2);    /* the first two are the ground */

    ZXN_WRITE_MMU0(PAGE_LEVEL);
    ZXN_WRITE_MMU2(PAGE_GROUND);
    ZXN_WRITE_MMU3(PAGE_GROUND + 1);
    kinds = (const uint8_t *)0x0900;
    p = GROUND;
    n = 0;
    do {
        if (kinds[n] & 128)
            for (i = 64; i; --i)
                *p++ |= 128;
        else
            p += 64;
    } while (++n);
    front_colours();
    sky(group - GROUP_KLONDIKE);
}

/* The pattern of a picture, by its address in the original. */
static const tile_t *tile_find(const uint8_t *pic)
{
    const tile_t *t = tiles;
    uint8_t n = tile_count;
    uint16_t at = pic - (const uint8_t *)0x6C00;

    for (; n; --n, ++t)
        if (t->at == at)
            return t;
    return tiles;
}

/* ---- the ground ---- */

static void ground_in(void)
{
    ZXN_WRITE_MMU2(PAGE_GROUND);
    ZXN_WRITE_MMU3(PAGE_GROUND + 1);
}

/* the cell at a row (1 to 23) and a column (0 to 31) of the screen */
static void cell_put(uint8_t row, uint8_t col)
{
    uint8_t c = cells[(uint16_t)(row + 4) * CELLS_W + 4 + col];

    ZXN_WRITE_MMU0((bank << 1) + (row >> 2));
    char_put(GROUND + ((uint16_t)c << 6), L2 + ((uint16_t)(row & 3) << 11) + (uint8_t)(base + (col << 3)));
}

static void belts_find(void)
{
    const uint8_t *c = cells + TOP_CELL;
    uint8_t row, col;

    belt_count = 0;
    if (st.level == 2 || st.level == 3)
        return;
    for (row = 1; row != ROWS + 1; ++row, c += CELLS_W - 32)
        for (col = 0; col != 32; ++col, ++c)
            if ((*c == st.belt[0] || *c == st.belt[1]) && belt_count != BELTS_MAX) {
                belts[belt_count++] = row;
                belts[belt_count++] = col;
            }
}

static void row_left(uint8_t *p)
{
    uint8_t v = p[0];

    memcpy(p, p + 1, 7);
    p[7] = v;
}

static void row_right(uint8_t *p)
{
    uint8_t v = p[7], i;

    for (i = 7; i; --i)
        p[i] = p[i - 1];
    p[0] = v;
}

/* The two belts go round by a pixel. */
static void belts_turn(void)
{
    uint8_t i, *p;

    if (!belt_count)
        return;
    ground_in();
    p = GROUND + ((uint16_t)st.belt[0] << 6);
    row_left(p);
    row_right(p + 56);
    p = GROUND + ((uint16_t)st.belt[1] << 6);
    row_right(p);
    row_left(p + 56);
    for (i = 0; i != belt_count; i += 2)
        cell_put(belts[i], belts[i + 1]);
}

static void sprites_off(void)
{
    uint8_t i;

    sprite_slot = 0;
    for (i = 0; i != 128; ++i) {
        sprite_attribute = 0;
        sprite_attribute = 0;
        sprite_attribute = 0;
        sprite_attribute = 0;
    }
}

/* ---- the things ---- */

static void patterns_for(uint8_t i, uint16_t pic, uint8_t big)
{
    const tile_t *t = tile_find((const uint8_t *)pic);
    show_t *s = shows + i;

    s->set ^= 4;
    s->pic = pic;
    ZXN_WRITE_MMU1(t->page);
    sprite_slot = (i << 3) + s->set;
    patterns_out(TILES + ((uint16_t)t->slot << 8), big ? 4 : 1);
}

/* What the pass left. A thing glides from where it was, except when it is new
 * or went too far for that. */
static void things_take(uint8_t jump)
{
    uint8_t i, was;
    uint16_t d, most = scrolling ? 80 : 24;
    show_t *s = shows;
    const thing_t *o = things;

    for (i = 0; i != THINGS; ++i, ++s, ++o) {
        was = s->on;
        s->on = o->shown != 0;
        if (!s->on) {
            s->x1 = o->x;
            s->y1 = o->y;
            continue;
        }
        s->mirror = (o->dir & LEFT || o->flags & F_MIRROR) ? 1 : 0;
        s->big = o->flags & F_BIG;
        if (s->pic != o->shown || jump)
            patterns_for(i, o->shown, s->big);
        s->x0 = s->x1;
        s->y0 = s->y1;
        s->x1 = o->x;
        s->y1 = o->y;
        d = s->x1 - s->x0;
        if (d & 0x8000)
            d = -d;
        was = was || !i;
        if (d > most || (uint8_t)(s->y1 - s->y0 + 24) > 48 || !was || jump) {
            s->x0 = s->x1;
            if (scrolling && !jump)
                s->x0 += 64;
            s->y0 = s->y1;
        }
    }
}

static void sprite(uint16_t x, uint8_t y, uint8_t mirror, uint8_t pattern)
{
    sprite_attribute = (uint8_t)x;
    sprite_attribute = y;
    sprite_attribute = (mirror ? 0x08 : 0) | ((x >> 8) & 1);
    sprite_attribute = 0x80 | pattern;
}

static void sprite_none(void)
{
    sprite_attribute = 0;
    sprite_attribute = 0;
    sprite_attribute = 0;
    sprite_attribute = 0;
}

static int16_t part_of(int16_t d, uint8_t step)
{
    if (step == view_steps)
        return d;
    return d * (int16_t)step / (int16_t)view_steps;
}

/* The later thing is in front, as in the original. */
static void things_put(uint8_t step)
{
    uint8_t i, y, m, p;
    uint16_t x;
    const show_t *s = shows;

    sprite_slot = 0;
    for (i = 0; i != THINGS; ++i, ++s) {
        if (!s->on) {
            sprite_none(); sprite_none(); sprite_none(); sprite_none();
            continue;
        }
        x = s->x0 + part_of(s->x1 - s->x0, step);
        y = s->y0 + part_of((int16_t)s->y1 - s->y0, step);
        m = s->mirror;
        p = (i << 3) + s->set;
        if (x >= 0x140) {
            sprite_none(); sprite_none(); sprite_none(); sprite_none();
        } else if (s->big) {
            /* a mirrored picture has its narrow part on the left */
            uint16_t xa = m ? x + 8 : x, xb = m ? x - 8 : x + 16;

            sprite(xa, y, m, p);
            sprite(xb, y, m, p + 1);
            sprite(xa, y + 16, m, p + 2);
            sprite(xb, y + 16, m, p + 3);
        } else {
            sprite(x, y, m, p);
            sprite_none(); sprite_none(); sprite_none();
        }
    }
}

/* ---- a place, a pass, a frame ---- */

static void place(void)
{
    uint8_t row, col;

    bank = bank == L2_BANK_A ? L2_BANK_B : L2_BANK_A;
    base = 0;
    scrolling = 0;
    ground_in();
    for (row = 1; row != ROWS + 1; ++row)
        for (col = 0; col != 32; ++col)
            cell_put(row, col);
    belts_find();
    view_steps = 1;
    things_take(1);
    ZXN_NEXTREG(REG_LAYER_2_OFFSET_X, 0);
    ZXN_NEXTREG(REG_LAYER_2_OFFSET_Y, 0);
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, bank);
    ZXN_NEXTREG(NR_LAYER_2_MODE, 0);
    ZXN_NEXTREG(NR_LAYERS, 0x80);
    things_put(1);
}

static void pass(void)
{
    uint8_t i, col;
    uint16_t c;

    if (scrolling) {            /* the last one is complete */
        base += 64;
        scrolling = 0;
        belts_find();
    }
    if (events & EV_SCROLL)
        scrolling = 1;
    if (events & EV_CELLS) {
        if (scrolling)
            base += 64;
        ground_in();
        for (i = 0; i != changes; ++i)
            for (c = changed[i]; c != changed[i] + 2; ++c) {
                uint8_t row = c / CELLS_W - 4;

                col = c % CELLS_W - 4;
                if (col < (scrolling ? 24 : 32) && row - 1 < ROWS)
                    cell_put(row, col);
            }
        if (scrolling)
            base -= 64;
    }
    if (!scrolling)
        belts_turn();
    things_take(0);
}

/* Four more pixels of the map, where the first four go out of view. */
static void scroll(uint8_t step)
{
    uint8_t row, at = (step - 1) << 2;
    const uint8_t *c = cells + TOP_CELL + 24 + (at >> 3);
    uint8_t x = base + at;

    ground_in();
    for (row = 1; row != ROWS + 1; ++row, c += CELLS_W) {
        ZXN_WRITE_MMU0((bank << 1) + (row >> 2));
        half_put(GROUND + ((uint16_t)*c << 6) + (at & 4), L2 + ((uint16_t)(row & 3) << 11) + x);
    }
    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_X, (uint8_t)(x + 4));
}

static void frame(uint8_t step)
{
    things_put(step);
    if (scrolling)
        scroll(step);
}

/* ---- the texts ---- */

static void letter(uint8_t row, uint8_t col, uint8_t c, uint8_t hue)
{
    uint8_t *p = MAP + ((uint16_t)(row + 4) * 40 + col + 4) * 2;

    p[0] = c;
    p[1] = hue << 4;
}

/* The font of the original has no gaps where it has no letters. */
static uint8_t glyph(uint8_t c)
{
    if (c == ' ')
        return 0;
    c -= 0x27;
    return c < 21 ? c : c - 5;
}

static void text(void)
{
    const text_t *t = &view_text;
    const uint8_t *s;
    uint8_t col = t->column, c;

    ZXN_WRITE_MMU3(11);
    if (!t->from) {
        for (s = (const uint8_t *)t->own; *s; ++s)
            letter(t->row, col++, glyph(*s), t->hue);
        return;
    }
    ZXN_WRITE_MMU1(PROGRAM_PAGE(t->from));
    s = TILES + PROGRAM_OFS(t->from);
    do {
        c = *s++;
        letter(t->row, col++, glyph(c & 127), t->hue);
    } while (!(c & 128));
}

static void row_clear(uint8_t row)
{
    ZXN_WRITE_MMU3(11);
    memset(MAP + (uint16_t)(row + 4) * 80, 0, 80);
}

static void texts_clear(void)
{
    ZXN_WRITE_MMU3(11);
    memset(MAP, 0, 40 * 32 * 2);
}

#define BAR_FULL 64                     /* tiles of our own */
#define BAR_HALF 65
#define BAR_EMPTY 66
#define GUN_ICON 67

static void number(uint8_t col, uint32_t v, uint8_t n, uint8_t hue)
{
    for (col += n; n; --n, v /= 10)
        letter(0, --col, glyph('0' + (uint8_t)(v % 10)), hue);
}

static void panel(void)
{
    uint8_t i, n = st.energy, m = st.energy_max;

    ZXN_WRITE_MMU3(11);
    number(0, st.score, 6, HUE_WHITE);
    for (i = 0; i != 3; ++i)
        letter(0, 7 + i, i < st.gun ? GUN_ICON : 0, HUE_PINK);
    number(11, st.money, 3, HUE_YELLOW);
    for (i = 0; i != 17; ++i) {
        letter(0, 15 + i, n >= 2 ? BAR_FULL : n ? BAR_HALF : m >= 2 ? BAR_EMPTY : 0, i < 3 ? HUE_RED : i < 7 ? HUE_GREEN : HUE_BLUE);
        n = n >= 2 ? n - 2 : 0;
        m = m >= 2 ? m - 2 : 0;
    }
}

/* our own tiles: a pixel is a colour of the hue, 1 the lightest */
static const uint8_t bar_rows[8] = { 0, 2, 1, 2, 3, 4, 5, 0 };
static const uint8_t gun_rows[8][4] = {
    { 0x00, 0x00, 0x00, 0x00 }, { 0x02, 0x20, 0x00, 0x00 }, { 0x01, 0x11, 0x11, 0x20 }, { 0x02, 0x22, 0x22, 0x30 },
    { 0x03, 0x33, 0x50, 0x00 }, { 0x04, 0x40, 0x00, 0x00 }, { 0x05, 0x50, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00 }
};

static const uint16_t hues[7][6] = {   /* RRRGGGBB, then the low bit of blue */
    { 0x1FF, 0x1FF, 0x1B6, 0x16D, 0x124, 0x0DB },
    { 0x1FC, 0x1F8, 0x1F0, 0x1A8, 0x160, 0x0D8 },
    { 0x1BF, 0x07F, 0x037, 0x02E, 0x025, 0x01B },
    { 0x1BA, 0x0F8, 0x0B0, 0x068, 0x060, 0x018 },
    { 0x1F7, 0x1EF, 0x1A6, 0x15D, 0x114, 0x0CB },
    { 0x1ED, 0x1D2, 0x1C0, 0x180, 0x140, 0x0C0 },
    { 0x0FF, 0x0B7, 0x06F, 0x02F, 0x01D, 0x00B }
};

static void start(void)
{
    const uint8_t *f;
    uint8_t *d, c, y, x, b, v;

    bank = L2_BANK_A;
    ZXN_WRITE_MMU3(11);
    memset(MAP, 0, 0x2000);
    ZXN_WRITE_MMU1(PROGRAM_PAGE(0xCAA5));
    f = TILES + PROGRAM_OFS(0xCAA5);
    d = DEFS;
    for (c = 0; c != 58; ++c)
        for (y = 0; y != 8; ++y) {
            b = *f++;
            v = y < 6 ? y + 1 : 6;      /* a letter gets darker from row to row */
            for (x = 0; x != 4; ++x, b <<= 2)
                *d++ = (b & 0x80 ? v << 4 : 0) | (b & 0x40 ? v : 0);
        }
    d = DEFS + 32 * BAR_FULL;
    for (c = 0; c != 3; ++c)
        for (y = 0; y != 8; ++y) {
            v = bar_rows[y];
            if (c == 2 && v)
                v = 6;
            b = c == 1 && v ? 6 : v;
            d[0] = v << 4 | v;
            d[1] = v << 4 | v;
            d[2] = b << 4 | b;
            d[3] = b << 4;
            d += 4;
        }
    memcpy(d, gun_rows, 32);

    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x30);
    for (c = 0; c != 7; ++c) {
        ZXN_NEXTREGA(REG_PALETTE_INDEX, c << 4);
        ZXN_NEXTREG(REG_PALETTE_VALUE_16, 0);
        ZXN_NEXTREG(REG_PALETTE_VALUE_16, 0);
        for (x = 0; x != 6; ++x) {
            ZXN_NEXTREGA(REG_PALETTE_VALUE_16, hues[c][x] >> 1);
            ZXN_NEXTREGA(REG_PALETTE_VALUE_16, hues[c][x] & 1);
        }
    }
    ZXN_NEXTREG(NR_TILEMAP_MAP, 0x20);
    ZXN_NEXTREG(NR_TILEMAP_DEFS, 0x2C);
    ZXN_NEXTREG(NR_TILEMAP, 0x81);
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_NEXTREG(0x4C, 0);                       /* colour 0 of a tile is clear */
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, PIC_TRANSPARENT);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 0x0F);
    ZXN_NEXTREG(NR_CLIP_TILEMAP, 0);
    ZXN_NEXTREG(NR_CLIP_TILEMAP, 159);
    ZXN_NEXTREG(NR_CLIP_TILEMAP, 0);
    ZXN_NEXTREG(NR_CLIP_TILEMAP, 255);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 255);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 8);
    ZXN_NEXTREG(REG_CLIP_WINDOW_SPRITES, 191);
    sprites_off();
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x11);  /* texts, sprites, Layer 2 */
}

static void clip_top(uint8_t y1, uint8_t y2)
{
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 0x01);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 255);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_LAYER_2, y1);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_LAYER_2, y2);
}

static void away(void)
{
    uint8_t i;

    sp_copper_mode(SP_COPPER_STOP);     /* it would write in the palettes to come */
    ZXN_NEXTREG(NR_LAYERS, 0);
    sprites_off();
    for (i = 0; i != THINGS; ++i)
        shows[i].pic = shows[i].on = 0;
    clip_top(8, 191);
    texts_clear();
}

void *view_entry(void *what)
{
    uint8_t a = (uint16_t)what >> 8;

    switch ((uint8_t)(uint16_t)what) {
    case VIEW_START: start(); break;
    case VIEW_COMMON: common(); break;
    case VIEW_LEVEL: level(a); break;
    case VIEW_PLACE: place(); break;
    case VIEW_PASS: pass(); break;
    case VIEW_FRAME: frame(a); break;
    case VIEW_PANEL: panel(); break;
    case VIEW_TEXT: text(); break;
    case VIEW_CLEAR: texts_clear(); break;
    case VIEW_AWAY: away(); break;
    case VIEW_ROW: row_clear(a); break;
    case VIEW_LOGO:
        clip_top(0, a - 1);
        ZXN_NEXTREG(REG_LAYER_2_OFFSET_X, 0);
        ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, L2_BANK_A);
        ZXN_NEXTREG(NR_LAYERS, 0x80);
        bank = L2_BANK_A;
    }
    return 0;
}
