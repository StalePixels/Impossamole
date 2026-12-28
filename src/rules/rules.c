#include <stdint.h>
#include <string.h>

#include "rules.h"
#include "reach.h"
#include "tables.h"

#define player things[0]
#define shot things[1]
#define KIND(c) (*LEV(0x7500 + (c)) & 127)
#define LOW(v, n) ((v) = ((v) & 0xFF00) | (uint8_t)((v) + (n)))   /* the low byte only, a fault of the original */

/* pictures by their address in the original */
#define PIC_STAND 0x94D4
#define PIC_CLIMB 0x964E
#define PIC_KICK 0x96CC
#define PIC_JUMP 0x974A
#define PIC_FALL 0x97C8
#define PIC_THROW 0x9846
#define PIC_SLIDE 0x93D8
#define PIC_STAND_GUN 0x99C0
#define PIC_CLIMB_GUN 0x9B3A
#define PIC_JUMP_GUN 0x9BB8
#define PIC_FALL_GUN 0x9C36
#define PIC_SLIDE_GUN 0x98C4
#define PIC_SHOP 0x9CB4
#define PIC_STUN1 0x9D32
#define PIC_STUN2 0x9DB0
#define PIC_PELLET 0x9EEE
#define PIC_BOMB 0x9FAE
#define PIC_COIN 0xA12E

static uint16_t word_at(const uint8_t *p)
{
    return p[0] | (uint16_t)p[1] << 8;
}

static void sound(uint8_t n)
{
    if (sound_asks != sizeof sound_ask)
        sound_ask[sound_asks++] = n;
}

/* The original leaves what is in its register A in the sum, so each caller has
 * its own `a`. */
static uint8_t rnd(uint8_t a)
{
    uint32_t s = (uint32_t)(uint16_t)(st.seed0 + st.seed1) + 13;
    uint16_t v = (uint16_t)s + st.seed2 + (uint8_t)(s >> 16);

    a ^= (uint8_t)v ^ (uint8_t)(st.seed2 >> 8) ^ (uint8_t)st.seed2 ^ (uint8_t)(v >> 8);
    st.seed0 = (v & 0xFF00) | a;
    return a;
}

/* ---- the map ---- */

/* The cell at a place, held inside the play area. */
static uint8_t *cell(const thing_t *o)
{
    uint8_t y = o->y;
    uint16_t x = o->x;

    if (y < 0x20)
        y = 0x21;
    else if (y >= 0xE0)
        y = 0xDF;
    if (o->kind != 0x0E) {
        if (x < 0x20)
            x = 0x20;
        else if (!((x - 0x120) & 0x8000))
            x = 0x120;
    }
    return cells + (uint16_t)(y >> 3) * CELLS_W + (x >> 3);
}

/* n columns of blocks from the map, to the cells from column `to` on */
static void columns(uint16_t from, uint8_t to, uint8_t n)
{
    const uint8_t *m = LEV(0x8A00 + (from >> 2) * 6), *b;
    uint8_t *c, r, y;

    for (; n; --n, to += 4)
        for (r = 0, c = cells + 4 * CELLS_W + to; r != 6; ++r)
            for (y = 0, b = LEV(0x7600 + ((uint16_t)*m++ << 4)); y != 4; ++y, c += CELLS_W, b += 4) {
                c[0] = b[0]; c[1] = b[1]; c[2] = b[2]; c[3] = b[3];
            }
}

static void put_cells(uint8_t *c, uint8_t v1, uint8_t v2)
{
    c[1] = v1;
    c[2] = v2;
    if (changes != sizeof changed / sizeof *changed)
        changed[changes++] = c + 1 - cells;
    events |= EV_CELLS;
}

/* ---- things come ---- */

static thing_t *free_thing(void)
{
    thing_t *o = things + FIRST_OTHER;

    for (; o != things + THINGS; ++o)
        if (!(o->flags & F_ON))
            return o;
    return 0;
}

static void make(thing_t *o, uint8_t n)
{
    const uint8_t *r = LEV(0xB3B7 + (uint16_t)n * 26);

    o->frame = 0;
    o->pause = 0;
    o->pic = word_at(r);
    o->colour = r[2];
    o->anim = r[3];
    o->flags = r[4];
    o->w = r[5];
    o->h = r[6];
    o->hp = r[7];
    if (r[8])
        o->flags |= F_ASLEEP | F_STILL_X | F_STILL_Y;
    o->score = r[9];
    o->opt = r[10];
    o->kind = r[11];
    if (!o->kind && st.shop == SHOP_IN) {
        o->flags = 0;
        o->dir = LEFT;
        return;
    }
    o->shoot = r[12];
    o->a = r[13];
    o->b = r[14];
    o->back = r[15];
    o->now = r[16];
    o->dx = r[17];
    o->dy = r[18];
    o->sub = r[20];
    o->move = r[21];
    o->zx = r[22];
    o->zy = r[23];
    o->zw = r[24];
    o->zh = r[25];
    o->dir = t.dirs[r[19]];
    o->y -= o->h;
    if (o->kind == 0x0E) {
        o->x += 4;
        o->y &= 0xF8;
        return;
    }
    if (o->kind == 1) {
        o->y += 6;
        return;
    }
    if (o->kind == 0xA3) {
        o->flags = 0;
        return;
    }
    if (st.boss)
        return;
    switch (o->kind) {
    case 0x35:
        if (st.pos < 0x5D4) {
            o->flags = 0;
            return;
        }
    case 0x5E: case 0x8A: case 0xBF: case 0xED:
        st.boss = 1;
        st.boss_hp = 60;
    }
}

static void bring(uint16_t dx, const uint8_t *r)
{
    thing_t *o = free_thing();
    uint8_t n = r[1];

    if (!o)
        return;
    o->x = dx * 8 + 0x20;
    o->y = (uint8_t)(r[0] << 3) + 0x20;
    if (n >= 10)
        n -= t.sub[st.level];
    make(o, n);
}

/* The list of things is in the order of the columns. */
static void bring_all(uint16_t from, uint8_t view)
{
    for (;; from += 4) {
        const uint8_t *r = LEV(from);
        uint16_t c = (uint16_t)r[0] << 8 | r[1];

        if (c < st.pos)
            continue;
        c -= st.pos;
        if (c >= view)
            break;
        bring(c, r + 2);
    }
    st.next_thing = from;
}

static void bring_next(void)
{
    thing_t *o;

    bring_all(st.next_thing, 0x28);
    for (o = things + FIRST_OTHER; o != things + THINGS; ++o)
        if (o->flags & F_ON) {
            if (o->x >= 0x120)
                o->flags |= F_ASLEEP;
            else if (!o->zw)
                o->flags &= ~F_ASLEEP;
        }
}

static void clear_others(void)
{
    uint8_t i;

    for (i = 1; i != THINGS; ++i)
        things[i].flags = 0;
}

static void place(uint16_t from, uint16_t to)
{
    st.pos = from;
    st.limit = to - 0x20;
    bring_all(0x8600, 0x20);
    columns(from, 4, 10);
    events |= EV_PLACE;
}

