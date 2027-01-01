#include "lufia2/ancient_cave.h"
#include "cave/wram.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, RANDOM_TABLE = 0x800521u,
       RANDOM_INDEX = 0x800559u };
typedef struct Bus {
    uint8_t *bytes;
    uint16_t multiplier_a;
    uint8_t multiplier_b;
    uint8_t multiplier_a_high_next;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x2135u)
        return (uint8_t)(((uint32_t)bus->multiplier_a * bus->multiplier_b) >> 8);
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    if ((address & 0xffffu) == 0x211bu) {
        if (bus->multiplier_a_high_next)
            bus->multiplier_a = (uint16_t)((bus->multiplier_a & 0x00ffu) |
                                            ((uint16_t)value << 8));
        else
            bus->multiplier_a = (uint16_t)((bus->multiplier_a & 0xff00u) | value);
        bus->multiplier_a_high_next ^= 1u;
    } else if ((address & 0xffffu) == 0x211cu) {
        bus->multiplier_b = value;
    }
    bus->bytes[address & 0x00ffffffu] = value;
}

static void Prepare(Bus *bus, uint8_t raw_random, unsigned occupied_count,
                    const uint8_t *cells, const uint8_t *values,
                    unsigned cell_count) {
    for (unsigned i = 0u; i < CAVE_GRID_BYTES; ++i)
        Write(bus, CAVE_ROOM_GRID_LONG + i, 0u);
    for (unsigned i = 0u; i < cell_count; ++i)
        Write(bus, CAVE_ROOM_GRID_LONG + cells[i], values[i]);
    Write(bus, 0x7fe6afu, (uint8_t)occupied_count);
    Write(bus, RANDOM_INDEX, 0u);
    Write(bus, RANDOM_TABLE + 1u, raw_random);
    bus->multiplier_a = 0u;
    bus->multiplier_b = 0u;
    bus->multiplier_a_high_next = 0u;
}

static int CheckPick(Bus *bus, const Lufia2Memory *memory, uint8_t random,
                     unsigned count, const uint8_t *cells,
                     const uint8_t *values, unsigned cell_count,
                     uint16_t expected_x, uint8_t expected_carry) {
    Prepare(bus, random, count, cells, values, cell_count);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2CavePickUnvisitedCell(memory, &cpu);
    if (result.flow != LUFIA2_EXECUTION_RETURNED || result.pc != 0x839d22u ||
        cpu.program_bank != 0x83u || cpu.data_bank != 0x7fu ||
        cpu.stack != 0x1ff0u || cpu.x != expected_x ||
        cpu.carry != expected_carry || Read(bus, RANDOM_INDEX) != 1u) {
        fprintf(stderr,
                "pick random=$%02X count=%u returned flow=%u pc=$%06X X=$%04X C=%u idx=$%02X expected X=$%04X C=%u\n",
                random, count, result.flow, result.pc, cpu.x, cpu.carry,
                Read(bus, RANDOM_INDEX), expected_x, expected_carry);
        return 0;
    }
    return 1;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    static const uint8_t cells[] = {0x20u, 0x80u, 0xe0u};
    static const uint8_t room_ids[] = {1u, 2u, 3u};
    static const uint8_t marked[] = {1u, 0x82u, 3u};
    unsigned checks = 0u;
    if (!CheckPick(&bus, &memory, 0u, 3u, cells, room_ids, 3u, 0xe0u, 1u))
        goto fail;
    ++checks;
    if (!CheckPick(&bus, &memory, 0xffu, 3u, cells, room_ids, 3u, 0x20u, 1u))
        goto fail;
    ++checks;
    if (!CheckPick(&bus, &memory, 0xffu, 3u, cells, marked, 3u, 0xe0u, 1u))
        goto fail;
    ++checks;
    if (!CheckPick(&bus, &memory, 0u, 1u, cells, (const uint8_t[]){0x81u},
                   1u, 0xffffu, 0u))
        goto fail;
    ++checks;
    printf("ancient cave pick cell: %u fixtures passed (random rank, reverse scan, fallback after marked-cell miss, empty eligible set)\n",
           checks);
    free(bus.bytes);
    return 0;
fail:
    free(bus.bytes);
    return 1;
}
