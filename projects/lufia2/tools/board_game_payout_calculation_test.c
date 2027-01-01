#include "core/cpu_internal.h"
#include "lufia2/board_game.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/menu/board_game_results.c"

enum {
    BUS_SIZE = 1 << 24,
    WRAM = 0x7e0000u,
    BONUS = WRAM_BOARD_GAME_BONUS_MULTIPLIER,
    STAKE = WRAM_CARD_GAME_STAKE,
    LINE_TOTALS = WRAM_BOARD_GAME_LINE_TOTALS,
    COMPLETED = WRAM_BOARD_GAME_COMPLETED_LINES,
    DP_PAYOUT = WRAM
};

typedef struct Bus { uint8_t *bytes; } Bus;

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
    Bus *bus = context;
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[Canonical(address)] = value;
}

static void Store16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static uint16_t Load16(const Bus *bus, uint32_t address) {
    return (uint16_t)((uint16_t)bus->bytes[address] |
                      ((uint16_t)bus->bytes[address + 1u] << 8));
}

static int CheckCase(Bus *bus, const Lufia2Memory *memory,
                     const uint16_t totals[12], uint16_t initial_bonus,
                     uint16_t completed, uint16_t stake,
                     uint16_t expected_bonus, uint16_t expected_payout,
                     const char *name) {
    for (unsigned i = 0u; i < 0x10000u; ++i) bus->bytes[WRAM + i] = 0u;
    for (unsigned i = 0u; i < 12u; ++i)
        Store16(bus, LINE_TOTALS + i * 2u, totals[i]);
    Store16(bus, BONUS, initial_bonus);
    Store16(bus, COMPLETED, completed);
    Store16(bus, STAKE, stake);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 0u;
    cpu.index_is_8_bit = 0u;

    CalculateBoardPayout(memory, &cpu);

    const uint16_t actual_bonus = Load16(bus, BONUS);
    const uint16_t actual_payout = Load16(bus, DP_PAYOUT);
    if (actual_bonus != expected_bonus || actual_payout != expected_payout ||
        cpu.stack != 0x1ff0u || cpu.program_bank != 0x84u ||
        cpu.data_bank != 0x7eu || cpu.accumulator_is_8_bit != 0u ||
        cpu.index_is_8_bit != 0u) {
        fprintf(stderr,
                "%s mismatch: bonus=$%04X/$%04X payout=$%04X/$%04X "
                "A=$%04X X=$%04X Y=$%04X\n",
                name, actual_bonus, expected_bonus, actual_payout,
                expected_payout, cpu.accumulator, cpu.x, cpu.y);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint16_t empty[12] = {0};
    uint16_t totals[12] = {0};
    unsigned checks = 0u;

    checks += (unsigned)CheckCase(&bus, &memory, empty, 0u, 1u, 100u,
                                  0u, 200u, "no line bonus");
    totals[0] = 100u;
    checks += (unsigned)CheckCase(&bus, &memory, totals, 0u, 1u, 100u,
                                  0u, 200u, "line threshold below 101");
    totals[0] = 101u;
    checks += (unsigned)CheckCase(&bus, &memory, totals, 0u, 1u, 100u,
                                  2u, 400u, "first line threshold");
    totals[0] = 107u;
    checks += (unsigned)CheckCase(&bus, &memory, totals, 0u, 1u, 100u,
                                  2u, 400u, "second threshold below 108");
    totals[0] = 108u;
    checks += (unsigned)CheckCase(&bus, &memory, totals, 0u, 1u, 100u,
                                  4u, 800u, "second line threshold");
    totals[0] = 101u;
    checks += (unsigned)CheckCase(&bus, &memory, totals, 1u, 1u, 100u,
                                  10u, 2000u, "existing bonus progression");
    checks += (unsigned)CheckCase(&bus, &memory, empty, 0u, 2u, 100u,
                                  0u, 400u, "two completed lines");
    for (unsigned i = 0u; i < 12u; ++i) totals[i] = 108u;
    checks += (unsigned)CheckCase(&bus, &memory, totals, 0u, 1u, 100u,
                                  48u, 9600u, "all twelve line totals");

    free(bus.bytes);
    if (checks != 8u) {
        fprintf(stderr, "board-game payout calculation: %u/8 cases passed\n",
                checks);
        return 1;
    }
    printf("board-game payout calculation: %u source cases passed (12-line thresholds, bonus and stake scaling)\n",
           checks);
    return 0;
}