/* ---- energy, score ---- */

static void add_energy(uint8_t n)
{
    n += st.energy;
    st.energy = n >= st.energy_max ? st.energy_max : n;
    events |= EV_PANEL;
}

static void add_score(const uint8_t *d)
{
    uint32_t v = 0;
    uint8_t i;

    for (i = 0; i != 5; ++i)
        v = v * 10 + d[i];
    st.score += v;
    if (st.score >= 1000000UL)
        st.score -= 1000000UL;
    events |= EV_SCORE;
}

/* There are entries 0 to 7. One thing of Iceland asks for the 8th, where the
 * original has code, and its score is broken from then on. Here it gets the last. */
static void reward(uint8_t n)
{
    if (n)
        add_score(t.score + (n < 7 ? n : 7) * 5);
}

static void lose_energy(uint8_t n)
{
    if (st.energy < n) {
        st.dead = 0xFF;
        st.energy = 0;
    } else
        st.energy -= n;
    player.flash = 7;
    events |= EV_PANEL;
}

static void hurt_player(void)
{
    if (player.flash)
        return;
    lose_energy(1);
    sound(12);
}

/* ---- does it touch ---- */

static uint8_t touch(const thing_t *a, const thing_t *b)
{
    uint16_t x = b->x;
    uint8_t w = b->w;

    if (!(b->flags & F_ON) || (uint8_t)(a->y + a->h) < b->y || (uint8_t)(b->y + b->h) < a->y)
        return 0;
    if (b->kind == 0x0E) {
        LOW(x, 6);
        w -= 12;
    }
    return (uint16_t)(a->x + a->w) >= x && (uint16_t)(x + w) >= a->x;
}

static uint8_t in_view(const thing_t *o, uint16_t edge)
{
    if (o->y >= 0xE0 || (uint8_t)(o->y + o->h) < 0x20 || (uint16_t)(o->x + o->w) < 0x20)
        return 0;
    return o->x < edge;
}

static void smoke(thing_t *o)
{
    o->frame = 0;
    o->anim = SMOKE;
    o->colour = 0x47;
}

static void grow(thing_t *o)
{
    o->x -= 4;
    o->y -= 2;
    o->flags |= F_BIG;
}

static void destroy(thing_t *o)
{
    if (o->opt & 0x10) {        /* it leaves a coin */
        if (o->flags & F_BIG) {
            o->flags &= ~F_BIG;
            o->x += 4;
            o->y += 4;
        }
        o->pic = PIC_COIN;
        o->anim = 0;
        o->move = 6;
        o->kind = 6;
        o->dir = o->a = 0;
        o->hp = HP_NEVER;
        o->colour = 0x46;
        o->flags &= ~(F_ASLEEP | F_STILL_X | F_STILL_Y);
        return;
    }
    if (!(o->flags & F_BIG))
        grow(o);
    smoke(o);
    sound(6);
}

/* ---- the shot ---- */

static uint8_t reach_touch(const thing_t *o)
{
    const uint8_t *r = t.reach + (uint8_t)(st.gun - 1) * 3;
    uint16_t x = shot.x;
    uint8_t hit;

    shot.x += r[0];
    shot.w = r[1];
    shot.h = r[2];
    hit = touch(&shot, o);
    shot.x = x;
    return hit;
}

static uint8_t hit_one(thing_t *o)
{
    uint8_t n, i;

    if (!o->kind || !(o->flags & F_ON) || o->hp == HP_NEVER || o->flash)
        return 0;
    if (!st.special) {
        if (o->anim == SMOKE) {
            shot.flags &= ~F_ON;
            return 1;
        }
        if (!reach_touch(o))
            return 0;
        shot.flags |= F_ON;
    } else if (st.special == SP_BOMB) {
        if (!(shot.flags & F_BIG)) {
            shot.x += 4;
            n = touch(&shot, o);
            shot.x -= 4;
            return n;
        }
        if (!reach_touch(o))
            return 0;
    } else if (!touch(&shot, o))
        return 0;
    if (o->anim == SMOKE || o->hp == HP_WALL)
        return 0;
    n = t.hurt[st.special * 3 + st.gun - 1];
    if (st.boss) {
        if (st.boss_safe)
            return 1;
        i = st.boss_hp + n;
        if (i < n) {
            st.boss_hp = i;
            sound(3);
            for (i = 2; i != 6; ++i)
                if (things[i].flags & F_BIG)
                    things[i].flash = 4;
        } else {
            for (i = 2; i != 6; ++i)
                if ((things[i].flags & (F_ON | F_BIG)) == (F_ON | F_BIG))
                    smoke(things + i);
            st.boss_dead = 0xFF;
            reward(7);
            st.won[st.level] = 1;
            sound(6);
        }
        return 1;
    }
    i = n + o->hp;
    if (i && i < n) {
        o->hp = i;
        o->flash = 4;
        sound(3);
    } else
        destroy(o);
    return 1;
}

static uint8_t hit(void)
{
    uint8_t i;

    for (i = FIRST_OTHER; i != THINGS; ++i)
        if (hit_one(things + i))
            return 1;
    return 0;
}

static void shot_end(void)
{
    shot.flags = 0;
    st.firing = st.blast = st.home_wait = 0;
}

static void shot_at(int8_t right, int8_t left)
{
    shot.x = player.x + (player.dir & RIGHT ? right : left);
    shot.y = player.y;
}

static void beam(const uint8_t *r, int8_t right, int8_t left, uint8_t colour)
{
    r += (uint8_t)(st.gun - 1) * 5;
    shot_at(right, left);
    shot.pic = word_at(r);
    shot.w = r[2];
    shot.h = r[3];
    shot.y += r[4];
    shot.flags = F_ON;
    shot.colour = colour;
    shot.dx = 8;
    shot.anim = 0;
    shot.dir = st.knock_dir = player.dir & (LEFT | RIGHT);
    st.knock = 4;
}

static void fire(void)
{
    if (st.state >= ST_FALL || !(controls & FIRE))
        return;
    switch (st.special) {
    case SP_KICK:
        sound(4);
        player.pic = PIC_KICK;
        shot.flags = F_BIG;
        shot.colour = 0x47;
        shot.dir = 1;
        shot.dx = 0;
        shot.anim = 0;
        shot_at(16, -16);
        shot.pic = word_at(t.kick + (uint8_t)(st.gun - 1) * 2);
        st.firing = 1;
        st.hold = 3;
        break;
    case SP_BOMB:
        sound(4);
        player.pic = PIC_THROW;
        shot.pic = PIC_BOMB;
        shot.flags = F_ON;
        shot.colour = 0x45;
        shot.anim = 0;
        shot.w = shot.h = 8;
        shot_at(8, -6);
        shot.y -= 4;
        shot.dx = 4;
        shot.dir = player.dir & (LEFT | RIGHT);
        st.throw_at = 0;
        st.firing = 2;
        st.hold = 3;
        break;
    case SP_POWER:
        sound(10);
        beam(t.power, 24, -16, 0x47);
        shot.dy = 8;
        st.firing = 3;
        st.home_wait = 1;
        break;
    default:
        sound(8);
        beam(t.laser, 16, -6, 0x45);
        st.firing = 4;
    }
    hit();
}

