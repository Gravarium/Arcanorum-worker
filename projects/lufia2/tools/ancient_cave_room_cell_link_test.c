#include "core/cpu_internal.h"
#include "lufia2/ancient_cave.h"
#include "cave/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, START_CELL = 0x55 };
typedef struct Bus {
    uint8_t *bytes;
    unsigned worklist_high_water;
    uint8_t track_worklist;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    const uint16_t offset = (uint16_t)address;
    bus->bytes[address & 0x00ffffffu] = value;
    if (bus->track_worklist && (uint8_t)(address >> 16u) == 0x7fu &&
        offset < 0x1000u && offset > bus->worklist_high_water)
        bus->worklist_high_water = offset;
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
    bus->worklist_high_water = 0u;
    bus->track_worklist = 1u;
    const Lufia2ExecutionResult result = Lufia2CaveLinkRoomCells(memory, &cpu);
    bus->track_worklist = 0u;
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

static int RunBinaryNeighborhoodSweep(Bus *bus, const Lufia2Memory *memory) {
    static const uint8_t neighborhood[9] = {
        0x44u, 0x45u, 0x46u, 0x54u, START_CELL,
        0x56u, 0x64u, 0x65u, 0x66u
    };
    for (unsigned pattern = 0u; pattern < 256u; ++pattern) {
        uint8_t present[CAVE_GRID_BYTES] = {0};
        uint8_t visited[CAVE_GRID_BYTES] = {0};
        uint8_t queue[CAVE_GRID_BYTES];
        unsigned head = 0u;
        unsigned tail = 0u;

        for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell)
            Write(bus, CAVE_ROOM_GRID_LONG + cell, 0u);
        for (unsigned cell = 0u; cell < 0x100u; ++cell)
            Write(bus, 0x7f0000u + cell, 0u);
        for (unsigned index = 0u; index < 0x100u; ++index)
            Write(bus, 0x7f0000u | (CAVE_LINKS + index), 0xeeu);
        Write(bus, CAVE_START_COLUMN_LONG, START_CELL);
        for (unsigned bit = 0u; bit < 8u; ++bit) {
            if (pattern & (1u << bit)) {
                const unsigned slot = bit < 4u ? bit : bit + 1u;
                const uint8_t cell = neighborhood[slot];
                present[cell] = 1u;
                Write(bus, CAVE_ROOM_GRID_LONG + cell, 1u);
            }
        }
        present[START_CELL] = 1u;
        Write(bus, CAVE_ROOM_GRID_LONG + START_CELL, 1u);

        visited[START_CELL] = 1u;
        queue[tail++] = START_CELL;
        while (head < tail) {
            const uint8_t current = queue[head++];
            const unsigned row = current >> 4u;
            const unsigned column = current & 0x0fu;
            const uint8_t neighbours[4] = {
                row > 0u ? (uint8_t)(current - 0x10u) : current,
                row < 15u ? (uint8_t)(current + 0x10u) : current,
                column < 15u ? (uint8_t)(current + 1u) : current,
                column > 0u ? (uint8_t)(current - 1u) : current
            };
            for (unsigned direction = 0u; direction < 4u; ++direction) {
                const uint8_t next = neighbours[direction];
                if (!present[next] || visited[next]) continue;
                visited[next] = 1u;
                queue[tail++] = next;
            }
        }

        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x83u;
        cpu.data_bank = 0x7fu;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        const Lufia2ExecutionResult result = Lufia2CaveLinkRoomCells(memory, &cpu);
        const uint16_t link_count = (uint16_t)(Read(bus, 0x2du) |
                                               ((uint16_t)Read(bus, 0x2eu) << 8));
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x839b72u ||
            cpu.program_bank != 0x83u || cpu.stack != 0x1ff0u || link_count != 0u) {
            fprintf(stderr, "3x3 pattern $%02X returned flow=%u pc=$%06X links=$%04X\n",
                    pattern, result.flow, result.pc, link_count);
            return 0;
        }
        for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell) {
            const uint8_t expected = present[cell]
                ? (uint8_t)(1u | (visited[cell] ? 0x80u : 0u)) : 0u;
            const uint8_t actual = Read(bus, CAVE_ROOM_GRID_LONG + cell);
            if (actual != expected) {
                fprintf(stderr,
                        "3x3 pattern $%02X cell $%02X=$%02X expected=$%02X\n",
                        pattern, cell, actual, expected);
                return 0;
            }
        }
    }
    return 1;
}

