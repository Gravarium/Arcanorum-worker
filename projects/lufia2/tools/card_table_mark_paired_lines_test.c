#include "core/cpu_internal.h"
#include "lufia2/card_table.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/menu/card_table_outcome.c"

enum {
    BUS_SIZE = 1 << 24,
    WRAM = 0x7e0000u,
    SELECTION = WRAM_CARD_TABLE_SELECTION_ACTIVE,
    MATCH_TYPES = WRAM_POKER_RANK_ORDER + 5u,
    MATCH_SYMBOLS = WRAM_CARD_TABLE_MATCH_VALUES,
    LINE_COUNTERS = WRAM_CARD_TABLE_STATE_COUNTERS
};

typedef struct Bus {
    uint8_t *bytes;
    unsigned reads;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    ++bus->reads;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Store16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}

static uint16_t Load16(const Bus *bus, uint32_t address) {
    return (uint16_t)((uint16_t)bus->bytes[address] |
                      ((uint16_t)bus->bytes[address + 1u] << 8));
}

static Lufia2CpuState InitCpu(uint8_t index_is_8_bit) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x84u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 0u;
    cpu.index_is_8_bit = index_is_8_bit;
    return cpu;
}

static int CheckSelection(Bus *bus, const Lufia2Memory *memory,
                          uint8_t alternate,
                          uint16_t selection, uint16_t match_types[5],
                          uint16_t match_symbols[5],
                          uint16_t counters[5], const char *name) {
    for (unsigned i = 0u; i < 0x10000u; ++i) bus->bytes[WRAM + i] = 0u;
    Store16(bus, SELECTION, selection);
    uint16_t expected[5];
    for (unsigned i = 0u; i < 5u; ++i) {
        Store16(bus, MATCH_TYPES + i * 2u, match_types[i]);
        Store16(bus, MATCH_SYMBOLS + i * 2u, match_symbols[i]);
        Store16(bus, LINE_COUNTERS + i * 2u, counters[i]);
        expected[i] = counters[i];
    }
    const unsigned iterations = alternate ? selection : selection * 2u - 1u;
    for (unsigned i = 0u; i < iterations; ++i) {
        if (match_types[i] == 2u && match_symbols[i] != 0u)
            expected[i] = (uint16_t)(expected[i] + 1u);
    }

    Lufia2CpuState cpu = InitCpu(0u);
    const Lufia2ExecutionResult result = alternate
        ? Lufia2CardTableMarkAlternatePairedLines(memory, &cpu)
        : Lufia2CardTableMarkPairedLines(memory, &cpu);
    const uint32_t expected_pc = alternate ? 0x84f5a4u : 0x84e415u;
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != expected_pc ||
        cpu.y != 0u || cpu.x != iterations * 2u || cpu.stack != 0x1ff0u || cpu.program_bank != 0x84u ||
        cpu.data_bank != 0x7eu || cpu.accumulator_is_8_bit ||
        cpu.index_is_8_bit) {
        fprintf(stderr, "%s CPU/flow mismatch: flow=%u pc=$%06X Y=$%04X\n",
                name, result.flow, result.pc, cpu.y);
        return 0;
    }
    for (unsigned i = 0u; i < 5u; ++i) {
        const uint16_t actual = Load16(bus, LINE_COUNTERS + i * 2u);
        if (actual != expected[i]) {
            fprintf(stderr, "%s line %u counter=$%04X expected=$%04X\n",
                    name, i, actual, expected[i]);
            return 0;
        }
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u), .reads = 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    uint16_t types[5] = {2u, 2u, 1u, 2u, 2u};
    uint16_t symbols[5] = {3u, 4u, 8u, 1u, 1u};
    uint16_t counters[5] = {0u, 5u, 7u, 0xfffeu, 0xffffu};

    if (CheckSelection(&bus, &memory, 0u, 1u, types, symbols, counters,
                       "one selected line")) ++checks;
    if (CheckSelection(&bus, &memory, 0u, 2u, types, symbols, counters,
                       "three selected records")) ++checks;
    if (CheckSelection(&bus, &memory, 0u, 3u, types, symbols, counters,
                       "five selected records and counter wrap")) ++checks;
    if (CheckSelection(&bus, &memory, 1u, 1u, types, symbols, counters,
                       "alternate one-record scan")) ++checks;
    if (CheckSelection(&bus, &memory, 1u, 3u, types, symbols, counters,
                       "alternate three-record scan")) ++checks;
    if (CheckSelection(&bus, &memory, 1u, 5u, types, symbols, counters,
                       "alternate five-record scan")) ++checks;

    Lufia2CpuState cpu = InitCpu(1u);
    const unsigned reads_before_guard = bus.reads;
    const Lufia2ExecutionResult guard = Lufia2CardTableMarkPairedLines(
        &memory, &cpu);
    if (guard.flow == LUFIA2_EXECUTION_BOUNDARY &&
        guard.pc == 0x84e3f6u && cpu.resume_pc == 0x84e3f6u &&
        bus.reads == reads_before_guard)
        ++checks;
    else
        fprintf(stderr, "invalid-width guard mismatch: flow=%u pc=$%06X\n",
                guard.flow, guard.pc);

    cpu = InitCpu(1u);
    const unsigned alternate_reads_before_guard = bus.reads;
    const Lufia2ExecutionResult alternate_guard =
        Lufia2CardTableMarkAlternatePairedLines(&memory, &cpu);
    if (alternate_guard.flow == LUFIA2_EXECUTION_BOUNDARY &&
        alternate_guard.pc == 0x84f589u && cpu.resume_pc == 0x84f589u &&
        bus.reads == alternate_reads_before_guard)
        ++checks;
    else
        fprintf(stderr, "alternate invalid-width guard mismatch: flow=%u pc=$%06X\n",
                alternate_guard.flow, alternate_guard.pc);

    free(bus.bytes);
    if (checks != 8u) {
        fprintf(stderr, "card-table paired-line marking: %u/8 cases passed\n",
                checks);
        return 1;
    }
    printf("card-table paired-line marking: %u cases passed (normal 1/3/5 and alternate 1/3/5 scans, type/symbol gates, word wrap, X8 guards)\n",
           checks);
    return 0;
}