static void blast(void)
{
    const uint8_t *r = t.blast + (st.blast_gun << 3);
    uint8_t i = ++st.blast >> 1;

    if (i)
        --i;
    i = r[i];
    if (i == 0xFF) {
        shot_end();
        return;
    }
    shot.pic = word_at(t.blast_pic + (i << 1));
    shot.colour = 0x47;
    hit();
}

/* The shot of the best power gun turns to the first thing that it can hit. A
 * thing to the left of the screen ends the search, and the shot flies on: a
 * fault of the original. */
static void home(void)
{
    thing_t *o = things + FIRST_OTHER;
    uint16_t d;
    uint8_t from, to, v;

    if (st.home_wait) {
        --st.home_wait;
        return;
    }
    for (;; ++o) {
        if (o == things + THINGS) {
            shot.dir &= LEFT | RIGHT;
            return;
        }
        if ((o->flags & F_ON) && !(o->flags & F_GONE) && o->anim != SMOKE && o->hp < HP_NEVER) {
            if (o->x >= 0x20)
                break;
            o = things + THINGS - 1;
        }
    }
    from = t.turn_of[shot.dir];
    d = shot.x - o->x;
    if (d & 0x8000) {
        d = ((uint16_t)(uint8_t)-(uint8_t)(d >> 8) << 8 | (uint8_t)-(uint8_t)d) + 1;
        shot.dir = RIGHT;
    } else
        shot.dir = LEFT;
    if (d < 4)
        shot.dir = 0;
    v = shot.y - o->y;
    if (v & 0x80) {
        v = -v;
        shot.dir |= DOWN;
    } else
        shot.dir |= UP;
    if (v < 4)
        shot.dir &= ~(UP | DOWN);
    to = t.turn_of[shot.dir];
    if (from != to)
        shot.dir = t.turn_to[(from + (((to - from) & 7) < ((from - to) & 7) ? 1 : -1)) & 7];
    st.home_wait = 1;
}

static void shot_on(void)
{
    uint8_t v;

    if (st.firing == 1) {
        if (st.hold) {
            --st.hold;
            player.pic = PIC_KICK;
            return;
        }
        if (!st.state)
            player.pic = PIC_STAND;
        st.firing = 0;
        shot.flags = 0;
        return;
    }
    if (st.firing == 2) {
        if (st.hold) {
            --st.hold;
            player.pic = PIC_THROW;
        }
        if (st.blast) {
            blast();
            return;
        }
        if (!hit()) {
            v = t.throws[st.throw_at];
            if (v != 0x80) {
                ++st.throw_at;
                shot.dy = v;
            }
            shot.y += shot.dy;
            if (!in_view(&shot, 0x120)) {
                shot_end();
                return;
            }
            shot.x += 4;
            v = KIND(*cell(&shot));
            shot.x -= 4;
            if (v < 2)
                return;
        }
        sound(6);
        shot.x -= 4;
        shot.y -= 8;
        shot.dir = 0;
        shot.flags |= F_BIG;
        st.blast = 0;
        st.blast_gun = st.gun - 1;
        blast();
        return;
    }
    if (!in_view(&shot, 0x120)) {
        shot_end();
        return;
    }
    shot.x += 4;
    shot.y += 8;
    v = KIND(*cell(&shot));
    shot.x -= 4;
    shot.y -= 8;
    if (v >= 2 || hit()) {
        shot_end();
        return;
    }
    if (st.firing == 3 && st.gun == 3)
        home();
}

static void weapon(void)
{
    if (st.stun || st.shop)
        return;
    if (st.special) {
        if (st.special_time)
            --st.special_time;
        else if (!st.firing) {
            st.special = 0;
            return;
        }
    }
    if (st.firing)
        shot_on();
    else
        fire();
}

/* ---- the player ---- */

static uint16_t pose(uint16_t plain, uint16_t gun)
{
    return st.special < 2 ? plain : gun;
}

static void probe(void)
{
    uint8_t *c;

    player.x += 4;
    c = cell(&player);
    st.l0 = c[0]; st.l1 = c[CELLS_W]; st.l2 = c[2 * CELLS_W]; st.l3 = c[3 * CELLS_W];
    player.x += 12;
    c = cell(&player);
    st.r0 = c[0]; st.r1 = c[CELLS_W]; st.r2 = c[2 * CELLS_W]; st.r3 = c[3 * CELLS_W];
    player.x -= 10;
    player.y += 21;
    c = cell(&player);
    st.f1 = c[0]; st.f2 = c[1];
    player.x += 6;
    player.y -= 8;
    c = cell(&player);
    st.c0 = c[0]; st.c1 = c[CELLS_W];
    player.x -= 12;
    player.y -= 13;
    if ((player.y & 7) == 3)
        st.l3 = st.r3 = 0;
}

static void feet(void)
{
    uint8_t *c;

    player.x += 6;
    player.y += 24;
    c = cell(&player);
    st.f1 = c[0]; st.f2 = c[1];
    player.x -= 6;
    player.y -= 24;
}

static void head(void)
{
    uint8_t *c;

    LOW(player.x, 6);
    --player.y;
    c = cell(&player);
    st.h1 = c[0]; st.h2 = c[1];
    LOW(player.x, -6);
    ++player.y;
}

static uint8_t side(uint8_t a, uint8_t b, uint8_t c, uint8_t d)
{
    uint8_t k = 4;

    if (st.state == ST_CLIMB) {
        k = 3;
        if (KIND(d) >= 3)
            return 1;
    }
    if (KIND(a) >= k || KIND(b) >= k || KIND(c) >= k)
        return 1;
    return st.state == ST_JUMP && !(st.rise & 0x80) && KIND(st.r3) >= 4;
}

static uint8_t wall_left(void)
{
    return player.x < 0x20 || side(st.l0, st.l1, st.l2, st.l3);
}

static uint8_t wall_right(void)
{
    return player.x >= 0xFC || side(st.r0, st.r1, st.r2, st.r3);
}

static void turn(uint8_t d)
{
    player.dir = (player.dir & ~(LEFT | RIGHT)) | d;
}

static uint8_t ground(uint8_t kind)
{
    return KIND(st.f1) == kind || KIND(st.f2) == kind;
}

static uint8_t standing(void)
{
    return KIND(st.f1) >= 2 || KIND(st.f2) >= 2;
}

static uint8_t ladder(uint8_t c)
{
    c = KIND(c);
    return c == 1 || c == 2;
}

static void stop(void)
{
    st.state = ST_STAND;
    st.rate = 0;
    player.y = (player.y & 0xF8) | 3;
    player.dx = 0;
    player.pic = pose(PIC_STAND, PIC_STAND_GUN);
}

static void go_dx(void)
{
    if (!player.dx)
        return;
    if (player.dir & RIGHT) {
        if (!wall_right())
            LOW(player.x, player.dx);
    } else if (!wall_left())
        LOW(player.x, -player.dx);
}

