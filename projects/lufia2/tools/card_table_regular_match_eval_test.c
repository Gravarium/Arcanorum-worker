#include "core/cpu_internal.h"
#include "lufia2/card_table.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/menu/card_table_regular_outcome.c"

enum {
    BUS_SIZE = 1 << 24,
    WRAM = 0x7e0000u,
    SELECTION = WRAM_CARD_TABLE_SELECTION_ACTIVE,
    VARIANT = WRAM_CARD_TABLE_VARIANT_FLAGS,
    COUNTDOWN = WRAM_CARD_TABLE_ROUND_COUNTDOWN,
    MATCH_TYPES = WRAM_POKER_RANK_ORDER + 5u,
    MATCH_SYMBOLS = WRAM_CARD_TABLE_MATCH_VALUES,
    SYMBOL_ROWS = WRAM_POKER_STAKE_SPRITE_ORIGIN + 7u,
    LINE_COUNTERS = WRAM_CARD_TABLE_STATE_COUNTERS,
    AMOUNT_DP = WRAM
};

typedef struct Bus { uint8_t *bytes; } Bus;

typedef struct ChildState {
    unsigned calls;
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

static uint8_t UnexpectedChild(void *context, Lufia2CpuState *cpu,
                               uint32_t target, uint32_t site,
                               uint8_t frame_size) {
    (void)cpu;
    (void)target;
    (void)site;
    (void)frame_size;
    ++((ChildState *)context)->calls;
    return 0u;
}

static Lufia2CpuState InitCpu(void) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    return cpu;
}

static int CheckCase(Bus *bus, const Lufia2Memory *memory,
                     uint16_t leading_symbol, uint16_t match_type,
                     uint16_t match_symbols, uint16_t initial_amount,
                     uint16_t initial_counter, uint16_t initial_variant,
                     uint16_t initial_countdown, uint16_t expected_amount,
                     uint16_t expected_counter, uint16_t expected_variant,
                     uint16_t expected_countdown, const char *name) {
    for (unsigned i = 0u; i < 0x10000u; ++i) bus->bytes[WRAM + i] = 0u;
    Store16(bus, SELECTION, 1u);
    Store16(bus, SYMBOL_ROWS, leading_symbol);
    Store16(bus, MATCH_TYPES, match_type);
    Store16(bus, MATCH_SYMBOLS, match_symbols);
    Store16(bus, AMOUNT_DP, initial_amount);
    Store16(bus, LINE_COUNTERS, initial_counter);
    Store16(bus, VARIANT, initial_variant);
    Store16(bus, COUNTDOWN, initial_countdown);
    Lufia2CpuState cpu = InitCpu();
    ChildState child = {0u};
    const Lufia2ExecutionResult result = Lufia2CardTableEvaluateMatches(
        memory, &cpu, UnexpectedChild, &child);
    const uint16_t actual_amount = Load16(bus, AMOUNT_DP);
    const uint16_t actual_counter = Load16(bus, LINE_COUNTERS);
    const uint16_t actual_variant = Load16(bus, VARIANT);
    const uint16_t actual_countdown = Load16(bus, COUNTDOWN);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x84e51au ||
        actual_amount != expected_amount || actual_counter != expected_counter ||
        actual_variant != expected_variant || actual_countdown != expected_countdown ||
        child.calls != 0u || cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x84u || cpu.data_bank != 0x7eu ||
        cpu.accumulator_is_8_bit || cpu.index_is_8_bit) {
        fprintf(stderr,
                "%s mismatch: flow=%u pc=$%06X amount=%u/%u line=%u/%u "
                "variant=%u/%u countdown=%u/%u children=%u\n",
                name, result.flow, result.pc, actual_amount, expected_amount,
                actual_counter, expected_counter, actual_variant, expected_variant,
                actual_countdown, expected_countdown, child.calls);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;

    checks += (unsigned)CheckCase(&bus, &memory, 7u, 1u, 7u, 0u, 0u,
                                  1u, 1u, 4u, 2u, 0u, 0u,
                                  "leading seven and regular seven match");
    checks += (unsigned)CheckCase(&bus, &memory, 7u, 0u, 0u, 0u, 9u,
                                  0u, 0u, 2u, 10u, 0u, 0u,
                                  "leading seven without match record");
    checks += (unsigned)CheckCase(&bus, &memory, 0u, 2u, 3u, 5u, 7u,
                                  2u, 9u, 13u, 7u, 2u, 9u,
                                  "ordinary match adds eight");
    checks += (unsigned)CheckCase(&bus, &memory, 0u, 1u, 6u, 11u, 12u,
                                  2u, 9u, 11u, 12u, 2u, 9u,
                                  "non-seven match leaves amount and mode");

    free(bus.bytes);
    if (checks != 4u) {
        fprintf(stderr, "card-table regular match evaluation: %u/4 cases passed\n",
                checks);
        return 1;
    }
    printf("card-table regular match evaluation: %u source cases passed (leading 7, regular match, mode countdown)\n",
           checks);
    return 0;
}
