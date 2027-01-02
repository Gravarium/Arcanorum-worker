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
    unsigned checks = 0u;
    for (unsigned occupied = 0u; occupied <= CAVE_GRID_BYTES; ++occupied) {
        for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell) {
            const uint8_t value = cell < occupied
                ? (uint8_t)(1u + ((cell * 37u + occupied) % 0x7fu)) : 0u;
            Write(&bus, CAVE_ROOM_GRID_LONG + cell, value);
        }
        Write(&bus, 0x7fe6afu, 0xffu);
        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x83u;
        cpu.data_bank = 0x7fu;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        const Lufia2ExecutionResult result =
            Lufia2CaveCountOccupiedCells(&memory, &cpu);
        ++checks;
        if (result.flow != LUFIA2_EXECUTION_RETURNED ||
            result.pc != 0x839b3bu || cpu.program_bank != 0x83u ||
            cpu.stack != 0x1ff0u ||
            Read(&bus, 0x7fe6afu) != (uint8_t)occupied) {
            fprintf(stderr,
                    "occupied count %u returned flow=%u pc=$%06X count=%u\n",
                    occupied, result.flow, result.pc,
                    Read(&bus, 0x7fe6afu));
            free(bus.bytes);
            return 1;
        }
    }
    printf("ancient cave occupied-cell count: %u exact counts passed across 0..256 cells\n",
           checks);
    free(bus.bytes);
    return 0;
}