static void steer(void)
{
    uint8_t d = controls & (LEFT | RIGHT);

    if (d) {
        turn(d);
        player.dx = 2;
    }
}

static void climbing(void);

static void climb(void)
{
    if (st.stun)
        return;
    st.state = ST_CLIMB;
    st.hold = 0;
    player.pic = pose(PIC_CLIMB, PIC_CLIMB_GUN);
    st.rate = 0;
    climbing();
}

static void falling(void)
{
    uint16_t from, to;

    if ((controls & UP) && ladder(st.c0)) {
        climb();
        return;
    }
    from = player.x;
    go_dx();
    to = player.x;
    player.x = from;
    player.y += 4;
    feet();
    player.x = to;
    if (standing()) {
        stop();
        return;
    }
    if (controls & LEFT) {
        player.dx = 2;
        turn(LEFT);
    } else if (controls & RIGHT) {
        player.dx = 2;
        turn(RIGHT);
    } else
        player.dx = 0;
}

static void fall(void)
{
    st.stun = 0;
    st.state = ST_FALL;
    st.rate = 0;
    steer();
    player.pic = pose(PIC_FALL, PIC_FALL_GUN);
    falling();
}

static void climb_step(void)
{
    st.count = (st.count + 1) & 3;
    if (!st.count)
        player.dir ^= LEFT | RIGHT;
}

static uint8_t off_ladder(void)
{
    if (KIND(st.c0) || KIND(st.c1))
        return 0;
    fall();
    return 1;
}

static void climbing(void)
{
    if (controls & UP) {
        if (off_ladder())
            return;
        head();
        if (KIND(st.h1) < 4 && KIND(st.h2) < 4) {
            climb_step();
            player.y -= 2;
        }
    }
    if (controls & DOWN) {
        if (off_ladder())
            return;
        climb_step();
        player.y += 2;
    }
    player.y |= 1;
    if ((player.y & 7) == 3) {
        LOW(player.x, 12);
        player.y += 21;
        st.c1 = *cell(&player);
        LOW(player.x, -12);
        player.y -= 21;
        if (KIND(st.c1) >= 2) {
            stop();
            return;
        }
    }
    if (controls & LEFT) {
        if (off_ladder())
            return;
        if (!wall_left()) {
            climb_step();
            LOW(player.x, -2);
        }
    }
    if (controls & RIGHT) {
        if (off_ladder())
            return;
        if (!wall_right()) {
            climb_step();
            LOW(player.x, 2);
        }
    }
}

static void jumping(void)
{
    uint8_t v;

    player.pic = pose(PIC_JUMP, PIC_JUMP_GUN);
    if ((controls & UP) && ladder(st.c0)) {
        climb();
        return;
    }
    go_dx();
    v = st.rise = t.jump[st.jump];
    if (v == 0x7F) {
        fall();
        return;
    }
    player.y += v;
    ++st.jump;
    if (v & 0x80) {
        head();
        if (KIND(st.h1) >= 4 || KIND(st.h2) >= 4)
            player.y = (player.y - v) & 0xF8;
    } else {
        feet();
        if (standing())
            stop();
    }
}

static void jump(void)
{
    st.jump = 3;
    st.rate = 0;
    player.pic = pose(PIC_JUMP, PIC_JUMP_GUN);
}

static void walk(uint8_t d)
{
    st.state = ST_WALK;
    st.rate = 2;
    st.count = 0;
    player.frame = 0;
    turn(d);
}

static void on_foot(void)
{
    if (controls & UP) {
        if (ladder(st.c0))
            climb();
        else if (!st.stun) {
            st.on_lift = 0;
            st.state = ST_JUMP;
            steer();
            jump();
            sound(5);
            jumping();
        }
        return;
    }
    if ((controls & DOWN) && KIND(st.c1) == 2) {
        climb();
        return;
    }
    if (controls & LEFT) {
        walk(LEFT);
        return;
    }
    if (controls & RIGHT) {
        walk(RIGHT);
        return;
    }
    if (st.on_lift)
        return;
    if (!standing()) {
        fall();
        return;
    }
    if (ground(7)) {            /* ice */
        if (player.dir & RIGHT ? wall_right() : wall_left()) {
            stop();
            return;
        }
        LOW(player.x, player.dir & RIGHT ? 2 : -2);
        player.pic = pose(PIC_SLIDE, PIC_SLIDE_GUN);
        return;
    }
    if (KIND(st.f1) < 5 && KIND(st.f2) < 5)
        stop();
}

static void walking(void)
{
    uint8_t right;

    if (!st.on_lift && !standing()) {
        fall();
        return;
    }
    if (controls & UP) {
        stop();
        return;
    }
    if ((controls & DOWN) && KIND(st.c1) == 2) {
        climb();
        return;
    }
    right = player.dir & RIGHT;
    if (right ? wall_right() : wall_left()) {
        stop();
        return;
    }
    if (ground(8)) {            /* mud */
        LOW(player.x, right ? 1 : -1);
        st.rate = 4;
    } else {
        LOW(player.x, right ? 2 : -2);
        st.rate = 2;
        st.count &= 1;
    }
    if (!(controls & (right ? RIGHT : LEFT)))
        stop();
    else if (ground(7)) {
        st.rate = 1;
        st.count = 0;
    }
}

static void drift(uint8_t right)
{
    if (!(right ? wall_right() : wall_left()))
        LOW(player.x, right ? 1 : -1);
}

static void step_picture(void)
{
    if (st.stun) {
        --st.stun;
        player.pic = PIC_STUN2;
        if (st.rate && !(++player.frame & 2))
            player.pic = PIC_STUN1;
        return;
    }
    if (!st.rate || ++st.count != st.rate)
        return;
    st.count = 0;
    if (++player.frame >= 6)
        player.frame = 0;
    player.pic = word_at(t.walk + (player.frame + (st.special < 2 ? 0 : 6)) * 2);
}

static void move_player(void)
{
    uint8_t k;

    probe();
    switch (st.state) {
    case ST_STAND: on_foot(); break;
    case ST_WALK: walking(); break;
    case ST_JUMP: jumping(); break;
    case ST_FALL: falling(); break;
    default: climbing();
    }
    if (st.state < ST_JUMP) {
        if (st.knock) {
            --st.knock;
            drift(st.knock_dir != RIGHT);
        } else {
            k = KIND(st.f1);
            if (k != 5 && k != 6)
                k = KIND(st.f2);
            if (k == 5 || k == 6)
                drift(k == 6);
            else if (ground(9)) {
                hurt_player();
                st.state = ST_JUMP;
                steer();
                jump();
            }
        }
    }
    st.scroll = st.limit > st.pos && player.x >= 0xC8;
    step_picture();
}

/* ---- lifts ---- */

static uint8_t stands_on(const thing_t *o)
{
    uint8_t d;

    if (!(o->flags & F_ON) || !(o->opt & 1))
        return 0;
    d = player.y + player.h - o->y;
    if (d & 0x80)
        d = -d;
    return d < 5 && (uint16_t)(player.x + 20) >= o->x && (uint16_t)(o->x + o->w) >= (uint16_t)(player.x + 4);
}

