#include "core/cpu_internal.h"
#include "lufia2/ancient_cave.h"
#include "cave/wram.h"
#include "system/dp_scratch.h"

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

static Lufia2CpuState NewCpu(void) {
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    return cpu;
}

static void ClearGrid(Bus *bus) {
    for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell)
        Write(bus, CAVE_ROOM_GRID_LONG + cell, 0u);
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    for (unsigned target = 0u; target <= 0xf0u; ++target) {
        ClearGrid(&bus);
        Write(&bus, CAVE_ROOM_GRID_LONG + target, 1u);
        Write(&bus, DP_SCRATCH_A, 1u);
        Lufia2CpuState cpu = NewCpu();
        const Lufia2ExecutionResult result =
            Lufia2CaveFindUnvisitedCell(&memory, &cpu);
        ++checks;
        if (result.flow != LUFIA2_EXECUTION_RETURNED ||
            result.pc != 0x839d33u || !cpu.carry || cpu.x != target ||
            cpu.stack != 0x1ff0u) {
            fprintf(stderr,
                    "single-cell target=$%02X returned flow=%u pc=$%06X X=$%04X C=%u\n",
                    target, result.flow, result.pc, cpu.x, cpu.carry);
            free(bus.bytes);
            return 1;
        }
    }

    static const uint8_t expected[] = {0xe0u, 0x80u, 0x20u};
    for (unsigned ordinal = 1u; ordinal <= 4u; ++ordinal) {
        ClearGrid(&bus);
        Write(&bus, CAVE_ROOM_GRID_LONG + 0x20u, 1u);
        Write(&bus, CAVE_ROOM_GRID_LONG + 0x80u, 2u);
        Write(&bus, CAVE_ROOM_GRID_LONG + 0xe0u, 3u);
        Write(&bus, CAVE_ROOM_GRID_LONG + 0xf0u, 0x85u);
        Write(&bus, CAVE_ROOM_GRID_LONG + 0xffu, 4u);
        Write(&bus, DP_SCRATCH_A, (uint8_t)ordinal);
        Lufia2CpuState cpu = NewCpu();
        const Lufia2ExecutionResult result =
            Lufia2CaveFindUnvisitedCell(&memory, &cpu);
        ++checks;
        if (ordinal <= 3u) {
            const uint8_t wanted = expected[ordinal - 1u];
            if (result.flow != LUFIA2_EXECUTION_RETURNED ||
                result.pc != 0x839d33u || !cpu.carry || cpu.x != wanted) {
                fprintf(stderr,
                        "ordinal %u returned flow=%u pc=$%06X X=$%04X wanted=$%02X\n",
                        ordinal, result.flow, result.pc, cpu.x, wanted);
                free(bus.bytes);
                return 1;
            }
        } else if (result.flow != LUFIA2_EXECUTION_RETURNED ||
                   result.pc != 0x839d38u || cpu.carry || cpu.x != 0xffffu) {
            fprintf(stderr,
                    "missing ordinal returned flow=%u pc=$%06X X=$%04X C=%u\n",
                    result.flow, result.pc, cpu.x, cpu.carry);
            free(bus.bytes);
            return 1;
        }
    }
    printf("ancient cave find cell: %u checks passed (all indices $00-$F0, descending ordinal order, marked-cell skip, row-$F skip, miss)\n",
           checks);
    free(bus.bytes);
    return 0;
}
