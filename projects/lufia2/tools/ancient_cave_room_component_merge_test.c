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
    Write(&bus, CAVE_ROOM_GRID_LONG + 0x55u, 3u);
    Write(&bus, CAVE_ROOM_GRID_LONG + 0x56u, 3u);
    Write(&bus, CAVE_ROOM_GRID_LONG + 0x77u, 0x85u);
    Write(&bus, 0x2au, 3u);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result = Lufia2CaveMergeRoomCells(&memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x839c9fu ||
        cpu.program_bank != 0x83u || cpu.stack != 0x1ff0u ||
        Read(&bus, CAVE_ROOM_GRID_LONG + 0x55u) != 3u ||
        Read(&bus, CAVE_ROOM_GRID_LONG + 0x56u) != 3u ||
        Read(&bus, CAVE_ROOM_GRID_LONG + 0x77u) != 5u ||
        Read(&bus, 0x2du) != 2u) {
        fprintf(stderr,
                "component merge returned flow=%u pc=$%06X cells=$%02X/$%02X other=$%02X count=$%02X\n",
                result.flow, result.pc,
                Read(&bus, CAVE_ROOM_GRID_LONG + 0x55u),
                Read(&bus, CAVE_ROOM_GRID_LONG + 0x56u),
                Read(&bus, CAVE_ROOM_GRID_LONG + 0x77u), Read(&bus, 0x2du));
        free(bus.bytes);
        return 1;
    }
    for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell)
        Write(&bus, CAVE_ROOM_GRID_LONG + cell, 0u);
    Write(&bus, CAVE_ROOM_GRID_LONG + 0x55u, 3u);
    Write(&bus, CAVE_ROOM_GRID_LONG + 0x77u, 0x85u);
    Write(&bus, 0x2au, 4u);
    cpu = (Lufia2CpuState){0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult missing =
        Lufia2CaveMergeRoomCells(&memory, &cpu);
    if (missing.flow != LUFIA2_EXECUTION_RETURNED || missing.pc != 0x839bedu ||
        cpu.stack != 0x1ff0u || Read(&bus, CAVE_ROOM_GRID_LONG + 0x55u) != 3u ||
        Read(&bus, CAVE_ROOM_GRID_LONG + 0x77u) != 0x85u) {
        fprintf(stderr,
                "missing component returned flow=%u pc=$%06X cells=$%02X/$%02X\n",
                missing.flow, missing.pc,
                Read(&bus, CAVE_ROOM_GRID_LONG + 0x55u),
                Read(&bus, CAVE_ROOM_GRID_LONG + 0x77u));
        free(bus.bytes);
        return 1;
    }
    printf("ancient cave room-component merge: connected two-cell flood fill/global mark cleanup and missing-ID early return passed\n");
    free(bus.bytes);
    return 0;
}
