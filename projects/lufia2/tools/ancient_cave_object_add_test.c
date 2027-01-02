#include "lufia2/ancient_cave.h"
#include "cave/wram.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    RANDOM_TABLE = 0x800521u,
    RANDOM_INDEX = 0x800559u,
    RNG_BYTE = 0xffu,
    FLOOR_BYTE = 0x7fe696u,
    DP_TILE_COLUMN = 0x8fu,
    DP_TILE_ROW = 0x91u,
    SELECTOR_TABLE = 0x94d95cu,
    OBJECT_LOOKUP = 0x94ddf6u,
    POINTER_TABLE = 0xcff000u,
    SIZE_TABLE = 0xcf0000u,
};

typedef struct TestBus {
    uint8_t *bytes;
    uint16_t m7a;
    uint8_t m7b;
    bool m7a_high_next;
} TestBus;

static uint8_t Read(void *context, uint32_t address) {
    TestBus *bus = context;
    if ((address & 0xffffu) == 0x2135u)
        return (uint8_t)(((uint32_t)bus->m7a * bus->m7b) >> 8);
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    if ((address & 0xffffu) == 0x211bu) {
        if (bus->m7a_high_next)
            bus->m7a = (uint16_t)((bus->m7a & 0x00ffu) | ((uint16_t)value << 8));
        else
            bus->m7a = (uint16_t)((bus->m7a & 0xff00u) | value);
        bus->m7a_high_next = !bus->m7a_high_next;
    } else if ((address & 0xffffu) == 0x211cu) {
        bus->m7b = value;
    }
    bus->bytes[address & 0x00ffffffu] = value;
}

static void InitCpu(Lufia2CpuState *cpu) {
    memset(cpu, 0, sizeof(*cpu));
    cpu->program_bank = 0x83u;
    cpu->data_bank = 0x7fu;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
}

static int CheckInsertion(const Lufia2Memory *memory, TestBus *bus,
                          uint8_t count, uint8_t column, uint8_t row) {
    const uint8_t record_index = count;
    bus->bytes[CAVE_OBJECT_COUNT_LONG] = count;
    bus->bytes[CAVE_OBJECT_COUNT_LONG + 1u] = 0u;
    bus->bytes[CAVE_OBJECT_COLUMNS_LONG + record_index] = 0xa5u;
    bus->bytes[CAVE_OBJECT_ROWS_LONG + record_index] = 0x5au;
    bus->bytes[DP_TILE_COLUMN] = column;
    bus->bytes[DP_TILE_ROW] = row;
    bus->bytes[FLOOR_BYTE] = 3u;
    bus->bytes[RANDOM_INDEX] = 0u;
    bus->bytes[RANDOM_TABLE + 1u] = 0xffu;
    /* floor 3 -> base 4; draw $FF under bound 6 -> offset 5 -> selector 9. */
    bus->bytes[SELECTOR_TABLE + 9u] = 0x17u;
    bus->bytes[OBJECT_LOOKUP + 0x17u] = 0x42u;
    bus->bytes[OBJECT_LOOKUP + 0x18u] = 0x00u;
    bus->bytes[POINTER_TABLE + 0x84u] = 0x33u;
    bus->bytes[SIZE_TABLE + 0x33u] = 0x02u;

    Lufia2CpuState cpu;
    InitCpu(&cpu);
    cpu.x = 0x1234u;
    const Lufia2ExecutionResult result =
        Lufia2CavePlaceRandomObject(memory, &cpu);
    const bool okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x839a6au && cpu.x == 0x1234u && cpu.stack == 0x1ff0u &&
        bus->bytes[CAVE_OBJECT_COUNT_LONG] == (uint8_t)(count + 1u) &&
        bus->bytes[CAVE_OBJECT_COLUMNS_LONG + record_index] == column &&
        bus->bytes[CAVE_OBJECT_ROWS_LONG + record_index] == row &&
        bus->bytes[0x7ff966u + record_index] == 0x17u &&
        bus->bytes[0x7fe216u + record_index] == 0x02u &&
        bus->bytes[RANDOM_INDEX] == 1u;
    if (!okay) {
        fprintf(stderr,
                "insert count=%u flow=%u pc=$%06X X=$%04X count-now=%u col=%u row=%u item=$%02X size=%u rng=%u\n",
                count, result.flow, result.pc, cpu.x,
                bus->bytes[CAVE_OBJECT_COUNT_LONG],
                bus->bytes[CAVE_OBJECT_COLUMNS_LONG + record_index],
                bus->bytes[CAVE_OBJECT_ROWS_LONG + record_index],
                bus->bytes[0x7ff966u + record_index],
                bus->bytes[0x7fe216u + record_index],
                bus->bytes[RANDOM_INDEX]);
        return 0;
    }
    return 1;
}

