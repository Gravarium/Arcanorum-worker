#include "core/cpu_internal.h"
#include "lufia2/poker.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, BANK = 0x7e };
typedef struct Bus {
    uint8_t *bytes;
    uint32_t targets[8];
    unsigned calls;
    const Lufia2Memory *memory;
} Bus;
typedef struct Case {
    uint16_t ranks[4];
    uint16_t values[4];
    uint16_t order[4];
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
static uint8_t ReturnChild(void *context, Lufia2CpuState *cpu,
                           uint32_t target, uint32_t site, uint8_t frame) {
    Bus *bus = context;
    (void)site;
    if (bus->calls < 8u) bus->targets[bus->calls] = target;
    ++bus->calls;
    if (frame == 3u) SimulateRtlFrame(bus->memory, cpu);
    else SimulateRtsFrame(bus->memory, cpu);
    return 1u;
}

int main(void) {
    static const Case cases[] = {
        {{10u, 10u, 20u, 0u}, {7u, 7u, 7u, 7u}, {2u, 1u, 0u, 3u}},
        {{10u, 10u, 10u, 10u}, {5u, 9u, 7u, 1u}, {1u, 2u, 0u, 3u}},
        {{2u, 1u, 2u, 1u}, {1u, 10u, 3u, 99u}, {2u, 0u, 3u, 1u}}
    };
    Bus bus = { calloc(BUS_SIZE, 1u), {0u}, 0u, NULL };
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    bus.memory = &memory;
    unsigned checks = 0u;

    for (size_t c = 0u; c < sizeof(cases) / sizeof(cases[0]); ++c) {
        memset(bus.bytes, 0, BUS_SIZE);
        bus.calls = 0u;
        memset(bus.targets, 0, sizeof(bus.targets));
        for (unsigned i = 0u; i < 4u; ++i) {
            Put16(&bus, (BANK << 16) | (WRAM_CARD_GAME_HAND_RANKS + i * 2u),
                  cases[c].ranks[i]);
            Put16(&bus, (BANK << 16) | (WRAM_POKER_RANK_VALUES + i * 2u),
                  cases[c].values[i]);
        }
        Lufia2CpuState cpu;
        memset(&cpu, 0, sizeof(cpu));
        cpu.program_bank = 0x84u;
        cpu.data_bank = BANK;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 0u;
        cpu.index_is_8_bit = 0u;
        const Lufia2ExecutionResult result = Lufia2PokerRankHands(
            &memory, &cpu, ReturnChild, &bus);
        if (result.flow != LUFIA2_EXECUTION_RETURNED || bus.calls != 8u) {
            fprintf(stderr, "case %zu: flow=%u child calls=%u\n",
                    c, (unsigned)result.flow, bus.calls);
            free(bus.bytes);
            return 1;
        }
        for (unsigned i = 0u; i < 4u; ++i) {
            const uint16_t got = Get16(&bus,
                (BANK << 16) | (WRAM_POKER_RANK_ORDER + i * 2u));
            if (got != cases[c].order[i]) {
                fprintf(stderr, "case %zu order[%u]=%u expected=%u\n",
                        c, i, got, cases[c].order[i]);
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
        static const uint32_t expected_targets[8] = {
            0x84c42au, 0x84bb2fu, 0x84c42au, 0x84bb2fu,
            0x84c42au, 0x84bb2fu, 0x84c42au, 0x84bb2fu
        };
        for (unsigned i = 0u; i < 8u; ++i) {
            if (bus.targets[i] != expected_targets[i]) {
                fprintf(stderr, "case %zu child[%u]=$%06X expected=$%06X\n",
                        c, i, bus.targets[i], expected_targets[i]);
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    printf("poker rank ordering checks: %u passed (descending rank/value; three staged equal/unequal cases)\n",
           checks);
    free(bus.bytes);
    return 0;
}
