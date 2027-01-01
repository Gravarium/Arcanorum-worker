#include "core/cpu_internal.h"
#include "lufia2/board_game.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/menu/board_game.c"

enum {
    BUS_SIZE = 1 << 24,
    WRAM = 0x7e0000u,
    CELLS = WRAM | 0x70b8u,
    DRAW_ORDER = WRAM | 0x714eu,
    LINE_TOTALS = WRAM_BOARD_GAME_LINE_TOTALS,
    SPECIAL_DRAWS = WRAM_BOARD_GAME_SPECIAL_DRAWS,
    EXPECTED_RANDOM_CALLS = 214u,
    EXPECTED_CALLS = 215u
};

typedef struct Bus { uint8_t *bytes; } Bus;

typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
    unsigned random_calls;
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

static unsigned BoundForRandomOrdinal(unsigned ordinal) {
    if (ordinal < 212u) return 25u;
    return ordinal == 212u ? 30u : 60u;
}

static uint32_t SiteForRandomOrdinal(unsigned ordinal) {
    if (ordinal < 50u) return ordinal % 2u == 0u ? 0x84d86bu : 0x84d875u;
    if (ordinal < 212u)
        return (ordinal - 50u) % 2u == 0u ? 0x84d8a0u : 0x84d8aau;
    return ordinal == 212u ? 0x84d8d6u : 0x84d8e2u;
}

static uint16_t RollAt(unsigned ordinal) {
    const unsigned bound = BoundForRandomOrdinal(ordinal);
    return (uint16_t)(((ordinal * 7u) + 3u) % bound);
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *child = context;
    ++child->calls;
    if (target == 0x84d860u) {
        if (site != 0x84d895u || frame_size != 2u) {
            child->bad = 1u;
            return 0u;
        }
        const Lufia2ExecutionResult nested = Lufia2BoardGameShuffleCells(
            child->memory, cpu, Child, child);
        if (nested.flow != LUFIA2_EXECUTION_RETURNED ||
            nested.pc != 0x84d891u) {
            child->bad = 1u;
            return 0u;
        }
        cpu->stack = (uint16_t)(cpu->stack + frame_size);
        cpu->program_bank = (uint8_t)(site >> 16);
        return 1u;
    }

    if (target != 0x808299u || frame_size != 3u ||
        child->random_calls >= EXPECTED_RANDOM_CALLS) {
        child->bad = 1u;
        return 0u;
    }
    const unsigned ordinal = child->random_calls++;
    const unsigned bound = BoundForRandomOrdinal(ordinal);
    if (site != SiteForRandomOrdinal(ordinal) ||
        cpu->accumulator != bound || cpu->accumulator_is_8_bit ||
        cpu->index_is_8_bit || cpu->direct_page || cpu->decimal) {
        child->bad = 1u;
        return 0u;
    }
    cpu->accumulator = RollAt(ordinal);
    cpu->program_bank = 0x80u;
    cpu->stack = (uint16_t)(cpu->stack + frame_size);
    cpu->program_bank = (uint8_t)(site >> 16);
    return 1u;
}

static void SwapExpected(uint16_t words[25], unsigned first, unsigned second) {
    const uint16_t temporary = words[first];
    words[first] = words[second];
    words[second] = temporary;
}

static int CheckWords(const Bus *bus, uint32_t address,
                      const uint16_t expected[25], const char *label) {
    for (unsigned index = 0u; index < 25u; ++index) {
        const uint16_t actual = Load16(bus, address + index * 2u);
        if (actual != expected[index]) {
            fprintf(stderr, "%s index=%u got=$%04X expected=$%04X\n",
                    label, index, actual, expected[index]);
            return 0;
        }
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    uint16_t expected_cells[25];
    uint16_t expected_order[25];
    for (unsigned i = 0u; i < 25u; ++i) {
        expected_cells[i] = (uint16_t)(0x100u + i);
        expected_order[i] = (uint16_t)(0x200u + i);
        Store16(&bus, CELLS + i * 2u, expected_cells[i]);
        Store16(&bus, DRAW_ORDER + i * 2u, expected_order[i]);
    }
    for (unsigned i = 0u; i < 13u; ++i)
        Store16(&bus, LINE_TOTALS + i * 2u, (uint16_t)(0x300u + i));

    for (unsigned i = 0u; i < 25u; ++i) {
        const unsigned first = RollAt(i * 2u);
        const unsigned second = RollAt(i * 2u + 1u);
        SwapExpected(expected_cells, first, second);
    }
    for (unsigned i = 0u; i < 81u; ++i) {
        const unsigned first = RollAt(50u + i * 2u);
        const unsigned second = RollAt(51u + i * 2u);
        SwapExpected(expected_order, first, second);
    }

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    ChildState child = {&memory, 0u, 0u, 0u};
    const Lufia2ExecutionResult result = Lufia2BoardGameShuffleDrawOrder(
        &memory, &cpu, Child, &child);
    unsigned checks = 0u;
    if (result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x84d8ecu &&
        child.calls == EXPECTED_CALLS &&
        child.random_calls == EXPECTED_RANDOM_CALLS && !child.bad &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x84u &&
        cpu.data_bank == 0x7eu && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit) {
        ++checks;
    } else {
        fprintf(stderr,
                "shuffle flow/calls mismatch: flow=%u pc=$%06X calls=%u "
                "random=%u bad=%u stack=$%04X\n",
                result.flow, result.pc, child.calls, child.random_calls,
                child.bad, cpu.stack);
    }
    if (CheckWords(&bus, CELLS, expected_cells, "cell shuffle")) ++checks;
    if (CheckWords(&bus, DRAW_ORDER, expected_order, "draw-order shuffle"))
        ++checks;
    for (unsigned i = 0u; i < 13u; ++i) {
        if (Load16(&bus, LINE_TOTALS + i * 2u) != 0u) {
            fprintf(stderr, "line-total clear mismatch at word %u\n", i);
            break;
        }
        if (i == 12u) ++checks;
    }
    const uint16_t first_special = (uint16_t)(RollAt(212u) * 2u);
    const uint16_t second_special = (uint16_t)(RollAt(213u) * 2u);
    if (Load16(&bus, SPECIAL_DRAWS) == first_special &&
        Load16(&bus, SPECIAL_DRAWS + 2u) == second_special)
        ++checks;
    else
        fprintf(stderr, "special draw results mismatch\n");

    free(bus.bytes);
    if (checks != 5u) {
        fprintf(stderr, "board-game shuffle draw order: %u/5 checks passed\n",
                checks);
        return 1;
    }
    printf("board-game shuffle draw order: %u checks passed (25 cell swaps, 81 draw-order swaps, 214 RNG calls, two special draws)\n",
           checks);
    return 0;
}
