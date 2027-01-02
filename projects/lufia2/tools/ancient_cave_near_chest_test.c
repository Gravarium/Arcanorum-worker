#include "lufia2/ancient_cave.h"
#include "cave/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, DP_TILE_COLUMN = 0x8fu, DP_TILE_ROW = 0x91u,
       DP_SCRATCH_A = 0x54u, DP_SCRATCH_B = 0x55u };
typedef struct Bus { uint8_t *bytes; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}
static void InitCpu(Lufia2CpuState *cpu) {
    memset(cpu, 0, sizeof(*cpu));
    cpu->program_bank = 0x83u;
    cpu->data_bank = 0x7fu;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
}

static int Probe(const Lufia2Memory *memory, Bus *bus, unsigned chest_count,
                 uint8_t chest_column, uint8_t chest_row, int expected_hit, uint16_t expected_x,
                 uint8_t expected_probe_column, uint8_t expected_probe_row) {
    bus->bytes[CAVE_CHEST_COUNT_LONG] = (uint8_t)chest_count;
    bus->bytes[CAVE_CHEST_COUNT_LONG + 1u] = 0u;
    if (chest_count) {
        bus->bytes[CAVE_CHEST_COLUMNS_LONG] = chest_column;
        bus->bytes[CAVE_CHEST_ROWS_LONG] = chest_row;
    }
    bus->bytes[DP_TILE_COLUMN] = 10u;
    bus->bytes[DP_TILE_ROW] = 20u;
    Lufia2CpuState cpu;
    InitCpu(&cpu);
    cpu.x = 0x1234u;
    const Lufia2ExecutionResult result = Lufia2CaveProbeNearbyChest(memory, &cpu);
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x839a9eu && cpu.stack == 0x1ff0u && cpu.x == expected_x &&
        cpu.carry == (uint8_t)expected_hit &&
        bus->bytes[DP_SCRATCH_A] == expected_probe_column &&
        bus->bytes[DP_SCRATCH_B] == expected_probe_row;
    if (!okay) {
        fprintf(stderr, "near chest target=(%u,%u) count=%u got C=%u scratch=(%u,%u) flow=%u pc=$%06X\n",
                chest_column, chest_row, chest_count, cpu.carry,
                bus->bytes[DP_SCRATCH_A], bus->bytes[DP_SCRATCH_B],
                result.flow, result.pc);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    static const uint8_t hit_positions[][2] = {
        {10u, 20u}, {9u, 20u}, {12u, 20u}, {10u, 19u}, {10u, 22u},
    };
    unsigned checks = 0u;
    for (unsigned i = 0u; i < sizeof(hit_positions) / sizeof(hit_positions[0]); ++i) {
        if (!Probe(&memory, &bus, 1u, hit_positions[i][0], hit_positions[i][1],
                   1, 0u, hit_positions[i][0], hit_positions[i][1])) {
            free(bus.bytes);
            return 1;
        }
        ++checks;
    }
    if (!Probe(&memory, &bus, 1u, 11u, 20u, 0, 1u, 10u, 22u) ||
        !Probe(&memory, &bus, 0u, 0u, 0u, 0, 0u, 10u, 22u)) {
        free(bus.bytes);
        return 1;
    }
    checks += 2u;
    printf("ancient cave nearby chest: %u checks passed (center, left, +2 column, up, +2 row, excluded +1, empty list)\n", checks);
    free(bus.bytes);
    return 0;
}
