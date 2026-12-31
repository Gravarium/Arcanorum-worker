#include "core/cpu_internal.h"
#include "lufia2/party.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1u << 24,
    MEMBER_INDEX = 0x09fau,
    LEVEL = 0x09feu,
    GROWTH_TABLE = 0xb62cu,
    BASE_TABLE = 0xb93cu,
    MEMBER = 2u,
    REQUESTED_LEVEL = 9u,
    STAT_COUNT = 7u
};

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiplier;
    uint8_t multiplicand;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if (address == 0x004216u || address == 0x004217u) {
        const uint16_t product = (uint16_t)bus->multiplier * bus->multiplicand;
        return address == 0x004216u ? (uint8_t)product : (uint8_t)(product >> 8u);
    }
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address &= 0x00ffffffu;
    if (address == 0x004202u) bus->multiplier = value;
    if (address == 0x004203u) bus->multiplicand = value;
    bus->bytes[address] = value;
}

static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(Read(bus, address) | ((uint16_t)Read(bus, address + 1u) << 8u));
}

int main(void) {
    static const uint8_t growth_first[STAT_COUNT] = {1u, 2u, 3u, 4u, 5u, 6u, 7u};
    static const uint8_t growth_second[STAT_COUNT] = {8u, 7u, 6u, 5u, 4u, 3u, 2u};
    static const uint8_t initial[STAT_COUNT] = {40u, 42u, 44u, 46u, 48u, 50u, 52u};
    static const uint16_t expected[STAT_COUNT] = {40u, 43u, 45u, 48u, 50u, 52u, 55u};
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.bytes[MEMBER_INDEX] = MEMBER;
    bus.bytes[LEVEL] = REQUESTED_LEVEL;

    /* Member 2 selects growth at B62C + 2*112 = B70C. The 8-level
       boundary selects the next row at B714 for the ninth level. */
    const uint16_t selected_growth = (uint16_t)(GROWTH_TABLE + MEMBER * 0x70u);
    for (unsigned stat = 0u; stat < STAT_COUNT; ++stat) {
        bus.bytes[selected_growth + stat] = growth_first[stat];
        bus.bytes[selected_growth + 8u + stat] = growth_second[stat];
        bus.bytes[BASE_TABLE + MEMBER * 0x0eu + 2u * stat] = initial[stat];
    }

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x81u;
    cpu.data_bank = 0u;
    cpu.stack = 0x1ff0u;
    cpu.x = 0x1234u;
    cpu.y = 0x4567u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2PartyBaseStats(&memory, &cpu);

    int okay = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x81f978u &&
        cpu.x == 0x1234u && cpu.y == 0x4567u && cpu.stack == 0x1ff0u &&
        cpu.data_bank == 0u && cpu.carry;
    unsigned checks = 6u;
    for (unsigned stat = 0u; okay && stat < STAT_COUNT; ++stat) {
        const uint16_t got = Read16(&bus, 0x000a1cu + 2u * stat);
        okay &= got == expected[stat];
        ++checks;
    }
    if (!okay) {
        fprintf(stderr, "base-stat flow=%u pc=%06x A=%04x X=%04x Y=%04x S=%04x DB=%02x\n",
                (unsigned)result.flow, result.pc, cpu.accumulator, cpu.x, cpu.y,
                cpu.stack, cpu.data_bank);
        for (unsigned stat = 0u; stat < STAT_COUNT; ++stat)
            fprintf(stderr, "stat %u got=%04x expected=%04x\n", stat,
                    Read16(&bus, 0x000a1cu + 2u * stat), expected[stat]);
    }
    free(bus.bytes);
    if (!okay) return 1;
    printf("party base stats: %u passed (member×14/×112 multiplier selection, eight-level row rollover, seven 16-bit growth sums, >>4 scale, strided base bytes, CPU restore)\n",
           checks);
    return 0;
}
