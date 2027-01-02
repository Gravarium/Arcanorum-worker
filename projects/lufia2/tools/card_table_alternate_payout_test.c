#include "core/cpu_internal.h"
#include "lufia2/card_table.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/menu/card_table_alternate_outcome.c"

enum {
    BUS_SIZE = 1 << 24,
    WRAM = 0x7e0000u,
    SELECTION = WRAM_CARD_TABLE_SELECTION_ACTIVE,
    SYMBOL_ROWS = WRAM_POKER_STAKE_SPRITE_ORIGIN + 7u,
    MATCH_TYPES = WRAM_POKER_RANK_ORDER + 5u,
    MATCH_SYMBOLS = WRAM_CARD_TABLE_MATCH_VALUES,
    LINE_COUNTERS = WRAM_CARD_TABLE_STATE_COUNTERS,
    AMOUNT_DP = WRAM
};

typedef struct Bus { uint8_t *bytes; } Bus;

typedef struct ChildState {
    unsigned calls;
    unsigned expected_calls;
    uint32_t expected_target;
    uint32_t expected_site;
    uint16_t expected_a;
    unsigned bad;
} ChildState;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16);
    const uint16_t offset = (uint16_t)address;
    if (((bank < 0x40u) || (bank >= 0x80u && bank < 0xc0u)) &&
        offset < 0x2000u)
        return WRAM + offset;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[Canonical(address)] = value;
}

static void Store16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static uint16_t Load16(const Bus *bus, uint32_t address) {
    return (uint16_t)((uint16_t)bus->bytes[address] |
                      ((uint16_t)bus->bytes[address + 1u] << 8));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu,
                     uint32_t target, uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    ++child->calls;
    if (child->calls != 1u || child->expected_calls != 1u ||
        target != child->expected_target || site != child->expected_site ||
        frame_size != 2u || cpu->accumulator != child->expected_a ||
        cpu->accumulator_is_8_bit || cpu->index_is_8_bit ||
        cpu->program_bank != 0x84u || cpu->stack < frame_size) {
        child->bad = 1u;
        return 0u;
    }
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    cpu->program_bank = (uint8_t)(site >> 16);
    return 1u;
}

static int CheckCase(Bus *bus, const Lufia2Memory *memory,
                     uint16_t leading_symbol, uint16_t match_type,
                     uint16_t match_symbols, uint16_t initial_counter,
                     uint16_t expected_amount, uint16_t expected_counter,
                     uint32_t expected_target, uint32_t expected_site,
                     uint16_t expected_a,
                     const char *name) {
    for (unsigned i = 0u; i < 0x10000u; ++i) bus->bytes[WRAM + i] = 0u;
    Store16(bus, SELECTION, 1u);
    Store16(bus, SELECTION + 2u, 1u);
    Store16(bus, SYMBOL_ROWS, leading_symbol);
    Store16(bus, MATCH_TYPES, match_type);
    Store16(bus, MATCH_SYMBOLS, match_symbols);
    Store16(bus, LINE_COUNTERS, initial_counter);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    ChildState child = {0u, expected_target ? 1u : 0u, expected_target,
                        expected_site, expected_a, 0u};
    const Lufia2ExecutionResult result = Lufia2CardTableCalculateAlternatePayout(
        memory, &cpu, Child, &child);
    const uint16_t amount = Load16(bus, AMOUNT_DP);
    const uint16_t counter = Load16(bus, LINE_COUNTERS);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x84f647u ||
        amount != expected_amount || counter != expected_counter ||
        child.calls != child.expected_calls || child.bad ||
        cpu.stack != 0x1ff0u || cpu.program_bank != 0x84u ||
        cpu.data_bank != 0x7eu || cpu.accumulator_is_8_bit ||
        cpu.index_is_8_bit || cpu.x != 2u || cpu.y != 0u) {
        fprintf(stderr,
                "%s mismatch: flow=%u pc=$%06X amount=%u/%u counter=%u/%u "
                "children=%u bad=%u X=$%04X Y=$%04X\n",
                name, result.flow, result.pc, amount, expected_amount, counter,
                expected_counter, child.calls, child.bad, cpu.x, cpu.y);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;

    checks += (unsigned)CheckCase(&bus, &memory, 7u, 1u, 7u, 0xffffu,
                                  4u, 1u, 0u, 0u, 0u,
                                  "leading and matched sevens wrap counter");
    checks += (unsigned)CheckCase(&bus, &memory, 0u, 2u, 3u, 8u,
                                  10u, 8u, 0u, 0u, 0u,
                                  "type two count three payout");
    checks += (unsigned)CheckCase(&bus, &memory, 7u, 2u, 4u, 9u,
                                  22u, 10u, 0u, 0u, 0u,
                                  "leading seven and count four payout");
    checks += (unsigned)CheckCase(&bus, &memory, 0u, 2u, 2u, 4u,
                                  300u, 4u, 0x84a607u, 0x84f62bu, 0x28u,
                                  "type two count two fixed payout");

    free(bus.bytes);
    if (checks != 4u) {
        fprintf(stderr, "card-table alternate payout: %u/4 cases passed\n",
                checks);
        return 1;
    }
    printf("card-table alternate payout: %u source cases passed (leading sevens, fixed $300 branch, repeated doubling, word wrap)\n",
           checks);
    return 0;
}
