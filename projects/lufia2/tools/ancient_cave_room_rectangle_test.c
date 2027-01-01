#include "core/cpu_internal.h"
#include "lufia2/ancient_cave.h"
#include "cave/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, GRID_CELLS = 0x100, OBSTACLE = 0x7fu };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t InRectangle(unsigned cell, unsigned column, unsigned row,
                           unsigned width, unsigned height) {
    const unsigned x = cell & 0x0fu;
    const unsigned y = cell >> 4;
    return x >= column && x < column + width &&
           y >= row && y < row + height;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned cases = 0u;
    unsigned checks = 0u;
    for (unsigned column = 1u; column < 9u; ++column) {
        for (unsigned width = 1u; width <= 4u && column + width < 9u; ++width) {
            for (unsigned row = 4u; row < 15u; ++row) {
                for (unsigned height = 1u; height <= 4u && row + height < 15u;
                     ++height) {
                    Lufia2CpuState cpu = {0};
                    const uint8_t marker = (uint8_t)(1u + (cases % 7u));
                    const unsigned obstacle_cell = row * 16u + column;
                    for (unsigned cell = 0u; cell < GRID_CELLS; ++cell)
                        Write(&bus, CAVE_ROOM_GRID_LONG + cell, 0u);
                    Write(&bus, CAVE_ROOM_GRID_LONG + obstacle_cell, OBSTACLE);
                    Write(&bus, 0x24u, (uint8_t)width);
                    Write(&bus, 0x25u, (uint8_t)height);
                    Write(&bus, 0x26u, (uint8_t)column);
                    Write(&bus, 0x27u, (uint8_t)row);
                    Write(&bus, 0x54u, marker);
                    cpu.program_bank = 0x83u;
                    cpu.data_bank = 0x7fu;
                    cpu.stack = 0x1ff0u;
                    cpu.accumulator_is_8_bit = 1u;
                    const Lufia2ExecutionResult result =
                        Lufia2CaveFillRoomRectangle(&memory, &cpu);
                    if (result.flow != LUFIA2_EXECUTION_RETURNED ||
                        result.pc != 0x839ccau || cpu.stack != 0x1ff0u ||
                        cpu.program_bank != 0x83u) {
                        fprintf(stderr,
                            "room rectangle %u,%u %ux%u returned flow=%u pc=$%06X\n",
                            column, row, width, height, result.flow, result.pc);
                        free(bus.bytes);
                        return 1;
                    }
                    ++checks;
                    for (unsigned cell = 0u; cell < GRID_CELLS; ++cell) {
                        const uint8_t expected = cell == obstacle_cell ? OBSTACLE :
                            (InRectangle(cell, column, row, width, height) ? marker : 0u);
                        if (Read(&bus, CAVE_ROOM_GRID_LONG + cell) != expected) {
                            fprintf(stderr,
                                "room rectangle %u,%u %ux%u cell=$%02X actual=$%02X expected=$%02X\n",
                                column, row, width, height, cell,
                                Read(&bus, CAVE_ROOM_GRID_LONG + cell), expected);
                            free(bus.bytes);
                            return 1;
                        }
                        ++checks;
                    }
                    ++cases;
                }
            }
        }
    }
    printf("ancient cave room rectangles: %u valid rectangles and %u checks passed (grid bounds, empty-cell fill, obstacle preservation, 8x14 fit domain)\n",
           cases, checks);
    free(bus.bytes);
    return 0;
}
