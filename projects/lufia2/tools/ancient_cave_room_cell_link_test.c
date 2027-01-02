#include "core/cpu_internal.h"
#include "lufia2/ancient_cave.h"
#include "cave/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, START_CELL = 0x55 };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static int RunCase(Bus *bus, const Lufia2Memory *memory, unsigned neighbour,
                   uint8_t neighbour_id, unsigned expect_link,
                   uint8_t expected_link_cell, unsigned expect_visited) {
    for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell)
        Write(bus, CAVE_ROOM_GRID_LONG + cell, 0u);
    for (unsigned cell = 0u; cell < 8u; ++cell)
        Write(bus, 0x7f0000u + cell, 0u);
    for (unsigned i = 0u; i < 8u; ++i)
        Write(bus, 0x7f0000u | (CAVE_LINKS + i), 0xeeu);
    Write(bus, CAVE_START_COLUMN_LONG, START_CELL);
    Write(bus, CAVE_ROOM_GRID_LONG + START_CELL, 1u);
    Write(bus, CAVE_ROOM_GRID_LONG + neighbour, neighbour_id);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result = Lufia2CaveLinkRoomCells(memory, &cpu);
    const uint16_t link_count = (uint16_t)(Read(bus, 0x2du) |
                                           ((uint16_t)Read(bus, 0x2eu) << 8));
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x839b72u ||
        cpu.program_bank != 0x83u || cpu.stack != 0x1ff0u ||
        Read(bus, CAVE_ROOM_GRID_LONG + START_CELL) != 0x81u ||
        Read(bus, CAVE_ROOM_GRID_LONG + neighbour) !=
            (uint8_t)(neighbour_id | (expect_visited ? 0x80u : 0u)) ||
        link_count != expect_link ||
        (expect_link && Read(bus, 0x7f0000u | CAVE_LINKS) != expected_link_cell)) {
        fprintf(stderr,
                "cell-link neighbour=$%02X returned flow=%u pc=$%06X start=$%02X next=$%02X count=$%04X\n",
                neighbour, result.flow, result.pc,
                Read(bus, CAVE_ROOM_GRID_LONG + START_CELL),
                Read(bus, CAVE_ROOM_GRID_LONG + neighbour), link_count);
        return 0;
    }
    return 1;
}

static int RunGraph(Bus *bus, const Lufia2Memory *memory,
                    const uint8_t *cells, const uint8_t *room_ids,
                    size_t cell_count, const uint8_t *expected_links,
                    size_t expected_link_count) {
    for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell)
        Write(bus, CAVE_ROOM_GRID_LONG + cell, 0u);
    for (unsigned cell = 0u; cell < 0x100u; ++cell)
        Write(bus, 0x7f0000u + cell, 0u);
    for (unsigned index = 0u; index < 0x100u; ++index)
        Write(bus, 0x7f0000u | (CAVE_LINKS + index), 0xeeu);
    Write(bus, CAVE_START_COLUMN_LONG, START_CELL);
    for (size_t index = 0u; index < cell_count; ++index)
        Write(bus, CAVE_ROOM_GRID_LONG + cells[index], room_ids[index]);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result = Lufia2CaveLinkRoomCells(memory, &cpu);
    const uint16_t link_count = (uint16_t)(Read(bus, 0x2du) |
                                           ((uint16_t)Read(bus, 0x2eu) << 8));
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x839b72u ||
        cpu.program_bank != 0x83u || cpu.stack != 0x1ff0u ||
        link_count != expected_link_count) {
        fprintf(stderr, "room graph returned flow=%u pc=$%06X links=$%04X expected=%zu\n",
                result.flow, result.pc, link_count, expected_link_count);
        return 0;
    }
    for (size_t index = 0u; index < cell_count; ++index) {
        const uint8_t actual = Read(bus, CAVE_ROOM_GRID_LONG + cells[index]);
        if (actual != (uint8_t)(room_ids[index] | 0x80u)) {
            fprintf(stderr, "room graph cell $%02X=$%02X expected=$%02X\n",
                    cells[index], actual, (uint8_t)(room_ids[index] | 0x80u));
            return 0;
        }
    }
    for (size_t index = 0u; index < expected_link_count; ++index) {
        const uint8_t actual = Read(bus, 0x7f0000u | (CAVE_LINKS + index));
        if (actual != expected_links[index]) {
            fprintf(stderr, "room graph link[%zu]=$%02X expected=$%02X\n",
                    index, actual, expected_links[index]);
            return 0;
        }
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    if (!RunCase(&bus, &memory, 0x45u, 2u, 1u, 0x45u, 1u)) goto fail;
    ++checks;
    if (!RunCase(&bus, &memory, 0x65u, 2u, 1u, START_CELL, 1u)) goto fail;
    ++checks;
    if (!RunCase(&bus, &memory, 0x56u, 1u, 0u, 0u, 1u)) goto fail;
    ++checks;
    if (!RunCase(&bus, &memory, 0x54u, 1u, 0u, 0u, 1u)) goto fail;
    ++checks;
    if (!RunCase(&bus, &memory, 0x56u, 2u, 0u, 0u, 0u)) goto fail;
    ++checks;
    if (!RunCase(&bus, &memory, 0x54u, 2u, 0u, 0u, 0u)) goto fail;
    ++checks;
    if (!RunCase(&bus, &memory, 0x45u, 1u, 0u, 0u, 1u)) goto fail;
    ++checks;
    if (!RunCase(&bus, &memory, 0x65u, 1u, 0u, 0u, 1u)) goto fail;
    ++checks;
    {
        const uint8_t cells[] = {START_CELL, 0x45u, 0x65u};
        const uint8_t room_ids[] = {1u, 2u, 3u};
        const uint8_t links[] = {0x45u, START_CELL};
        if (!RunGraph(&bus, &memory, cells, room_ids, 3u, links, 2u)) goto fail;
        ++checks;
    }
    {
        const uint8_t cells[] = {START_CELL, 0x56u, 0x65u, 0x66u};
        const uint8_t room_ids[] = {1u, 1u, 1u, 1u};
        if (!RunGraph(&bus, &memory, cells, room_ids, 4u, NULL, 0u)) goto fail;
        ++checks;
    }
    printf("ancient cave room-cell linking: %u fixtures passed (directional neighbor rules, three-cell vertical cross-room chain, same-room 2x2 loop, visited marking and actual link output)\n",
           checks);
    free(bus.bytes);
    return 0;
fail:
    free(bus.bytes);
    return 1;
}
