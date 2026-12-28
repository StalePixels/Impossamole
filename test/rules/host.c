/* The rules as a library for rules.py. */
#include <stddef.h>
#include "../../src/rules/rules.h"
uint8_t memory[65536];
#define F(s, f) { #f, offsetof(s, f), sizeof(((s *)0)->f) }
typedef struct { const char *name; int at, size; } field_t;
const field_t thing_fields[] = {
    F(thing_t, x), F(thing_t, y), F(thing_t, pic), F(thing_t, flags), F(thing_t, frame), F(thing_t, anim), F(thing_t, kind),
    F(thing_t, colour), F(thing_t, w), F(thing_t, h), F(thing_t, hp), F(thing_t, score), F(thing_t, flash), F(thing_t, a),
    F(thing_t, b), F(thing_t, back), F(thing_t, now), F(thing_t, dx), F(thing_t, dy), F(thing_t, dir), F(thing_t, sub),
    F(thing_t, move), F(thing_t, opt), F(thing_t, zx), F(thing_t, zy), F(thing_t, zw), F(thing_t, zh), F(thing_t, pause),
    F(thing_t, shoot), F(thing_t, shown), { 0, 0, 0 } };
const field_t state_fields[] = {
    F(state_t, pos), F(state_t, limit), F(state_t, money), F(state_t, gun), F(state_t, energy), F(state_t, energy_max),
    F(state_t, level), F(state_t, life), F(state_t, on_lift), F(state_t, bomb), F(state_t, jump), F(state_t, state), F(state_t, knock),
    F(state_t, special_time), F(state_t, special), F(state_t, firing), F(state_t, rate), F(state_t, count), F(state_t, stun),
    F(state_t, shop), F(state_t, clock), F(state_t, boss), F(state_t, boss_hp), F(state_t, boss_safe), F(state_t, boss_dead),
    F(state_t, next_thing), F(state_t, seed0), F(state_t, seed1), F(state_t, seed2), F(state_t, score), F(state_t, won), { 0, 0, 0 } };
int thing_size(void) { return sizeof(thing_t); }
