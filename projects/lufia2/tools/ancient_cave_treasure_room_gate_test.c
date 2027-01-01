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

static int CheckCase(Bus *bus, const Lufia2Memory *memory, uint8_t gate_draw,
                     uint8_t cell_draw, bool square, uint8_t expected_rng,
                     uint8_t expected_cell_value) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->m7a = 0u;
    bus->m7b = 0u;
    bus->m7a_high_next = false;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;

    bus->bytes[(0x7f0000u | CAVE_TREASURE_CELL)] = 0xa5u;
    if (square) {
        bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x11u)] = 0x81u;
        bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x12u)] = 0x81u;
        bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x21u)] = 0x81u;
        bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x22u)] = 0x81u;
    } else {
        bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x11u)] = 0x81u;
    }
    bus->bytes[RANDOM_TABLE + 1u] = gate_draw;
    bus->bytes[RANDOM_TABLE + 2u] = cell_draw;
    bus->bytes[RANDOM_INDEX] = 0u;

    CaveTreasureRoom(memory, &cpu);

    const uint8_t cell_value = bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x11u)];
    if (bus->bytes[RANDOM_INDEX] != expected_rng ||
        bus->bytes[(0x7f0000u | CAVE_TREASURE_CELL)] != 0xa5u ||
        cell_value != expected_cell_value || cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x83u || cpu.data_bank != 0x7fu) {
        fprintf(stderr, "treasure gate mismatch: gate=$%02X cell=$%02X square=%u rng=%u cellval=$%02X treasure=$%02X\n",
                gate_draw, cell_draw, square, bus->bytes[RANDOM_INDEX], cell_value,
                bus->bytes[(0x7f0000u | CAVE_TREASURE_CELL)]);
        return 0;
    }
    return 1;
}

static int CheckSuccess(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->m7a = 0u;
    bus->m7b = 0u;
    bus->m7a_high_next = false;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x11u)] = 1u;
    bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x12u)] = 1u;
    bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x21u)] = 1u;
    bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x22u)] = 1u;
    bus->bytes[0x7f0000u | CAVE_FLOOR] = 1u;
    bus->bytes[0x7f0000u | CAVE_START_COLUMN] = 0x70u;
    bus->bytes[0x7f0000u | CAVE_START_ROW] = 0x70u;
    bus->bytes[0x7f0000u | CAVE_STAIR_COLUMN] = 0x90u;
    bus->bytes[0x7f0000u | CAVE_STAIR_ROW] = 0x90u;
    for (unsigned index = 1u; index < 64u; ++index)
        bus->bytes[RANDOM_TABLE + index] = 0u;
    bus->bytes[RANDOM_INDEX] = 0u;

    CaveTreasureRoom(memory, &cpu);

    if (bus->bytes[0x7f0000u | CAVE_TREASURE_CELL] != 0x11u ||
        bus->bytes[0x7f0000u | CAVE_OBJECT_COUNT] != 1u ||
        bus->bytes[0x7f0000u | CAVE_CHEST_COUNT] != 1u ||
        bus->bytes[RANDOM_INDEX] != 45u || cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x83u || cpu.data_bank != 0x7fu) {
        fprintf(stderr, "treasure success mismatch: cell=$%02X objects=%u chests=%u RNG=%u\n",
                bus->bytes[0x7f0000u | CAVE_TREASURE_CELL],
                bus->bytes[0x7f0000u | CAVE_OBJECT_COUNT],
                bus->bytes[0x7f0000u | CAVE_CHEST_COUNT], bus->bytes[RANDOM_INDEX]);
        for (unsigned i = 0u; i < bus->bytes[0x7f0000u | CAVE_OBJECT_COUNT]; ++i) fprintf(stderr, " O%u=(%u,%u) size=%u\n", i, bus->bytes[0x7f0000u | (CAVE_OBJECT_COLUMNS+i)], bus->bytes[0x7f0000u | (CAVE_OBJECT_ROWS+i)], bus->bytes[0x7f0000u | (CAVE_OBJECT_SIZES+i)]);
        for (unsigned i = 0u; i < bus->bytes[0x7f0000u | CAVE_CHEST_COUNT]; ++i) fprintf(stderr, " C%u=(%u,%u)\n", i, bus->bytes[0x7f0000u | (CAVE_CHEST_COLUMNS+i)], bus->bytes[0x7f0000u | (CAVE_CHEST_ROWS+i)]);
        return 0;
    }
    return 1;
}

