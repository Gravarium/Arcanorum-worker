#include "core/cpu_internal.h"
#include "lufia2/ancient_cave.h"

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
    for (unsigned row = 4u; row < 15u; ++row) {
        for (unsigned column = 1u; column < 9u; ++column) {
            Lufia2CpuState cpu = {0};
            cpu.program_bank = 0x83u;
            cpu.stack = 0x1ff0u;
            cpu.accumulator_is_8_bit = 1u;
            cpu.accumulator = (uint16_t)((row << 4) | column);
            const Lufia2ExecutionResult result =
                Lufia2CaveResolveCellOrigin(&memory, &cpu);
            const uint16_t expected = (uint16_t)((column * 6u << 8) |
                                                  ((row - 1u) * 6u));
            ++checks;
            if (result.flow != LUFIA2_EXECUTION_RETURNED ||
                result.pc != 0x839b61u || cpu.stack != 0x1ff0u ||
                cpu.program_bank != 0x83u || cpu.accumulator != expected) {
                fprintf(stderr,
                        "cell origin row=%u col=%u returned flow=%u pc=$%06X A=$%04X expected=$%04X\n",
                        row, column, result.flow, result.pc, cpu.accumulator,
                        expected);
                free(bus.bytes);
                return 1;
            }
        }
    }
    printf("ancient cave cell origin: %u valid room cells passed (six-tile stride, row origin offset, caller state)\n",
           checks);
    free(bus.bytes);
    return 0;
}