static void lifts(void)
{
    thing_t *o;
    uint8_t d;

    if (!st.on_lift) {
        if (st.state != ST_FALL && (st.state != ST_JUMP || (st.rise & 0x80)))
            return;
        for (d = FIRST_OTHER; !stands_on(things + d);)
            if (++d == THINGS)
                return;
        st.state = ST_STAND;
        st.rate = 0;
        player.dx = 0;
        st.on_lift = 1;
        st.lift = d;
    }
    o = things + st.lift;
    if (!stands_on(o)) {
        st.on_lift = 0;
        return;
    }
    player.pic = pose(PIC_STAND, PIC_STAND_GUN);
    player.y = o->y - player.h;
    d = o->move == 3 ? o->dir : o->now;
    if (d & RIGHT) {
        if (!wall_right())
            player.x += o->dx;
    } else if ((d & LEFT) && !wall_left())
        player.x += 0xFF00 | (uint8_t)-o->dx;
}

/* ---- what the player touches ---- */

static void take(uint8_t kind)
{
    switch (kind) {
    case 4:
        if (st.gun != 3)
            ++st.gun;
        break;
    case 7:
        st.energy_max += 4;
        if (st.energy_max >= 34)
            st.energy_max = 34;
    case 5:
        add_energy(4);
        break;
    case 8:
        st.life = 0xFF;
        break;
    default:
        if (kind < 4) {
            st.special = kind;
            st.special_time = 750;
        }
    }
    events |= EV_PANEL;
}

static void touches(void)
{
    thing_t *o = things + FIRST_OTHER;
    uint8_t k;

    if (st.shop)
        return;
    player.x += 4;
    while (!touch(&player, o))
        if (++o == things + THINGS) {
            player.x -= 4;
            return;
        }
    player.x -= 4;
    k = o->kind;
    if (!k)
        return;
    if (k < 4) {
        if (st.firing)
            return;
        sound(13);
    } else if (k < 9)
        sound(11);
    else if (k == 9) {
        if (controls & DOWN) {
            o->flags = 0;
            st.shop = SHOP_ENTER;
        }
        return;
    } else if (k < 14) {
        o->flags = 0;
        reward(o->score);
        return;
    } else {
        if (k == 14) {
            if ((o->dir & UP) || st.stun)
                return;
            if (st.state >= ST_JUMP) {
                if (st.state != ST_JUMP)
                    return;
                fall();
                if (st.state)
                    return;
            }
            st.stun = 50;
        }
        if (o->anim != SMOKE && !(o->opt & 1) && o->hp != HP_NEVER)
            hurt_player();
        return;
    }
    o->flags = 0;
    if (k == 6) {
        st.money += 25;
        events |= EV_PANEL;
    } else
        take(k);
}

/* ---- the others move ---- */

static void sense(thing_t *o)
{
    uint8_t *c;
    uint8_t left = o->dir & LEFT, step;

    if (!(o->flags & F_BIG)) {
        o->x += 8;
        c = cell(o);
        o->x -= 8;
        st.up = KIND(c[0]);
        st.below = KIND(c[2 * CELLS_W]);
        c = cell(o) + CELLS_W;
        st.left = KIND(c[0]);
        st.right = KIND(c[2]);
        st.foot_l = KIND(c[CELLS_W]);
        st.foot_r = KIND(c[CELLS_W + 2]);
        return;
    }
    o->x += 12;
    c = cell(o);
    o->x -= 12;
    if (!left)
        --c;
    st.up = KIND(c[0]);
    c += 3 * CELLS_W;
    st.below = KIND(c[0]);
    if (left)
        ++c;
    st.below |= KIND(c[0]);
    c = cell(o);
    if (o->kind != 0x82)
        c += 2 * CELLS_W;
    st.left = KIND(c[0]);
    st.right = KIND(c[3]);
    step = CELLS_W;
    if (o->kind == 0x11 || o->kind == 0x12)
        step += 85;
    st.foot_l = KIND(c[step]);
    st.foot_r = KIND(c[step + 3]);
}

static void leave(thing_t *o)
{
    if (!in_view(o, 0x160))
        o->flags = 0;
}

static void path(thing_t *o)
{
    const uint8_t *way, *ways;
    uint8_t n = 0, d = 0, v, i;

    if (o->flags & F_ASLEEP)
        return;
    way = LEV(word_at(LEV(0xB373 + ((uint16_t)o->a << 1))));
    ways = LEV(word_at(LEV(0xB395 + ((uint16_t)o->a << 1))));
    for (;;) {
        i = o->b;
        v = way[i];
        if (v == 0xFF) {
            n = way[i - 1];
            d = ways[(uint8_t)(i - 1)];
            if (!i)
                d = *(ways + i - 1);
            --o->b;
        } else if (v == 0xFE) {
            o->b = 0;
            continue;
        } else if (v == 0xFD)
            --o->b;
        else if (v == 0xFC) {
            o->back = 0xFF;
            --o->b;
            continue;
        } else {
            n = v;
            d = ways[i];
        }
        break;
    }
    d = t.dirs[d];
    if (o->back) {
        if (d & (LEFT | RIGHT))
            d ^= LEFT | RIGHT;
        if (d & (UP | DOWN))
            d ^= UP | DOWN;
    }
    o->now = d;
    if (o->opt & 1)
        o->dx = n;
    if (d & DOWN)
        o->y += n;
    else if (d & UP)
        o->y -= n;
    if (d & RIGHT)
        o->x += n;
    else if (d & LEFT)
        o->x -= n;
    if (!o->back)
        ++o->b;
    else if (--o->b & 0x80)
        o->b = o->back = 0;
    leave(o);
}

static void change_mind(thing_t *o, uint8_t a)
{
    if (!(o->opt & 0x20) || rnd(a) >= 8)
        return;
    if (o->a & 2)
        o->dir ^= LEFT | RIGHT;
    if (o->a & 1)
        o->dir ^= UP | DOWN;
}

static void rest(thing_t *o)
{
    uint8_t v;

    if (!(o->opt & 2))
        return;
    if (o->pause) {
        --o->pause;
        return;
    }
    v = rnd(0);
    if (v < 4)
        o->pause = rnd(v) & 31;
}

