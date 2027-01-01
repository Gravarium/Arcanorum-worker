#include "core/cpu_internal.h"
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
    for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell)
        Write(&bus, CAVE_ROOM_GRID_LONG + cell, (uint8_t)cell);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2CaveClearVisitedCells(&memory, &cpu);
    unsigned checks = 0u;
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x839b26u ||
        cpu.program_bank != 0x83u || cpu.stack != 0x1ff0u) {
        fprintf(stderr, "clear grid marks returned flow=%u pc=$%06X\n",
                result.flow, result.pc);
        free(bus.bytes);
        return 1;
    }
    for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell) {
        const uint8_t expected = (uint8_t)(cell & 0x3fu);
        if (Read(&bus, CAVE_ROOM_GRID_LONG + cell) != expected) {
            fprintf(stderr, "grid cell $%02X actual=$%02X expected=$%02X\n",
                    cell, Read(&bus, CAVE_ROOM_GRID_LONG + cell), expected);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    printf("ancient cave clear grid marks: %u cells passed (preserved room ID bits, cleared bits 6/7)\n",
           checks);
    free(bus.bytes);
    return 0;
}
