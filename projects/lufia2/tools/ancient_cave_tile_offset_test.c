#include "lufia2/ancient_cave.h"
#include "cave/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24 };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint16_t ExpectedOffset(uint8_t row, uint8_t column, unsigned shift) {
    const uint16_t shifted_row = (uint16_t)((uint16_t)row << shift);
    const uint16_t doubled_row = (uint16_t)(shifted_row << 1);
    const uint16_t row_times_three =
        (uint16_t)(doubled_row + shifted_row + (shifted_row >> 15));
    const uint16_t doubled_column = (uint16_t)((uint16_t)column << 1);
    return (uint16_t)(row_times_three + doubled_column);
}

static int CheckBlock(const Lufia2Memory *memory, uint8_t row, uint8_t column,
                      uint16_t expected) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result = Lufia2CaveResolveBlockOffset(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x839cf2u ||
        cpu.stack != 0x1ff0u || cpu.x != expected) {
        fprintf(stderr,
                "block offset row=$%02X col=$%02X flow=%u pc=$%06X X=$%04X expected=$%04X\n",
                row, column, result.flow, result.pc, cpu.x, expected);
        return 0;
    }
    return 1;
}

static int CheckTileY(const Lufia2Memory *memory, uint8_t row, uint8_t column,
                      uint16_t expected, int word_load) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = word_load ? 0u : 1u;
    const Lufia2ExecutionResult result = word_load
        ? Lufia2CaveResolveWordTileOffset(memory, &cpu)
        : Lufia2CaveResolveTileOffset(memory, &cpu);
    const uint32_t expected_pc = word_load ? 0x839d87u : 0x839d10u;
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != expected_pc ||
        cpu.stack != 0x1ff0u || cpu.y != expected) {
        fprintf(stderr,
                "tile-Y offset%s row=$%02X col=$%02X flow=%u pc=$%06X Y=$%04X expected=$%04X\n",
                word_load ? " word" : "", row, column, result.flow,
                result.pc, cpu.y, expected);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned cases = 0u;
    for (unsigned row = 0u; row <= 0xffu; ++row) {
        for (unsigned column = 0u; column <= 0xffu; ++column) {
            Write(&bus, CAVE_DP_TILE_ROW, (uint8_t)row);
            Write(&bus, CAVE_DP_TILE_ROW + 1u, 0xffu);
            Write(&bus, CAVE_DP_TILE_COLUMN, (uint8_t)column);
            Write(&bus, CAVE_DP_TILE_COLUMN + 1u, 0xffu);
            if (!CheckBlock(&memory, (uint8_t)row, (uint8_t)column,
                            ExpectedOffset((uint8_t)row, (uint8_t)column, 5u)) ||
                !CheckTileY(&memory, (uint8_t)row, (uint8_t)column,
                            ExpectedOffset((uint8_t)row, (uint8_t)column, 6u), 0) ||
                !CheckTileY(&memory, (uint8_t)row, (uint8_t)column,
                            ExpectedOffset((uint8_t)row, (uint8_t)column, 6u), 1)) {
                free(bus.bytes);
                return 1;
            }
            ++cases;
        }
    }
    printf("ancient cave tile offsets: %u row/column pairs × 3 helpers passed; 16-bit formulas and ignored companion bytes\n",
           cases);
    free(bus.bytes);
    return 0;
}