static void patrol(thing_t *o)
{
    uint8_t right, a;

    switch (o->sub) {
    case 0xFF:                  /* walks, and turns at a wall or an edge */
        change_mind(o, 0xFF);
        rest(o);
        sense(o);
        right = o->dir & RIGHT;
        if ((right ? st.right : st.left) >= 4 || (o->kind != 0x82 && !(right ? st.foot_r : st.foot_l))
            || (right ? (uint16_t)(o->x + o->w) >= 0x120 : o->x < 0x20))
            o->dir ^= LEFT | RIGHT;
        break;
    case 0xFE:                  /* walks, turns at a wall, and falls at an edge */
        o->dy = 8;
        sense(o);
        if (o->opt & 0x80) {
            if (st.below >= 2) {
                o->opt &= ~0x80;
                o->flags &= ~F_STILL_X;
                o->dir &= ~DOWN;
            }
            break;
        }
        change_mind(o, st.foot_r);
        rest(o);
        if ((o->dir & RIGHT ? st.right : st.left) >= 4)
            o->dir ^= LEFT | RIGHT;
        if (st.below < 2) {
            o->opt |= 0x80;
            o->flags |= F_STILL_X;
            o->dir |= DOWN;
        }
        break;
    case 0xFC:                  /* flies about */
        a = 0xFC;
        if (o->a & 1) {
            a = rnd(a);
            if (a < 10)
                a = o->dir ^= UP | DOWN;
        }
        if ((o->a & 2) && rnd(a) < 10)
            o->dir ^= LEFT | RIGHT;
        sense(o);
        if (o->dir & RIGHT) {
            if (st.right >= 2)
                o->dir ^= LEFT | RIGHT;
        } else if ((o->dir & LEFT) && st.left >= 2)
            o->dir ^= LEFT | RIGHT;
        if (o->dir & DOWN) {
            if (st.below >= 2)
                o->dir ^= UP | DOWN;
        } else if ((o->dir & UP) && st.up >= 2)
            o->dir ^= UP | DOWN;
        break;
    case 0xFB:                  /* there and back */
        if (o->a != o->b) {
            ++o->a;
            break;
        }
        o->a = 0;
        if (o->dir & (LEFT | RIGHT))
            o->dir ^= LEFT | RIGHT;
        if (o->dir & (UP | DOWN))
            o->dir ^= UP | DOWN;
    }
    leave(o);
}

static void hunt(thing_t *o)
{
    uint16_t d;
    uint8_t v;

    o->dx = o->dy = 2;
    o->flags &= ~(F_STILL_X | F_STILL_Y);
    if (!(o->sub & 1))
        o->flags |= F_STILL_Y;
    if (!(o->sub & 2))
        o->flags |= F_STILL_X;
    d = player.x + (player.w >> 1) - (o->x + (o->w >> 1));
    o->dir = RIGHT;
    if (d & 0x8000) {
        o->dir = LEFT;
        d = -d;
    }
    if ((d - o->dx) & 0x8000)
        o->flags |= F_STILL_X;
    v = player.y + (player.h >> 1) - (uint8_t)(o->y + (o->h >> 1));
    if (v & 0x80) {
        v = ~v;
        o->dir |= UP;
    } else
        o->dir |= DOWN;
    if (v < o->dy)
        o->flags |= F_STILL_Y;
    sense(o);
    if (((o->dir & RIGHT) && st.right >= 4) || ((o->dir & LEFT) && st.left >= 4))
        o->flags |= F_STILL_X;
    if (((o->dir & DOWN) && st.below >= 3) || ((o->dir & UP) && st.up >= 3))
        o->flags |= F_STILL_Y;
    leave(o);
}

static void coin(thing_t *o)
{
    uint8_t v = t.bounce[o->a];

    if (v == 0x7F) {
        --o->a;
        o->y += 8;
        sense(o);
        if (st.below >= 4) {
            o->y &= 0xF8;
            o->move = 0;
        }
    } else
        o->y += v;
    ++o->a;
    leave(o);
}

/* A block that comes down and goes up again. It is part of the map. */
static void press(thing_t *o)
{
    uint8_t *c;

    if (o->dx) {
        --o->dx;
        return;
    }
    if (!(o->dir & DOWN)) {
        if (!o->frame) {
            o->dir = DOWN;
            o->dy = 0;
            o->dx = 32;
            return;
        }
        --o->frame;
        if (!(o->y & 7))
            put_cells(cell(o), 0, 0);
    } else {
        ++o->frame;
        c = cell(o);
        put_cells(c, st.level == 3 ? 0xBC : 0xBD, st.level == 3 ? 0xBD : 0xBE);
        if (!(o->y & 7) && KIND(c[CELLS_W + 1])) {
            o->dir = UP;
            o->dy = 0;
            return;
        }
    }
    o->dy = t.fall[o->frame];
}

/* The line from the shooter to the player, one pixel at a time. */
static void aim(thing_t *o, uint8_t steps)
{
    uint16_t d;

    o->steps = steps;
    o->lx = o->x;
    o->ly = o->y;
    d = player.x + (uint8_t)((player.w >> 1) - 3) - o->lx;
    o->sx = 1;
    if (d & 0x8000) {
        o->sx = 0xFFFF;
        d = -d;
    }
    o->adx = d;
    d = (uint16_t)(uint8_t)((player.h >> 1) - 3 + player.y) - o->ly;
    o->sy = 1;
    o->err = 0;
    if (!d)
        o->err = 0xFFFF;
    else if (d & 0x8000) {
        o->sy = 0xFFFF;
        d = -d;
    }
    o->ady = d;
}

static void fly(thing_t *o)
{
    uint8_t n;

    if (o->anim == SMOKE)
        return;
    n = o->steps;
    if (o->ady >= o->adx)
        do {
            if (o->err & 0x80) {
                o->lx += o->sx;
                o->err += o->ady;
            }
            o->ly += o->sy;
            o->err -= o->adx;
        } while (--n);
    else
        do {
            if (!(o->err & 0x80)) {
                o->ly += o->sy;
                o->err -= o->adx;
            }
            o->lx += o->sx;
            o->err += o->ady;
        } while (--n);
    o->x = o->lx;
    o->y = (uint8_t)o->ly;
}

static void pellet(thing_t *o)
{
    if (o->shoot == 1)
        fly(o);
    if (touch(o, &player)) {
        o->flags = 0;
        if (!player.flash)
            lose_energy(o->hp);
        return;
    }
    if ((st.level || !st.boss) && KIND(*cell(o)) >= 4) {
        o->flags = 0;
        return;
    }
    if (!in_view(o, 0x120))
        o->flags = 0;
}

static void shoot(thing_t *o)
{
    thing_t *p;

    if (st.clock || o->move == 1 || !o->shoot)
        return;
    p = free_thing();
    if (!p)
        return;
    p->pic = PIC_PELLET;
    p->anim = 0;
    p->colour = 0x47;
    p->dir = 0;
    p->dx = 5;
    p->dy = 3;
    p->w = p->h = 6;
    p->hp = 1;
    p->flags = F_ON;
    p->kind = 0;
    p->move = 1;
    p->opt = 0;
    p->shoot = o->shoot;
    p->x = o->x + ((uint8_t)(o->w - 6) >> 1);
    p->y = o->y + ((uint8_t)(o->h - 6) >> 1);
    switch (o->shoot) {
    case 1: aim(p, 4); break;
    case 2: p->dir = o->dir & (LEFT | RIGHT); break;
    case 3: p->dir = UP; break;
    case 4: p->dir = DOWN;
    }
}

static void wake(thing_t *o)
{
    uint8_t y;
    uint16_t x;

    if (!o->zw)
        return;
    y = o->y - o->zy;
    if ((uint8_t)(y + o->zh) < player.y || (uint8_t)(player.y + player.h) < y)
        return;
    x = o->x - o->zx;
    if ((uint16_t)(player.x + player.w) < x || (uint16_t)(x + o->zw) < player.x)
        return;
    o->flags &= ~(F_ASLEEP | F_STILL_X | F_STILL_Y);
    o->zw = 0;
}

