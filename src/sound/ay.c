#include <stdint.h>
#include <string.h>

#include "ay.h"

uint8_t ay_data[AY_DATA_SIZE];
uint8_t ay_regs[14], ay_shape, ay_playing;

/* places in the data, less 0xC000 */
#define TUNES 0x4CB             /* for each tune three lists of patterns */
#define PATTERNS_LOW 0x520
#define PATTERNS_HIGH 0x53E
#define CHORDS 0x554            /* 8 bytes each */
#define SOUNDS 0x584            /* 10 bytes each */
#define EFFECTS 0x5D4           /* 13 bytes each: a sound, its pitch, its length */
#define PITCHES 0x697

/* a sound: what the volume and the pitch of a note do */
enum { S_RISE, S_DROP, S_HOLD, S_FADE, S_TOP, S_WAIT, S_TURN, S_BEND_LOW, S_BEND_HIGH, S_USES };
#define USES_TONE 1
#define USES_NOISE 2
#define USES_SHAPE 4
#define USES_EFFECT 0x80        /* the tune keeps off this channel */

enum { RISING, DROPPING, HOLDING, FADING };

typedef struct {
    const uint8_t *sound;
    uint16_t pitch, bent, bend;
    uint8_t level, left, wait, turn, stage, uses;
} voice_t;

typedef struct {
    const uint8_t *list, *start, *at, *sound, *chord;
    uint8_t repeat, up, over, left, on, note, chord_no, chord_of, chord_wait, chord_left, chord_new, chord_on;
    uint8_t sounds[8];
} track_t;

static voice_t voices[3];
static track_t tracks[3];
static uint8_t mixer = 0x3F, next_voice;

static const uint8_t both[3] = { 0x09, 0x12, 0x24 };

static const uint8_t *data_at(const uint8_t *p)
{
    return ay_data + (p[0] | (uint16_t)(p[1] & 0x3F) << 8);
}

static void quiet(void)
{
    uint8_t i;

    mixer = 0x3F;
    for (i = 0; i != 3; ++i)
        voices[i].level = voices[i].uses = 0;
    memset(ay_regs + 8, 0, 6);
    ay_regs[7] = 0x3F;
    ay_regs[11] = 1;
    ay_shape = 1;
}

static void start(uint8_t v, const uint8_t *s, uint16_t pitch, uint8_t length)
{
    voice_t *o = voices + v;
    uint8_t n = (s[S_TURN] & 0x7F) >> 1;

    o->sound = s;
    o->pitch = pitch;
    o->left = length;
    o->wait = s[S_WAIT];
    o->turn = n ? n : 1;
    o->bend = s[S_BEND_LOW] | (uint16_t)s[S_BEND_HIGH] << 8;
    o->bent = 0;
    o->uses = n = s[S_USES];
    mixer |= both[v];
    if (n & USES_TONE)
        mixer &= ~(both[v] & 0x07);
    if (n & USES_NOISE)
        mixer &= ~(both[v] & 0x38);
    if (n & USES_SHAPE) {
        ay_regs[13] = s[S_RISE];
        ay_regs[11] = s[S_TOP];
        ay_regs[12] = 0;
        ay_shape = 1;
        o->level = 0xFF;
    } else
        o->stage = RISING;
}

static void bend(voice_t *o)
{
    uint8_t n;

    if (o->wait) {
        if (o->wait == 0xFF || --o->wait)
            return;
    }
    o->bent += o->bend;
    if (--o->turn)
        return;
    n = o->sound[S_TURN];
    if (!n)
        return;
    if (n & 0x80)
        o->wait = 0xFF;
    else {
        o->turn = n;
        o->bend = -o->bend;
    }
}

static void voice_step(uint8_t v)
{
    voice_t *o = voices + v;
    const uint8_t *s = o->sound;
    uint8_t n;

    if ((mixer & both[v]) == both[v])
        return;
    if (o->left && o->left != 0xFF)
        --o->left;
    bend(o);
    if (o->uses & USES_SHAPE) {
        if (o->left)
            return;
    } else {
        switch (o->stage) {
        case RISING:
            n = o->level + s[S_RISE];
            if (n >= s[S_TOP]) {
                n = s[S_TOP];
                o->stage = DROPPING;
            }
            o->level = n;
            return;
        case DROPPING:
            n = o->level + s[S_DROP];
            if ((n & 0x80) || n < s[S_HOLD]) {
                n = s[S_HOLD];
                o->stage = HOLDING;
            }
            o->level = n;
            return;
        case HOLDING:
            if (!o->left)
                o->stage = FADING;
            return;
        default:
            n = o->level + s[S_FADE];
            if (!(n & 0x80)) {
                o->level = n;
                return;
            }
        }
    }
    o->level = 0;
    mixer |= both[v];
    o->uses &= ~USES_EFFECT;
}

static void voices_out(void)
{
    static uint8_t noise;
    uint8_t v, *r = ay_regs;
    uint16_t p;

    for (v = 0; v != 3; ++v) {
        voice_t *o = voices + v;

        p = o->pitch + o->bent;
        *r++ = (uint8_t)p;
        *r++ = p >> 8;
        if (o->uses & USES_NOISE)
            noise = (uint8_t)p;
        ay_regs[8 + v] = o->level >> 3;
    }
    ay_regs[6] = noise >> 3 | noise << 5;
    ay_regs[7] = mixer;
}

