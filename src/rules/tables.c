/* Main memory: the tables of the rules. */
#include <stdint.h>
#include <string.h>

#include "rules.h"
#include "reach.h"
#include "tables.h"

tables_t t;

const uint8_t boss_parts[5][4] = {
    { 54, 52, 53, 51 }, { 50, 51, 52, 53 }, { 43, 44 }, { 55, 56 }, { 56, 57 }
};

uint8_t under[4 * CELLS_W];


static const struct { uint16_t from; uint8_t n; } parts[] = {
    { 0xD6F1, 24 }, { 0xDF2B, 22 }, { 0xDF41, 6 }, { 0xDF47, 24 }, { 0xDF5F, 8 }, { 0xDF76, 15 }, { 0xDF67, 15 },
    { 0xE309, 8 }, { 0xE311, 11 }, { 0xE401, 24 }, { 0xE4EE, 14 }, { 0xE85F, 60 }, { 0xE89B, 9 }, { 0xEAF7, 9 },
    { 0xEBF4, 12 }, { 0xF2D1, 22 }, { 0xF373, 11 }, { 0xF506, 18 }, { 0xF8EC, 8 }, { 0xF99E, 6 }, { 0xFA61, 4 },
    { 0xF6B5, 5 }, { 0xD1AB, 22 }, { 0xCF5D, 40 }
};

void rules_tables(void)
{
    uint8_t *to = (uint8_t *)&t, i;

    for (i = 0; i != sizeof parts / sizeof *parts; ++i) {
        memcpy(to, PROG(parts[i].from), parts[i].n);
        to += parts[i].n;
    }
}

void rules_under(const uint8_t *from)
{
    memcpy(under, from, sizeof under);
}