static void think(thing_t *o)
{
    if (!(o->flags & F_ON))
        return;
    shoot(o);
    if (o->move == 1) {
        pellet(o);
        return;
    }
    if (o->flags & F_ASLEEP)
        return;
    if (o->kind == 0x0E) {
        press(o);
        return;
    }
    if ((o->kind == 0x0F || o->kind == 0x10) && rnd(o->kind) < 2)
        smoke(o);
    switch (o->move) {
    case 0:
        o->flags |= F_STILL_X | F_STILL_Y;
        break;
    case 2:
        path(o);
        if (o->sub == 0xFE) {   /* falls, and lies there */
            sense(o);
            if (st.below < 4)
                break;
            o->move = 0;
            o->flags |= F_ASLEEP;
            if (o->kind == 0x6E) {
                o->pic = 0xA918;
                o->anim = 0;
            }
        } else if (o->sub == 0xFF) {    /* falls, and breaks */
            sense(o);
            if (st.below < 2)
                break;
            if (!(o->flags & F_BIG))
                grow(o);
            if (o->kind == 0x28)
                LOW(o->x, -8);
            smoke(o);
            sound(6);
        }
        break;
    case 4:
        path(o);
    case 3:
        patrol(o);
        break;
    case 5:
        hunt(o);
        break;
    case 6:
        coin(o);
    }
}

static void move(thing_t *o)
{
    if ((o->flags & (F_ON | F_ASLEEP)) != F_ON || o->pause)
        return;
    if (!(o->flags & F_STILL_X)) {
        if (o->dir & RIGHT)
            o->x += o->dx;
        else if (o->dir & LEFT)
            o->x += 0xFF00 | (uint8_t)-o->dx;
    }
    if (!(o->flags & F_STILL_Y)) {
        if (o->dir & UP)
            o->y -= o->dy;
        else if (o->dir & DOWN)
            o->y += o->dy;
    }
}

/* ---- the last monster of each level ---- */

static void boss_turn(uint8_t d)
{
    uint8_t i;

    for (i = 2; i != 6; ++i)
        things[i].dir ^= d;
}

static void boss_swap(thing_t *o)
{
    uint16_t p = o[0].pic;
    uint8_t s = o[0].shoot;

    o[0].pic = o[1].pic;
    o[1].pic = p;
    o[0].shoot = o[1].shoot;
    o[1].shoot = s;
}

static void boss_away(void)
{
    things[2].flags = 0;
    st.boss = 1;
}

static void boss(void)
{
    thing_t *o = things + 2;
    const uint8_t *r;
    uint8_t i;

    if (!st.boss)
        return;
    if (st.boss == 1) {
        if (st.boss_dead)
            return;
        for (i = 0; i != (st.level < 2 ? 4 : 2); ++i)
            make(o + i, boss_parts[st.level][i]);
        st.clock = 60;
        switch (st.level) {
        case 0:
            r = t.boss0 + ((rnd(1) & 3) << 1);
            for (i = 0; i != 4; ++i) {
                o[i].x = r[0];
                o[i].y = r[1];
            }
            st.clock = 0xFF;
            break;
        case 1:
            for (i = 0, r = t.boss1; i != 3; ++i, r += 2) {
                o[i + 1].x = o->x + r[0];
                o[i + 1].y = o->y + r[1];
            }
            break;
        case 2:
            r = t.boss2 + ((rnd(1) & 1) << 1);
            o[0].x = o[1].x = r[0];
            o[0].y = r[1];
            o[1].y = r[1] + 24;
            break;
        case 3:
            o[0].y = 0x60;
            o[1].x = o[0].x;
            o[1].y = 0x73;
            break;
        case 4:
            o[1].x = o[0].x;
            o[0].y = 0x92;
            o[1].y = 0xA7;
            st.clock = 200;
        }
        st.boss = 2;
        st.boss_safe = 0;
        return;
    }
    switch (st.level) {
    case 0:
        i = ++st.boss;
        if (i == 0x41) {
            o[2].pic = 0xB17C;
            st.boss_safe = 0xFF;
            st.clock = 2;
        } else if (i == 0x69)
            st.clock = 1;
        else if (i >= 0x96)
            boss_away();
        break;
    case 1:
        if (o->dir & UP ? o->y < 0x20 : o->y >= 0x98)
            boss_turn(UP | DOWN);
        if (o->dir & LEFT ? o->x < 0x20 : o->x >= 0xF0) {
            boss_turn(LEFT | RIGHT);
            boss_swap(o);
            boss_swap(o + 2);
        }
        break;
    case 2:
        if (st.boss_wait)
            --st.boss_wait;
        else {
            st.boss_wait = 80;
            boss_away();
        }
        break;
    case 3:
        if (o->dir & LEFT ? o->x < 0x20 : o->x >= 0x108)
            boss_turn(LEFT | RIGHT);
        break;
    case 4:
        i = st.boss_blink = (st.boss_blink + 1) & 7;
        o[0].flags &= ~F_MIRROR;
        o[1].flags &= ~F_MIRROR;
        if (i == 4 || i == 5) {
            o[0].flags |= F_MIRROR;
            o[1].flags |= F_MIRROR;
        }
    }
}

/* ---- ways to another part of the level ---- */

static void ways_out(void)
{
    uint8_t y = player.y, down;
    uint16_t c;
    const uint8_t *r;

    if (y < 0x0B)
        down = 0;
    else if (y >= 0xE0)
        down = 1;
    else
        return;
    c = ((uint16_t)((int16_t)(player.x - 0x16) >> 3) + st.pos);
    c = (uint16_t)((int16_t)c >> 2);
    for (r = LEV(0xB282); r[0] != down || word_at(r + 1) != c;) {
        r += 8;
        if (*r & 0x80)
            return;
    }
    if (down)
        player.y = 0x0C;
    else {
        player.y = 0xE0;
        st.jump = 0;
    }
    st.clock = 60;
    clear_others();
    player.x = (uint8_t)((r[7] << 5) + 0x20);
    place(word_at(r + 3) << 2, word_at(r + 5) << 2);
}

/* ---- the shop ---- */

static void shop_place(const uint8_t *r)
{
    clear_others();
    player.x = (uint8_t)((r[4] << 5) + 0x20);
    player.y = (uint8_t)((r[5] << 5) + 0x20);
    place(word_at(r), word_at(r + 2));
}

static void shop_enter(void)
{
    thing_t *o = things + FIRST_OTHER;

    if (!(st.shop & 0x80))
        return;
    shop_place(t.shop + st.level * 12);
    st.shop = SHOP_IN;
    bring_all(0x8600, 0x20);    /* the original asks twice */
    while (o->kind && o != things + THINGS - 1)
        ++o;
    o->x = (uint8_t)(player.x + 0x20);
    o->y = player.y + 11;
    o->pic = PIC_SHOP;
    o->colour = 0x47;
    o->dir = 0;
    o->w = 24;
    o->h = 21;
    o->kind = 9;
    o->flags = F_ON | F_BIG;
    o->hp = HP_NEVER;
    o->opt = o->shoot = o->move = 0;
}

