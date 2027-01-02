#include "core/cpu_internal.h"
#include "lufia2/poker.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, BANK = 0x7e };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Case {
    uint16_t active;
    uint16_t rank;
    uint16_t row;
    uint16_t value;
    uint16_t visible;
    uint16_t expected_rank;
    uint16_t expected_row;
} Case;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static void Put16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}
static uint16_t Get16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address] | ((uint16_t)bus->bytes[address + 1u] << 8));
}

int main(void) {
    static const Case cases[] = {
        {1u, 1u, 2u, 10u, 5u, 0x0101u, 4u},
        {1u, 1u, 3u, 10u, 5u, 0x0103u, 4u},
        {1u, 1u, 4u, 10u, 5u, 0x0107u, 4u},
        {1u, 2u, 0u, 10u, 5u, 0x0102u, 4u},
        {1u, 3u, 0u, 10u, 5u, 0x0106u, 4u},
        {1u, 4u, 0u, 10u, 5u, 0x0104u, 3u},
        {1u, 8u, 0u, 10u, 5u, 0x0105u, 3u},
        {1u, 5u, 0u, 14u, 5u, 0x0109u, 5u},
        {1u, 5u, 0u, 13u, 5u, 0x0108u, 4u},
        {1u, 0u, 0u, 14u, 5u, 0x0000u, 4u},
        {0u, 2u, 0u, 10u, 5u, 0x0000u, 4u}
    };
    Bus bus = { calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    unsigned checks = 0u;
    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        memset(bus.bytes, 0, BUS_SIZE);
        Put16(&bus, (BANK << 16) | WRAM_CARD_GAME_HAND_WINS, cases[i].active);
        Put16(&bus, (BANK << 16) | WRAM_CARD_GAME_HAND_RANKS, cases[i].rank);
        Put16(&bus, (BANK << 16) | WRAM_POKER_RANK_DISPLAY_ROWS, cases[i].row);
        Put16(&bus, (BANK << 16) | WRAM_POKER_RANK_VALUES, cases[i].value);
        Put16(&bus, (BANK << 16) | WRAM_POKER_VISIBLE_CARD_COUNTS, cases[i].visible);
        Lufia2CpuState cpu;
        memset(&cpu, 0, sizeof(cpu));
        cpu.program_bank = 0x84u;
        cpu.data_bank = BANK;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 0u;
        cpu.index_is_8_bit = 0u;
        const Lufia2ExecutionResult result = Lufia2PokerClassifyHand(&memory, &cpu);
        const uint16_t got_rank = Get16(&bus, (BANK << 16) | WRAM_CARD_GAME_HAND_RANKS);
        const uint16_t got_row = Get16(&bus, (BANK << 16) | WRAM_POKER_RANK_DISPLAY_ROWS);
        if (result.flow != LUFIA2_EXECUTION_RETURNED ||
            got_rank != cases[i].expected_rank || got_row != cases[i].expected_row) {
            fprintf(stderr,
                    "case %zu: flow=%u rank=$%04X expected=$%04X row=$%04X expected=$%04X\n",
                    i, (unsigned)result.flow, got_rank, cases[i].expected_rank,
                    got_row, cases[i].expected_row);
            free(bus.bytes);
            return 1;
        }
        checks += 2u;
    }
    printf("poker hand classification checks: %u passed (internal weights, row codes, complete marker, inactive seat)\n",
           checks);
    free(bus.bytes);
    return 0;
}
