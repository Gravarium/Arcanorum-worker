#include "lufia2/ancient_cave.h"
#include "cave/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, DP_TILE_COLUMN = 0x8fu, DP_TILE_ROW = 0x91u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Expected(uint8_t start_column, uint8_t start_row,
                        uint8_t column, uint8_t row) {
    const uint8_t column_lower = (uint8_t)(start_column - 2u);
    const uint8_t column_upper = (uint8_t)(column_lower + 4u);
    const uint8_t row_lower = (uint8_t)(start_row - 1u);
    const uint8_t row_upper = (uint8_t)(row_lower + 3u);
    if (column_lower < column && column_upper >= column &&
        row_lower < row && row_upper >= row)
        return 1u;
    static const uint8_t object_columns[] = {30u, 50u};
    static const uint8_t object_rows[] = {40u, 60u};
    static const uint8_t object_sizes[] = {1u, 0u};
    for (unsigned i = 0u; i < 2u; ++i) {
        const uint8_t at_column = column == object_columns[i] ||
            ((object_sizes[i] & 1u) &&
             column == (uint8_t)(object_sizes[i] + 1u));
        if (at_column && row == object_rows[i]) return 1u;
    }
    return 0u;
}

static int Check(const Lufia2Memory *memory, Bus *bus, uint8_t start_column,
                 uint8_t start_row, uint8_t column, uint8_t row) {
    Write(bus, CAVE_START_COLUMN_LONG, start_column);
    Write(bus, CAVE_START_ROW_LONG, start_row);
    Write(bus, DP_TILE_COLUMN, column);
    Write(bus, DP_TILE_ROW, row);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.x = 0x1234u;
    const uint8_t expected = Expected(start_column, start_row, column, row);
    const Lufia2ExecutionResult result =
        Lufia2CaveProbeObjectPlacement(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x839a1bu ||
        cpu.stack != 0x1ff0u || cpu.x != 0x1234u || cpu.carry != expected) {
        fprintf(stderr,
                "object probe start=(%u,%u) tile=(%u,%u) flow=%u pc=$%06X C=%u expected=%u\n",
                start_column, start_row, column, row, result.flow, result.pc,
                cpu.carry, expected);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Write(&bus, CAVE_OBJECT_COUNT_LONG, 2u);
    Write(&bus, CAVE_OBJECT_COUNT_LONG + 1u, 0u);
    Write(&bus, CAVE_OBJECT_COLUMNS_LONG, 30u);
    Write(&bus, CAVE_OBJECT_COLUMNS_LONG + 1u, 50u);
    Write(&bus, CAVE_OBJECT_ROWS_LONG, 40u);
    Write(&bus, CAVE_OBJECT_ROWS_LONG + 1u, 60u);
    Write(&bus, 0x7f0000u | CAVE_OBJECT_SIZES, 1u);
    Write(&bus, (0x7f0000u | CAVE_OBJECT_SIZES) + 1u, 0u);

    unsigned checks = 0u;
    for (unsigned row = 0u; row <= 0xffu; ++row) {
        for (unsigned column = 0u; column <= 0xffu; ++column) {
            if (!Check(&memory, &bus, 10u, 20u, (uint8_t)column,
                       (uint8_t)row)) {
                free(bus.bytes);
                return 1;
            }
            ++checks;
        }
    }
    static const uint8_t edge_starts[][2] = {{0u, 0u}, {1u, 1u},
                                             {254u, 254u}, {255u, 255u}};
    static const uint8_t edge_tiles[][2] = {{255u, 255u}, {0u, 0u},
                                            {252u, 253u}, {0u, 1u}};
    for (unsigned i = 0u; i < sizeof(edge_starts) / sizeof(edge_starts[0]); ++i) {
        if (!Check(&memory, &bus, edge_starts[i][0], edge_starts[i][1],
                   edge_tiles[i][0], edge_tiles[i][1])) {
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    printf("ancient cave object probe: %u checks passed (start-area edges, two object records, size-flag branch, byte-wrap boundaries)\n",
           checks);
    free(bus.bytes);
    return 0;
}
