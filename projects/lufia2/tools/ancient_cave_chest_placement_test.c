#include "lufia2/ancient_cave.h"
#include "cave/wram.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, RANDOM_TABLE = 0x800521u, RANDOM_INDEX = 0x800559u };
typedef struct Bus { uint8_t *bytes; uint16_t m7a; uint8_t m7b; bool high; } Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x2135u)
        return (uint8_t)(((uint32_t)bus->m7a * bus->m7b) >> 8);
    return bus->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x211bu) {
        if (bus->high) bus->m7a = (uint16_t)((bus->m7a & 0x00ffu) | ((uint16_t)value << 8));
        else bus->m7a = (uint16_t)((bus->m7a & 0xff00u) | value);
        bus->high = !bus->high;
    } else if ((address & 0xffffu) == 0x211cu) bus->m7b = value;
    bus->bytes[address & 0x00ffffffu] = value;
}
static void Init(Bus *bus, Lufia2CpuState *cpu) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->m7a = 0u;
    bus->m7b = 0u;
    bus->high = false;
    memset(cpu, 0, sizeof(*cpu));
    cpu->program_bank = 0x83u;
    cpu->data_bank = 0x7fu;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->accumulator = 0x54u; /* cell row 5, column 4 -> tile origin (24,24) */
    bus->bytes[CAVE_STAIR_COLUMN_LONG] = 0u;
    bus->bytes[CAVE_STAIR_ROW_LONG] = 0u;
    bus->bytes[CAVE_START_COLUMN_LONG] = 0u;
    bus->bytes[CAVE_START_ROW_LONG] = 0u;
    bus->bytes[RANDOM_INDEX] = 0u;
    bus->bytes[RANDOM_TABLE + 1u] = 0xffu;
    bus->bytes[RANDOM_TABLE + 2u] = 0xffu;
}
static void PrepareRandomPair(Bus *bus, Lufia2CpuState *cpu,
                              uint8_t first_draw, uint8_t second_draw) {
    bus->m7a = 0u;
    bus->m7b = 0u;
    bus->high = false;
    bus->bytes[CAVE_OBJECT_COUNT_LONG] = 0u;
    bus->bytes[CAVE_OBJECT_COUNT_LONG + 1u] = 0u;
    bus->bytes[CAVE_CHEST_COUNT_LONG] = 0u;
    bus->bytes[CAVE_CHEST_COUNT_LONG + 1u] = 0u;
    bus->bytes[CAVE_STAIR_COLUMN_LONG] = 0u;
    bus->bytes[CAVE_STAIR_ROW_LONG] = 0u;
    bus->bytes[CAVE_START_COLUMN_LONG] = 0u;
    bus->bytes[CAVE_START_ROW_LONG] = 0u;
    bus->bytes[RANDOM_INDEX] = 0u;
    bus->bytes[RANDOM_TABLE + 1u] = first_draw;
    bus->bytes[RANDOM_TABLE + 2u] = second_draw;
    memset(cpu, 0, sizeof(*cpu));
    cpu->program_bank = 0x83u;
    cpu->data_bank = 0x7fu;
    cpu->stack = 0x1ff0u;
    cpu->accumulator_is_8_bit = 1u;
    cpu->accumulator = 0x54u;
}
static int Run(const char *name, const Lufia2Memory *memory, Bus *bus,
               Lufia2CpuState *cpu, uint8_t expected_carry,
               uint8_t expected_count, uint8_t expected_rng,
               uint8_t expected_column, uint8_t expected_row) {
    const Lufia2ExecutionResult result = Lufia2CaveTryPlaceRoomChest(memory, cpu);
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x839b17u && cpu->stack == 0x1ff0u &&
        cpu->carry == expected_carry &&
        bus->bytes[CAVE_CHEST_COUNT_LONG] == expected_count &&
        bus->bytes[RANDOM_INDEX] == expected_rng &&
        bus->bytes[CAVE_CHEST_COLUMNS_LONG] == expected_column &&
        bus->bytes[CAVE_CHEST_ROWS_LONG] == expected_row;
    if (!okay) {
        fprintf(stderr, "%s: flow=%u pc=$%06X C=%u count=%u rng=%u chest=(%u,%u)\n",
                name, result.flow, result.pc, cpu->carry,
                bus->bytes[CAVE_CHEST_COUNT_LONG], bus->bytes[RANDOM_INDEX],
                bus->bytes[CAVE_CHEST_COLUMNS_LONG], bus->bytes[CAVE_CHEST_ROWS_LONG]);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {0};
    bus.bytes = calloc(BUS_SIZE, 1u);
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu;
    unsigned checks = 0u;

    Init(&bus, &cpu);
    if (!Run("accepted room candidate", &memory, &bus, &cpu, 0u, 1u, 2u, 32u, 33u)) goto fail;
    ++checks;

    Init(&bus, &cpu);
    bus.bytes[RANDOM_TABLE + 1u] = 0u;
    bus.bytes[RANDOM_TABLE + 2u] = 0u;
    if (!Run("lower random bounds", &memory, &bus, &cpu, 0u, 1u, 2u, 26u, 28u)) goto fail;
    ++checks;

    Init(&bus, &cpu);
    bus.bytes[CAVE_OBJECT_COUNT_LONG] = 1u;
    bus.bytes[CAVE_OBJECT_COLUMNS_LONG] = 32u;
    bus.bytes[CAVE_OBJECT_ROWS_LONG] = 33u;
    if (!Run("object collision", &memory, &bus, &cpu, 1u, 0u, 2u, 0u, 0u)) goto fail;
    ++checks;

    Init(&bus, &cpu);
    bus.bytes[CAVE_STAIR_COLUMN_LONG] = 32u;
    bus.bytes[CAVE_STAIR_ROW_LONG] = 33u;
    if (!Run("stair collision", &memory, &bus, &cpu, 1u, 0u, 2u, 0u, 0u)) goto fail;
    ++checks;

    Init(&bus, &cpu);
    bus.bytes[CAVE_CHEST_COUNT_LONG] = 1u;
    bus.bytes[CAVE_CHEST_COLUMNS_LONG] = 31u;
    bus.bytes[CAVE_CHEST_ROWS_LONG] = 33u;
    if (!Run("nearby chest collision", &memory, &bus, &cpu, 1u, 1u, 2u, 31u, 33u)) goto fail;
    ++checks;

    Init(&bus, &cpu);
    bus.bytes[CAVE_CHEST_COUNT_LONG] = 8u;
    if (!Run("full chest list", &memory, &bus, &cpu, 1u, 8u, 0u, 0u, 0u)) goto fail;
    ++checks;

    for (unsigned first = 0u; first < 256u; ++first) {
        for (unsigned second = 0u; second < 256u; ++second) {
            PrepareRandomPair(&bus, &cpu, (uint8_t)first, (uint8_t)second);
            const uint8_t column = (uint8_t)(26u + (7u * first) / 256u);
            const uint8_t row = (uint8_t)(28u + (6u * second) / 256u);
            if (!Run("exhaustive random pair", &memory, &bus, &cpu,
                     0u, 1u, 2u, column, row)) goto fail;
            ++checks;
        }
    }

    printf("ancient cave chest placement: %u checks passed (six composed paths plus all 65,536 pairs of random input bytes)\n", checks);
    free(bus.bytes);
    return 0;
fail:
    free(bus.bytes);
    return 1;
}