/* ---- the tune ---- */

static uint16_t pitch_of(uint8_t note)
{
    const uint8_t *p = ay_data + PITCHES + ((uint16_t)note << 1);

    return p[0] | (uint16_t)p[1] << 8;
}

/* The notes of a chord one after the other, on one channel. */
static void chord(track_t *t, uint8_t v)
{
    uint8_t n;

    if ((voices[v].uses & USES_EFFECT) || !t->chord_on)
        return;
    if (!t->chord_of) {
        t->chord_on = 0;
        return;
    }
    if (!t->chord_new) {
        if (--t->chord_wait)
            return;
        if (--t->chord_left) {
            n = *++t->chord;
            t->chord_wait = n & 7;
            voices[v].pitch = pitch_of((n >> 3) + t->note);
            return;
        }
    }
    t->chord = ay_data + CHORDS + ((uint16_t)t->chord_of << 3);
    n = *t->chord;
    if (!(n & 0x80) && !t->chord_new) {
        t->chord_left = 1;
        return;
    }
    t->chord_new = 0;
    t->chord_wait = (n >> 3) & 7;
    t->chord_left = (n & 7) + 1;
    voices[v].pitch = pitch_of(t->note);
}

static void command(track_t *t)
{
    uint8_t n = *t->at;

    if (n < 0x88)
        t->sound = ay_data + SOUNDS + t->sounds[n & 7];
    else if (n == 0xFF) {
        t->over = 0xFF;
        return;
    } else if (n < 0xC0)
        t->chord_no = n & 15;
    else if (n != 0xC2)
        t->at += 3;
    ++t->at;
}

/* The next pattern of the list. Returns 0 at the end of the tune. */
static uint8_t next_pattern(track_t *t)
{
    uint8_t n;

    if (--t->repeat) {
        t->at = t->start;
        t->over = 0;
        return 1;
    }
    t->repeat = 1;
    for (;;) {
        n = *t->list;
        if (n == 0xFF) {
            t->on = 0;
            return 0;
        }
        ++t->list;
        if (n < 0x80)
            break;
        if (n == 0xFE)
            t->up = *t->list++;
        else if (n < 0xC0)
            t->repeat = n & 31;
        else
            t->sounds[n & 7] = *t->list++;
    }
    t->over = 0;
    t->start = t->at = ay_data + (ay_data[PATTERNS_LOW + n] | (uint16_t)(ay_data[PATTERNS_HIGH + n] & 0x3F) << 8);
    return 1;
}

static void track_step(uint8_t v)
{
    track_t *t = tracks + v;
    uint8_t n;
    uint16_t p;

    chord(t, v);
    if (t->over && !next_pattern(t))
        return;
    if (--t->left) {
        if (*t->at & 0x80)
            command(t);
        return;
    }
    while ((n = *t->at) & 0x80) {
        command(t);
        if (t->over && !next_pattern(t))
            return;
    }
    ++t->at;
    if (n == 0x7F) {
        t->left = *t->at++;
        return;
    }
    if (n == 0x7E) {
        p = t->at[0] | (uint16_t)t->at[1] << 8;
        t->at += 2;
    } else {
        t->note = n + t->up + 12;
        p = pitch_of(t->note);
    }
    t->chord_on = t->chord_new = 1;
    t->chord_of = t->chord_no;  /* a new number is for the next note */
    t->left = *t->at++;
    if (!(voices[v].uses & USES_EFFECT))
        start(v, t->sound, p, t->left);
}

void ay_tune(uint8_t n)
{
    const uint8_t *p = ay_data + TUNES + n * 6;
    track_t *t;
    uint8_t i;

    quiet();
    for (t = tracks; t != tracks + 3; ++t, p += 2) {
        t->list = data_at(p);
        t->up = t->chord_no = 0;
        t->over = t->on = 0xFF;
        t->repeat = t->left = 1;
        t->sound = ay_data + SOUNDS;
        for (i = 0; i != 8; ++i)
            t->sounds[i] = i * 10;
    }
    ay_playing = 0xFF;
}

void ay_effect(uint8_t n)
{
    const uint8_t *p = ay_data + EFFECTS + n * 13;

    if (++next_voice >= 3)
        next_voice = 0;
    start(next_voice, p, p[10] | (uint16_t)p[11] << 8, p[12]);
    voices[next_voice].uses |= USES_EFFECT;
}

uint8_t ay_step(void)
{
    uint8_t v, sounds = 0;

    if ((mixer & 0x3F) != 0x3F) {
        for (v = 0; v != 3; ++v)
            voice_step(v);
        voices_out();
        sounds = 1;
    }
    if (ay_playing) {
        if (tracks[0].on | tracks[1].on | tracks[2].on)
            for (v = 0; v != 3; ++v)
                track_step(v);
        else
            ay_playing = (mixer & 0x3F) != 0x3F;
    }
    return sounds;
}