static int CheckObjectCapacity(Bus *bus, const Lufia2Memory *memory) {
    static const uint8_t steps[4] = {0u, 2u, 4u, 6u};
    static const uint8_t chest_column_raw[4] = {0u, 74u, 147u, 220u};
    static const uint8_t chest_row_raw[2] = {0u, 86u};
    uint8_t draws[57] = {0u};
    unsigned draw_count = 0u;

    draws[draw_count++] = 0u;
    draws[draw_count++] = 0u;
    for (unsigned object = 0u; object < CAVE_TREASURE_OBJECTS; ++object) {
        draws[draw_count++] = (uint8_t)(steps[object % 4u] * 32u);
        draws[draw_count++] = (uint8_t)(steps[object / 4u] * 32u);
        draws[draw_count++] = 0u;
    }
    for (unsigned chest = 0u; chest < CAVE_TREASURE_CHESTS; ++chest) {
        draws[draw_count++] = chest_column_raw[chest % 4u];
        draws[draw_count++] = chest_row_raw[chest / 4u];
    }
    if (draw_count != sizeof(draws)) return 0;

    memset(bus->bytes, 0, BUS_SIZE);
    bus->m7a = 0u;
    bus->m7b = 0u;
    bus->m7a_high_next = false;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x11u)] = 1u;
    bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x12u)] = 1u;
    bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x21u)] = 1u;
    bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x22u)] = 1u;
    bus->bytes[0x7f0000u | CAVE_FLOOR] = 1u;
    bus->bytes[0x7f0000u | CAVE_START_COLUMN] = 0x70u;
    bus->bytes[0x7f0000u | CAVE_START_ROW] = 0x70u;
    bus->bytes[0x7f0000u | CAVE_STAIR_COLUMN] = 0x90u;
    bus->bytes[0x7f0000u | CAVE_STAIR_ROW] = 0x90u;
    for (unsigned draw = 0u; draw < draw_count; ++draw)
        bus->bytes[RANDOM_TABLE + draw + 1u] = draws[draw];
    bus->bytes[RANDOM_INDEX] = 0u;

    CaveTreasureRoom(memory, &cpu);

    if (bus->bytes[0x7f0000u | CAVE_TREASURE_CELL] != 0x11u ||
        bus->bytes[0x7f0000u | CAVE_OBJECT_COUNT] != CAVE_TREASURE_OBJECTS ||
        bus->bytes[0x7f0000u | CAVE_CHEST_COUNT] != 7u ||
        bus->bytes[RANDOM_INDEX] != 2u || cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x83u || cpu.data_bank != 0x7fu) {
        fprintf(stderr, "object-capacity fixture mismatch: objects=%u chests=%u RNG=%u\n",
                bus->bytes[0x7f0000u | CAVE_OBJECT_COUNT],
                bus->bytes[0x7f0000u | CAVE_CHEST_COUNT], bus->bytes[RANDOM_INDEX]);
        return 0;
    }
    for (unsigned object = 0u; object < CAVE_TREASURE_OBJECTS; ++object) {
        const uint8_t expected_column = (uint8_t)(7u + steps[object % 4u]);
        const uint8_t expected_row = (uint8_t)(3u + steps[object / 4u]);
        if (bus->bytes[0x7f0000u | (CAVE_OBJECT_COLUMNS + object)] != expected_column ||
            bus->bytes[0x7f0000u | (CAVE_OBJECT_ROWS + object)] != expected_row ||
            bus->bytes[0x7f0000u | (CAVE_OBJECT_SIZES + object)] != 0u) {
            fprintf(stderr, "object placement mismatch at %u\n", object);
            return 0;
        }
    }
    return 1;
}

