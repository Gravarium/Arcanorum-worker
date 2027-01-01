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

    printf("ancient cave treasure-room gates: %u checks passed (odds rejection, no-candidate scan, candidate-roll rejection)\n",
           checks);
    free(bus.bytes);
    return 0;
fail:
    free(bus.bytes);
    return 1;
}
