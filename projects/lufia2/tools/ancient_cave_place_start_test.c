#include "../upstream/Lufia2SNESRecomp/lib/lufia2-decomp/src/cave/ancient_cave.c"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, RANDOM_TABLE = 0x800521u, RANDOM_INDEX = 0x800559u };

typedef struct Bus {
    uint8_t *bytes;
    uint16_t m7a;
    uint8_t m7b;
    bool m7a_high_next;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    const uint16_t reg = (uint16_t)address;
    if (reg == 0x2135u)
        return (uint8_t)(((uint32_t)bus->m7a * bus->m7b) >> 8);
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    const uint16_t reg = (uint16_t)address;
    if (reg == 0x211bu) {
        if (bus->m7a_high_next)
            bus->m7a = (uint16_t)((bus->m7a & 0x00ffu) | ((uint16_t)value << 8));
        else
            bus->m7a = (uint16_t)((bus->m7a & 0xff00u) | value);
        bus->m7a_high_next = !bus->m7a_high_next;
    } else if (reg == 0x211cu) {
        bus->m7b = value;
    }
    bus->bytes[address & 0x00ffffffu] = value;
}

int main(void) {
    static const uint8_t cells[] = {0x11u, 0x21u, 0x43u, 0x65u, 0x87u};
    static const uint8_t values[] = {1u, 1u, 2u, 3u, 4u};
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;

    for (unsigned index = 0u; index < sizeof(cells); ++index)
        bus.bytes[0x7f0000u | (CAVE_ROOM_GRID + cells[index])] = values[index];
    bus.bytes[0x7f0000u | CAVE_LINKS] = 0x11u;
    bus.bytes[0x7f0000u | (CAVE_LINKS + 1u)] = 0xffu;
    for (unsigned index = 1u; index < 20u; ++index)
        bus.bytes[RANDOM_TABLE + index] = 0xffu;

    CavePlaceStart(&memory, &cpu);

    const uint8_t start_column = bus.bytes[CAVE_START_COLUMN_LONG];
    const uint8_t start_row = bus.bytes[CAVE_START_ROW_LONG];
    const uint8_t stair_column = bus.bytes[CAVE_STAIR_COLUMN_LONG];
    const uint8_t stair_row = bus.bytes[CAVE_STAIR_ROW_LONG];
    bool start_matches = false;
    bool stair_matches = false;
    for (unsigned index = 0u; index < sizeof(cells); ++index) {
        const uint8_t cell = cells[index];
        const uint8_t column = cell & 0x0fu;
        const uint8_t row = cell >> 4;
        const uint8_t expected_start_column = (uint8_t)(6u * column + 2u);
        const uint8_t expected_start_row = (uint8_t)(6u * (row - 1u) + 3u);
        const uint8_t expected_stair_column = (uint8_t)(6u * column + 2u);
        if (start_column == expected_start_column && start_row == expected_start_row)
            start_matches = true;
        if (stair_column == expected_stair_column && stair_row == expected_start_row)
            stair_matches = true;
    }
    unsigned checks = 0u;
    if (!start_matches || !stair_matches ||
        bus.bytes[WRAM_FIELD_DESTINATION_X] != start_column ||
        bus.bytes[WRAM_FIELD_DESTINATION_Y] != start_row ||
        bus.bytes[CAVE_LINK_MARK_A_LONG] != 0xffu ||
        bus.bytes[CAVE_LINK_MARK_B_LONG] != 0xffu ||
        bus.bytes[RANDOM_INDEX] != 3u ||
        bus.bytes[0x7fe6afu] != sizeof(cells) ||
        (start_column == stair_column && start_row == stair_row) ||
        cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x83u || cpu.data_bank != 0x7fu) {
        fprintf(stderr, "start placement mismatch: start=(%u,%u) stairs=(%u,%u) idx=%u DB=$%02X\n",
                start_column, start_row, stair_column, stair_row,
                bus.bytes[RANDOM_INDEX], cpu.data_bank);
        free(bus.bytes);
        return 1;
    }
    checks += 8u;
    for (unsigned index = 0u; index < sizeof(cells); ++index) {
        if (bus.bytes[0x7f0000u | (CAVE_ROOM_GRID + cells[index])] & CAVE_CELL_MARKED) {
            fprintf(stderr, "visited mark remained at cell $%02X\n", cells[index]);
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    printf("ancient cave start placement: %u checks passed (cell count, start/stair positions, link marks, clear-visited and CPU state)\n",
           checks);
    free(bus.bytes);
    return 0;
}