static int RunMixedNeighborhoodSweep(Bus *bus, const Lufia2Memory *memory) {
    static const uint8_t neighborhood[9] = {
        0x44u, 0x45u, 0x46u, 0x54u, START_CELL,
        0x56u, 0x64u, 0x65u, 0x66u
    };
    for (unsigned pattern = 0u; pattern < 6561u; ++pattern) {
        uint8_t ids[CAVE_GRID_BYTES] = {0};
        uint8_t visited[CAVE_GRID_BYTES] = {0};
        uint8_t queue[CAVE_GRID_BYTES];
        unsigned head = 0u;
        unsigned tail = 0u;
        unsigned encoded = pattern;

        for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell)
            Write(bus, CAVE_ROOM_GRID_LONG + cell, 0u);
        for (unsigned cell = 0u; cell < 0x100u; ++cell)
            Write(bus, 0x7f0000u + cell, 0u);
        for (unsigned index = 0u; index < 0x100u; ++index)
            Write(bus, 0x7f0000u | (CAVE_LINKS + index), 0xeeu);
        Write(bus, CAVE_START_COLUMN_LONG, START_CELL);
        for (unsigned bit = 0u; bit < 8u; ++bit) {
            const uint8_t id = (uint8_t)(encoded % 3u);
            encoded /= 3u;
            const unsigned slot = bit < 4u ? bit : bit + 1u;
            const uint8_t cell = neighborhood[slot];
            ids[cell] = id;
            Write(bus, CAVE_ROOM_GRID_LONG + cell, id);
        }
        ids[START_CELL] = 1u;
        Write(bus, CAVE_ROOM_GRID_LONG + START_CELL, 1u);

        visited[START_CELL] = 1u;
        queue[tail++] = START_CELL;
        while (head < tail) {
            const uint8_t current = queue[head++];
            const unsigned row = current >> 4u;
            const unsigned column = current & 0x0fu;
            const uint8_t neighbours[4] = {
                row > 0u ? (uint8_t)(current - 0x10u) : current,
                row < 15u ? (uint8_t)(current + 0x10u) : current,
                column < 15u ? (uint8_t)(current + 1u) : current,
                column > 0u ? (uint8_t)(current - 1u) : current
            };
            for (unsigned direction = 0u; direction < 4u; ++direction) {
                const uint8_t next = neighbours[direction];
                if (!ids[next] || visited[next]) continue;
                if (direction >= 2u && ids[next] != ids[current]) continue;
                visited[next] = 1u;
                queue[tail++] = next;
            }
        }

        Lufia2CpuState cpu = {0};
        cpu.program_bank = 0x83u;
        cpu.data_bank = 0x7fu;
        cpu.stack = 0x1ff0u;
        cpu.accumulator_is_8_bit = 1u;
        const Lufia2ExecutionResult result = Lufia2CaveLinkRoomCells(memory, &cpu);
        const uint16_t link_count = (uint16_t)(Read(bus, 0x2du) |
                                               ((uint16_t)Read(bus, 0x2eu) << 8));
        if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x839b72u ||
            cpu.program_bank != 0x83u || cpu.stack != 0x1ff0u || link_count > 6u) {
            fprintf(stderr, "mixed 3x3 pattern $%04X returned flow=%u pc=$%06X links=$%04X\n",
                    pattern, result.flow, result.pc, link_count);
            return 0;
        }
        for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell) {
            const uint8_t expected = ids[cell]
                ? (uint8_t)(ids[cell] | (visited[cell] ? 0x80u : 0u)) : 0u;
            const uint8_t actual = Read(bus, CAVE_ROOM_GRID_LONG + cell);
            if (actual != expected) {
                fprintf(stderr,
                        "mixed 3x3 pattern $%04X cell $%02X=$%02X expected=$%02X\n",
                        pattern, cell, actual, expected);
                return 0;
            }
        }
        uint8_t seen_links[CAVE_GRID_BYTES] = {0};
        for (uint16_t index = 0u; index < link_count; ++index) {
            const uint8_t upper = Read(bus, 0x7f0000u | (CAVE_LINKS + index));
            const uint8_t lower = (uint8_t)(upper + 0x10u);
            if (seen_links[upper] || !ids[upper] || !ids[lower] ||
                ids[upper] == ids[lower] || !visited[upper] || !visited[lower]) {
                fprintf(stderr,
                        "mixed 3x3 pattern $%04X invalid link[%u]=$%02X\n",
                        pattern, index, upper);
                return 0;
            }
            seen_links[upper] = 1u;
        }
    }
    return 1;
}