static int CheckMaximumSuccess(Bus *bus, const Lufia2Memory *memory) {
    static const uint8_t column_steps[4] = {0u, 2u, 4u, 6u};
    static const uint8_t row_steps[4] = {0u, 2u, 4u, 6u};
    static const uint8_t chest_column_raw[4] = {0u, 74u, 147u, 220u};
    static const uint8_t chest_row_raw[2] = {0u, 86u};
    uint8_t draws[44] = {0u};
    unsigned draw_count = 0u;

    draws[draw_count++] = 0u; /* treasure-room odds */
    draws[draw_count++] = 0u; /* candidate-cell odds */
    for (unsigned object = 0u; object < CAVE_TREASURE_OBJECTS; ++object) {
        draws[draw_count++] = (uint8_t)(column_steps[object % 4u] * 32u);
        draws[draw_count++] = (uint8_t)(row_steps[object / 4u] * 32u);
    }
    for (unsigned chest = 0u; chest < CAVE_TREASURE_CHESTS; ++chest) {
        draws[draw_count++] = chest_column_raw[chest % 4u];
        draws[draw_count++] = chest_row_raw[chest / 4u];
    }
    if (draw_count != sizeof(draws)) return 0;

    memset(bus->bytes, 0, BUS_SIZE);
    bus->m7a = 0u;
    bus->m7b = 0u;
    bus->m7a_high_next = false;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x11u)] = 1u;
    bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x12u)] = 1u;
    bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x21u)] = 1u;
    bus->bytes[0x7f0000u | (CAVE_ROOM_GRID + 0x22u)] = 1u;
    bus->bytes[0x7f0000u | CAVE_FLOOR] = 1u;
    bus->bytes[0x7f0000u | CAVE_START_COLUMN] = 0x70u;
    bus->bytes[0x7f0000u | CAVE_START_ROW] = 0x70u;
    bus->bytes[0x7f0000u | CAVE_STAIR_COLUMN] = 0x90u;
    bus->bytes[0x7f0000u | CAVE_STAIR_ROW] = 0x90u;
    bus->bytes[0x7f0000u | CAVE_OBJECT_COUNT] = 20u;
    for (unsigned object = 0u; object < 20u; ++object) {
        bus->bytes[0x7f0000u | (CAVE_OBJECT_COLUMNS + object)] =
            (uint8_t)(100u + object);
        bus->bytes[0x7f0000u | (CAVE_OBJECT_ROWS + object)] = 100u;
    }
    for (unsigned index = 0u; index < draw_count; ++index)
        bus->bytes[RANDOM_TABLE + index + 1u] = draws[index];
    bus->bytes[RANDOM_INDEX] = 0u;

    CaveTreasureRoom(memory, &cpu);

    if (bus->bytes[0x7f0000u | CAVE_TREASURE_CELL] != 0x11u ||
        bus->bytes[0x7f0000u | CAVE_OBJECT_COUNT] != 20u ||
        bus->bytes[0x7f0000u | CAVE_CHEST_COUNT] != CAVE_TREASURE_CHESTS ||
        bus->bytes[RANDOM_INDEX] != sizeof(draws) || cpu.stack != 0x1ff0u ||
        cpu.program_bank != 0x83u || cpu.data_bank != 0x7fu) {
        fprintf(stderr, "maximum treasure fixture mismatch: cell=$%02X objects=%u chests=%u RNG=%u\n",
                bus->bytes[0x7f0000u | CAVE_TREASURE_CELL],
                bus->bytes[0x7f0000u | CAVE_OBJECT_COUNT],
                bus->bytes[0x7f0000u | CAVE_CHEST_COUNT], bus->bytes[RANDOM_INDEX]);
        for (unsigned i = 0u; i < bus->bytes[0x7f0000u | CAVE_OBJECT_COUNT]; ++i) fprintf(stderr, " O%u=(%u,%u) size=%u\n", i, bus->bytes[0x7f0000u | (CAVE_OBJECT_COLUMNS+i)], bus->bytes[0x7f0000u | (CAVE_OBJECT_ROWS+i)], bus->bytes[0x7f0000u | (CAVE_OBJECT_SIZES+i)]);
        for (unsigned i = 0u; i < bus->bytes[0x7f0000u | CAVE_CHEST_COUNT]; ++i) fprintf(stderr, " C%u=(%u,%u)\n", i, bus->bytes[0x7f0000u | (CAVE_CHEST_COLUMNS+i)], bus->bytes[0x7f0000u | (CAVE_CHEST_ROWS+i)]);
        return 0;
    }
    for (unsigned chest = 0u; chest < CAVE_TREASURE_CHESTS; ++chest) {
        const uint8_t expected_column = (uint8_t)(8u + (chest % 4u) * 2u);
        const uint8_t expected_row = (uint8_t)(4u + (chest / 4u) * 2u);
        if (bus->bytes[0x7f0000u | (CAVE_CHEST_COLUMNS + chest)] != expected_column ||
            bus->bytes[0x7f0000u | (CAVE_CHEST_ROWS + chest)] != expected_row) {
            fprintf(stderr, "chest placement mismatch at %u: got=(%u,%u) expected=(%u,%u)\n",
                    chest, bus->bytes[0x7f0000u | (CAVE_CHEST_COLUMNS + chest)],
                    bus->bytes[0x7f0000u | (CAVE_CHEST_ROWS + chest)], expected_column,
                    expected_row);
            return 0;
        }
    }
    return 1;
}

int main(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;

    if (!CheckCase(&bus, &memory, 0x10u, 0u, false, 1u, 0x81u)) goto fail;
    ++checks; /* Odds gate fails; no scan/clear follows. */
    if (!CheckCase(&bus, &memory, 0u, 0u, false, 1u, 0x01u)) goto fail;
    ++checks; /* Gate passes, but no 2x2 equal-cell candidate exists. */
    if (!CheckCase(&bus, &memory, 0u, 0x80u, true, 2u, 0x01u)) goto fail;
    ++checks; /* Candidate roll fails after finding the synthetic square. */
    if (!CheckSuccess(&bus, &memory)) goto fail;
    ++checks;
    if (!CheckObjectCapacity(&bus, &memory)) goto fail;
    ++checks;
    if (!CheckMaximumSuccess(&bus, &memory)) goto fail;
    ++checks;

    printf("ancient cave treasure-room: %u cases passed (three gate failures, one-object success, 13-object/table-wrap success, eight-chest capacity success)\n",
           checks);
    free(bus.bytes);
    return 0;
fail:
    free(bus.bytes);
    return 1;
}
