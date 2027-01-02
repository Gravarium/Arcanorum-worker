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

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (unsigned row = 0u; row <= 0xffu; ++row) {
        for (unsigned column = 0u; column <= 0xffu; ++column) {
            Write(&bus, CAVE_DP_TILE_ROW, (uint8_t)row);
            Write(&bus, CAVE_DP_TILE_COLUMN, (uint8_t)column);
            Lufia2CpuState cpu = {0};
            cpu.program_bank = 0x83u;
            cpu.stack = 0x1ff0u;
            cpu.accumulator_is_8_bit = 1u;
            const uint8_t expected = (uint8_t)(((row & 0x0fu) << 4) | column);
            const Lufia2ExecutionResult result =
                Lufia2CaveResolveCellIndex(&memory, &cpu);
            ++checks;
            if (result.flow != LUFIA2_EXECUTION_RETURNED ||
                result.pc != 0x839cd5u || cpu.program_bank != 0x83u ||
                cpu.stack != 0x1ff0u || cpu.x != expected ||
                (uint8_t)cpu.accumulator != expected) {
                fprintf(stderr,
                        "cell index row=$%02X col=$%02X returned flow=%u pc=$%06X A=$%04X X=$%04X expected=$%02X\n",
                        row, column, result.flow, result.pc, cpu.accumulator,
                        cpu.x, expected);
                free(bus.bytes);
                return 1;
            }
        }
    }
    printf("ancient cave cell index: %u row/column byte pairs passed (four-bit row packing, column-byte OR, X16 zero extension)\n",
           checks);
    free(bus.bytes);
    return 0;
}