static int RunFullGridPattern(Bus *bus, const Lufia2Memory *memory,
                              unsigned pattern, unsigned *visited_count,
                              unsigned *link_count_out,
                              unsigned *worklist_high_water_out) {
    uint8_t ids[CAVE_GRID_BYTES];
    uint8_t visited[CAVE_GRID_BYTES] = {0};
    uint8_t queue[CAVE_GRID_BYTES];
    unsigned head = 0u;
    unsigned tail = 0u;
    for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell) {
        const unsigned row = cell >> 4u;
        const unsigned column = cell & 0x0fu;
        ids[cell] = pattern == 0u ? (uint8_t)(row % 2u + 1u)
                 : pattern == 1u ? (uint8_t)(column % 2u + 1u)
                                 : (uint8_t)((row + column) % 2u + 1u);
        Write(bus, CAVE_ROOM_GRID_LONG + cell, ids[cell]);
    }
    for (unsigned cell = 0u; cell < 0x100u; ++cell)
        Write(bus, 0x7f0000u + cell, 0u);
    for (unsigned index = 0u; index < 0x100u; ++index)
        Write(bus, 0x7f0000u | (CAVE_LINKS + index), 0xeeu);
    Write(bus, CAVE_START_COLUMN_LONG, START_CELL);

    visited[START_CELL] = 1u;
    queue[tail++] = START_CELL;
    while (head < tail) {
        const uint8_t current = queue[head++];
        const unsigned row = current >> 4u;
        const unsigned column = current & 0x0fu;
        const uint8_t neighbours[4] = {
            row > 0u ? (uint8_t)(current - 0x10u) : current,
            row < 15u ? (uint8_t)(current + 0x10u) : current,
            column < 15u ? (uint8_t)(current + 1u) : current,
            column > 0u ? (uint8_t)(current - 1u) : current
        };
        for (unsigned direction = 0u; direction < 4u; ++direction) {
            const uint8_t next = neighbours[direction];
            if (visited[next]) continue;
            if (direction >= 2u && ids[next] != ids[current]) continue;
            visited[next] = 1u;
            queue[tail++] = next;
        }
    }

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus->worklist_high_water = 0u;
    bus->track_worklist = 1u;
    const Lufia2ExecutionResult result = Lufia2CaveLinkRoomCells(memory, &cpu);
    bus->track_worklist = 0u;
    const uint16_t link_count = (uint16_t)(Read(bus, 0x2du) |
                                           ((uint16_t)Read(bus, 0x2eu) << 8));
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x839b72u ||
        cpu.program_bank != 0x83u || cpu.stack != 0x1ff0u || link_count > 240u ||
        bus->worklist_high_water >= 0x0100u) {
        fprintf(stderr, "full-grid pattern %u returned flow=%u pc=$%06X links=$%04X\n",
                pattern, result.flow, result.pc, link_count);
        return 0;
    }
    unsigned count = 0u;
    for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell) {
        const uint8_t expected = (uint8_t)(ids[cell] | (visited[cell] ? 0x80u : 0u));
        const uint8_t actual = Read(bus, CAVE_ROOM_GRID_LONG + cell);
        if (actual != expected) {
            fprintf(stderr, "full-grid pattern %u cell $%02X=$%02X expected=$%02X\n",
                    pattern, cell, actual, expected);
            return 0;
        }
        count += visited[cell] != 0u;
    }
    uint8_t seen_links[CAVE_GRID_BYTES] = {0};
    for (uint16_t index = 0u; index < link_count; ++index) {
        const uint8_t upper = Read(bus, 0x7f0000u | (CAVE_LINKS + index));
        const uint8_t lower = (uint8_t)(upper + 0x10u);
        if ((upper >> 4u) == 15u || seen_links[upper] || ids[upper] == ids[lower] ||
            !visited[upper] || !visited[lower]) {
            fprintf(stderr, "full-grid pattern %u invalid link[%u]=$%02X\n",
                    pattern, index, upper);
            return 0;
        }
        seen_links[upper] = 1u;
    }
    *visited_count = count;
    *link_count_out = link_count;
    *worklist_high_water_out = bus->worklist_high_water;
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
    {
        uint8_t cells[CAVE_GRID_BYTES];
        uint8_t room_ids[CAVE_GRID_BYTES];
        for (unsigned cell = 0u; cell < CAVE_GRID_BYTES; ++cell) {
            cells[cell] = (uint8_t)cell;
            room_ids[cell] = 1u;
        }
        if (!RunGraph(&bus, &memory, cells, room_ids, CAVE_GRID_BYTES, NULL, 0u))
            goto fail;
        ++checks;
        printf("ancient cave full-grid: 256 connected room cells visited; worklist max write offset $%04X\n",
               bus.worklist_high_water);
    }
    for (unsigned pattern = 0u; pattern < 3u; ++pattern) {
        static const unsigned expected_visits[3] = {256u, 16u, 16u};
        static const unsigned expected_links[3] = {240u, 0u, 15u};
        unsigned visited_count = 0u;
        unsigned link_count = 0u;
        unsigned worklist_high_water = 0u;
        if (!RunFullGridPattern(&bus, &memory, pattern, &visited_count,
                                &link_count, &worklist_high_water) ||
            visited_count != expected_visits[pattern] ||
            link_count != expected_links[pattern] ||
            worklist_high_water >= 0x0100u) goto fail;
        printf("ancient cave full-grid pattern %u: visited=%u links=%u worklist-max=$%04X\n",
               pattern, visited_count, link_count, worklist_high_water);
        ++checks;
    }
    if (!RunBinaryNeighborhoodSweep(&bus, &memory)) goto fail;
    checks += 256u;
    if (!RunMixedNeighborhoodSweep(&bus, &memory)) goto fail;
    checks += 6561u;
    printf("ancient cave room-cell linking: %u checks passed (eight directional fixtures, two multi-cell graphs, exhaustive 3x3 same-room and mixed-ID patterns)\n",
           checks);
    free(bus.bytes);
    return 0;
fail:
    free(bus.bytes);
    return 1;
}