static int CheckFloorDraw(const Lufia2Memory *memory, TestBus *bus,
                          Lufia2CpuState *cpu, uint8_t floor, uint8_t draw) {
    const uint8_t selector = (uint8_t)(2u * (uint8_t)(floor - 1u) +
                                       (6u * draw) / 256u);
    bus->m7a = 0u;
    bus->m7b = 0u;
    bus->m7a_high_next = false;
    bus->bytes[CAVE_OBJECT_COUNT_LONG] = 0u;
    bus->bytes[CAVE_OBJECT_COUNT_LONG + 1u] = 0u;
    bus->bytes[CAVE_OBJECT_COLUMNS_LONG] = 0u;
    bus->bytes[CAVE_OBJECT_ROWS_LONG] = 0u;
    bus->bytes[DP_TILE_COLUMN] = 0x35u;
    bus->bytes[DP_TILE_ROW] = 0x47u;
    bus->bytes[FLOOR_BYTE] = floor;
    bus->bytes[RANDOM_INDEX] = 0u;
    bus->bytes[RANDOM_TABLE + 1u] = draw;
    InitCpu(cpu);
    cpu->x = 0x1234u;

    const Lufia2ExecutionResult result =
        Lufia2CavePlaceRandomObject(memory, cpu);
    const bool okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x839a6au && cpu->x == 0x1234u && cpu->stack == 0x1ff0u &&
        bus->bytes[CAVE_OBJECT_COUNT_LONG] == 1u &&
        bus->bytes[CAVE_OBJECT_COLUMNS_LONG] == 0x35u &&
        bus->bytes[CAVE_OBJECT_ROWS_LONG] == 0x47u &&
        bus->bytes[0x7ff966u] == selector &&
        bus->bytes[0x7fe216u] == 0x02u && bus->bytes[RANDOM_INDEX] == 1u;
    if (!okay) {
        fprintf(stderr,
                "floor/draw=%u/%u selector=$%02X got=$%02X flow=%u pc=$%06X count=%u size=%u rng=%u\n",
                floor, draw, selector, bus->bytes[0x7ff966u], result.flow,
                result.pc, bus->bytes[CAVE_OBJECT_COUNT_LONG],
                bus->bytes[0x7fe216u], bus->bytes[RANDOM_INDEX]);
        return 0;
    }
    return 1;
}

int main(void) {
    TestBus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;

    unsigned checks = 0u;
    for (unsigned count = 0u; count < 20u; ++count) {
        if (!CheckInsertion(&memory, &bus, (uint8_t)count,
                            (uint8_t)(count + 11u), (uint8_t)(count + 31u))) {
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }

    bus.bytes[CAVE_OBJECT_COUNT_LONG] = 20u;
    bus.bytes[CAVE_OBJECT_COUNT_LONG + 1u] = 0u;
    bus.bytes[CAVE_OBJECT_COLUMNS_LONG + 20u] = 0x6au;
    bus.bytes[CAVE_OBJECT_ROWS_LONG + 20u] = 0x6bu;
    bus.bytes[RANDOM_INDEX] = 41u;
    InitCpu(&cpu);
    cpu.x = 0xbeefu;
    const Lufia2ExecutionResult full = Lufia2CavePlaceRandomObject(&memory, &cpu);
    if (full.flow != LUFIA2_EXECUTION_RETURNED || full.pc != 0x839a6au ||
        cpu.x != 0xbeefu || cpu.stack != 0x1ff0u ||
        bus.bytes[CAVE_OBJECT_COUNT_LONG] != 20u ||
        bus.bytes[CAVE_OBJECT_COLUMNS_LONG + 20u] != 0x6au ||
        bus.bytes[CAVE_OBJECT_ROWS_LONG + 20u] != 0x6bu ||
        bus.bytes[RANDOM_INDEX] != 41u) {
        fprintf(stderr, "full object list changed state or consumed RNG\n");
        free(bus.bytes);
        return 1;
    }
    ++checks;

    for (unsigned i = 0u; i < 256u; ++i) bus.bytes[SELECTOR_TABLE + i] = (uint8_t)i;
    memset(bus.bytes + OBJECT_LOOKUP, 0x20, 257u);
    bus.bytes[POINTER_TABLE + 0x40u] = 0x33u;
    bus.bytes[POINTER_TABLE + 0x41u] = 0u;
    bus.bytes[SIZE_TABLE + 0x33u] = 0x02u;
    for (unsigned floor = 0u; floor < 256u; ++floor) {
        for (unsigned draw = 0u; draw < 256u; ++draw) {
            if (!CheckFloorDraw(&memory, &bus, &cpu,
                                (uint8_t)floor, (uint8_t)draw)) {
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }

    printf("ancient cave object add: %u checks passed (all 20 capacity slots; all 65,536 floor/draw pairs and selector wrap; full-list no-op)\n",
           checks);
    free(bus.bytes);
    return 0;
}