static void shop(void)
{
    thing_t *o = things + FIRST_OTHER;

    if (st.shop != SHOP_IN)
        return;
    st.shop_item = 0;
    while (!touch(&player, o))
        if (++o == things + THINGS)
            return;
    if (!o->kind)
        return;
    st.shop_item = o->kind;
    st.shop_price = t.price[o->kind - 1];
    if (!(controls & FIRE))
        return;
    if (!st.shop_price) {
        shop_place(t.shop + st.level * 12 + 6);
        st.shop = SHOP_OUT;
        st.state = ST_STAND;
        st.shop_item = 0;
        return;
    }
    if (st.money < st.shop_price) {
        st.shop_poor = 1;
        return;
    }
    st.money -= st.shop_price;
    o->flags = 0;
    take(o->kind);
}

/* ---- the picture of each thing ---- */

static uint16_t picture(thing_t *o)
{
    uint16_t p = o->pic;
    uint8_t size = o->flags & F_BIG ? 126 : 64, f;

    if (o->kind == 0xFF || !o->anim)
        return p;
    if (o->anim == SMOKE) {
        o->flags |= F_ASLEEP | F_STILL_X | F_STILL_Y;
        p = word_at(t.smoke + o->frame * 2);
        if (++o->frame >= 7) {
            o->flags |= F_GONE;
            reward(o->score);
        }
        return p;
    }
    if (o->pause)
        return p;
    switch (o->anim) {
    case 0xFC:
        o->flags ^= F_MIRROR;
        return p;
    case 0xFD:                  /* the door of the shop comes up */
        if (!(o->flags & F_ASLEEP)) {
            o->colour = 0x47;
            o->pic = PIC_SHOP;
            o->kind = 9;
        }
        return p;
    case 0xFE:
        if (!o->now) {
            o->flags |= F_MIRROR;
            return rnd(0) & 0x80 ? p : p + size;
        }
        if (o->now & RIGHT)
            o->flags &= ~F_MIRROR;
        else
            o->flags |= F_MIRROR;
        return p + (uint16_t)size * 2;
    case 2:
        f = o->frame & 2 ? 1 : 0;
        break;
    case 3:
        f = (o->frame & 7) >> 1;
        if (f == 3)
            f = o->frame = 0;
        break;
    default:
        f = (o->frame & 6) >> 1;
        if (f == 3)
            f = 1;
    }
    ++o->frame;
    return p + (uint16_t)size * f;
}

static void show(uint8_t all)
{
    thing_t *o;
    uint8_t big;

    for (o = things; o != things + THINGS; ++o) {
        o->shown = 0;
        big = o->flags & F_BIG;
        if (!all && (o->x < (big ? 8 : 16) || o->x >= 0x120 || o->y >= 0xE0 || (uint8_t)(o->y + (big ? 21 : 16)) <= 0x20))
            continue;
        if (!(o->flags & F_ON))
            continue;
        if (o->flags & F_BLINK)
            o->flags &= ~F_BLINK;
        else
            o->shown = picture(o);
    }
}

static void scroll(void)
{
    thing_t *o;
    uint8_t *c, y;

    player.flags |= F_ON;
    show(1);
    for (o = things; o != things + THINGS; ++o) {
        o->x -= 64;
        if (o->x & 0x8000)
            o->flags = 0;
        if (o->move == 1)
            o->lx -= 64;
    }
    st.pos += 8;
    for (y = 4, c = cells + 4 * CELLS_W; y != 28; ++y, c += CELLS_W)
        memmove(c, c + 8, 36);
    columns(st.pos + 32, 36, 2);
    show(0);
    add_score(t.score);          /* new ground */
    st.scroll = 0;
    for (y = 0; y != changes; ++y)
        changed[y] -= 8;
    events |= EV_SCROLL;
    bring_next();
}

/* ---- a game, a level, a pass ---- */

void rules_new_game(void)
{
    uint16_t a = st.seed0, b = st.seed1, c = st.seed2;

    memset(&st, 0, sizeof st);
    st.seed0 = a;
    st.seed1 = b;
    st.seed2 = c;
    st.energy_max = 18;
}

void rules_level(void)
{
    const uint8_t *r = t.start + (st.level << 2);

    memset(things, 0, sizeof things);
    memset(cells, 0, sizeof cells);
    memcpy(cells + 28 * CELLS_W, under, sizeof under);
    cells[28 * CELLS_W + 1] = t.start[20];
    events = sound_asks = changes = 0;
    st.gun = 1;
    st.energy = st.energy_max;
    st.money = st.special = st.boss = st.shop = st.boss_dead = 0;
    st.on_lift = 0;
    st.bomb = 1;
    st.belt[0] = t.start[20];
    st.belt[1] = t.start[21];
    place((uint16_t)r[2] << 2, (uint16_t)r[3] << 2);
    player.x = r[0] * 32 + 0x20;
    player.y = r[1] * 32 + 0x28;
    player.pic = PIC_STAND;
    player.dir = RIGHT;
    player.flags = F_ON | F_BIG;
    player.w = 16;
    player.h = 21;
    player.colour = 0x47;
    player.kind = 0xFF;
    st.state = ST_STAND;
    st.rate = 0;
}

void rules_pass(void)
{
    uint8_t i;

    events = sound_asks = changes = 0;
    if (st.boss_dead) {
        for (i = 1; i != THINGS && !(things[i].flags & F_ON); ++i)
            ;
        if (i == THINGS) {
            events = EV_CLEARED;
            return;
        }
    }
    if (smart_key && st.bomb && !st.boss) {
        for (i = FIRST_OTHER; i != THINGS; ++i)
            if (!(things[i].opt & 8) && things[i].x < 0x120)
                destroy(things + i);
        st.bomb = 0;
    }
    for (i = 1; i != THINGS; ++i)
        if (things[i].flags & F_GONE)
            things[i].flags = 0;
    st.clock = st.clock ? st.clock - 1 : 60;
    for (i = FIRST_OTHER; i != THINGS; ++i) {
        wake(things + i);
        think(things + i);
    }
    for (i = 1; i != THINGS; ++i)
        move(things + i);
    bring_next();
    boss();
    ways_out();
    for (i = 0; i != THINGS; ++i)
        if (things[i].flash && !(--things[i].flash & 1))
            things[i].flags |= F_BLINK;
    touches();
    lifts();
    move_player();
    shop_enter();
    shop();
    weapon();
    show(0);
    if (st.scroll)
        scroll();
    if (st.dead) {
        st.dead = 0;
        if (st.life) {
            st.life = 0;
            add_energy(50);
        } else
            events |= EV_DEAD;
    }
}

#ifndef HOST
void *rules_entry(void *what)
{
    switch ((uint8_t)(uint16_t)what) {
    case RULES_NEW_GAME: rules_new_game(); break;
    case RULES_LEVEL: rules_level(); break;
    default: rules_pass();
    }
    return 0;
}
#endif
