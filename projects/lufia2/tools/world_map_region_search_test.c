#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    RESOURCE_OFFSET = 0x8609ebu,
    RESOURCE_INDEX = 0x86ce36u,
    RESOURCE_POINTER = 0xcffcbcu,
    RESOURCE_BANK = 0x7eu,
    RESOURCE_BASE = 0x2000u,
    REGION_LIST = 0x2010u,
    REGION_SIZE = 9u,
    POINT_X = 0x58u,
    POINT_Y = 0x5au
};
typedef struct Bus { uint8_t *bytes; } Bus;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static void Set16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address] = (uint8_t)value;
    bus->bytes[address + 1u] = (uint8_t)(value >> 8);
}
static void SetRecord(Bus *bus, uint16_t base, uint8_t id,
                      uint8_t min_x, uint8_t min_y,
                      uint8_t max_x, uint8_t max_y) {
    const uint32_t address = ((uint32_t)RESOURCE_BANK << 16) | base;
    bus->bytes[address] = id;
    bus->bytes[address + 1u] = min_x;
    bus->bytes[address + 2u] = min_y;
    bus->bytes[address + 3u] = max_x;
    bus->bytes[address + 4u] = max_y;
}
static void Init(Bus *bus, uint8_t x, uint8_t y) {
    memset(bus->bytes, 0, BUS_SIZE);
    Set16(bus, RESOURCE_OFFSET, 0u);
    Set16(bus, RESOURCE_INDEX, 0u);
    bus->bytes[RESOURCE_POINTER] = (uint8_t)RESOURCE_BASE;
    bus->bytes[RESOURCE_POINTER + 1u] = (uint8_t)(RESOURCE_BASE >> 8);
    bus->bytes[RESOURCE_POINTER + 2u] = RESOURCE_BANK;
    Set16(bus, ((uint32_t)RESOURCE_BANK << 16) | (RESOURCE_BASE + 6u),
          REGION_LIST - RESOURCE_BASE);
    bus->bytes[POINT_X] = x;
    bus->bytes[POINT_Y] = y;
}
static int RunCase(Bus *bus, const Lufia2Memory *memory, const char *name,
                   uint8_t x, uint8_t y, uint16_t second_region,
                   uint8_t expected_carry, uint16_t expected_x) {
    Init(bus, x, y);
    SetRecord(bus, REGION_LIST, 1u, 10u, 20u, 12u, 25u);
    if (second_region) {
        SetRecord(bus, REGION_LIST + REGION_SIZE, 2u, 12u, 20u, 15u, 25u);
        SetRecord(bus, REGION_LIST + REGION_SIZE * 2u, 0x80u, 0u, 0u, 0u, 0u);
    } else {
        SetRecord(bus, REGION_LIST + REGION_SIZE, 0x80u, 0u, 0u, 0u, 0u);
    }
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2WorldMapRegionSearch(memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x869f12u && cpu.carry == expected_carry &&
        cpu.x == expected_x && cpu.data_bank == 0x86u && cpu.stack == 0x1ff0u &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit &&
        bus->bytes[0x10u] == RESOURCE_BANK;
    if (!ok) fprintf(stderr, "%s: flow=%u pc=$%06X C=%u X=$%04X DB=$%02X S=$%04X bank=$%02X\n",
        name, (unsigned)result.flow, (unsigned)result.pc, cpu.carry, cpu.x,
        cpu.data_bank, cpu.stack, bus->bytes[0x10u]);
    return ok;
}

static int RunCoordinateSweep(Bus *bus, const Lufia2Memory *memory,
                              unsigned *checks) {
    Init(bus, 0u, 0u);
    SetRecord(bus, REGION_LIST, 7u, 64u, 32u, 192u, 224u);
    SetRecord(bus, REGION_LIST + REGION_SIZE, 0x80u, 0u, 0u, 0u, 0u);
    for (unsigned x = 0u; x <= 0xffu; ++x) {
        for (unsigned y = 0u; y <= 0xffu; ++y) {
            bus->bytes[POINT_X] = (uint8_t)x;
            bus->bytes[POINT_Y] = (uint8_t)y;
            Lufia2CpuState cpu = {0};
            cpu.program_bank = 0x86u;
            cpu.data_bank = 0x86u;
            cpu.stack = 0x1ff0u;
            cpu.accumulator_is_8_bit = 1u;
            cpu.index_is_8_bit = 0u;
            const Lufia2ExecutionResult result =
                Lufia2WorldMapRegionSearch(memory, &cpu);
            const uint8_t inside = x >= 64u && x < 192u &&
                y >= 32u && y < 224u;
            const uint16_t expected_x = inside
                ? REGION_LIST : (uint16_t)(REGION_LIST + REGION_SIZE);
            if (result.flow != LUFIA2_EXECUTION_RETURNED ||
                result.pc != 0x869f12u || cpu.carry == inside ||
                cpu.x != expected_x || cpu.data_bank != 0x86u ||
                cpu.stack != 0x1ff0u || !cpu.accumulator_is_8_bit ||
                cpu.index_is_8_bit || bus->bytes[0x10u] != RESOURCE_BANK) {
                fprintf(stderr,
                        "region-coordinate sweep X/Y=$%02X/$%02X inside=%u flow=%u C=%u X=$%04X expectedX=$%04X\n",
                        x, y, inside, (unsigned)result.flow, cpu.carry,
                        cpu.x, expected_x);
                return 0;
            }
            ++*checks;
        }
    }
    return 1;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    checks += (unsigned)RunCase(&bus, &memory, "inside/lower edges", 10u, 20u,
        0u, 0u, REGION_LIST);
    checks += (unsigned)RunCase(&bus, &memory, "upper X exclusive/second hit", 12u, 21u,
        1u, 0u, REGION_LIST + REGION_SIZE);
    checks += (unsigned)RunCase(&bus, &memory, "upper Y exclusive/no hit", 11u, 25u,
        0u, 1u, REGION_LIST + REGION_SIZE);
    if (!RunCoordinateSweep(&bus, &memory, &checks)) {
        free(bus.bytes);
        return 1;
    }
    if (checks != 65539u) {
        fprintf(stderr, "world-map region search checks: %u/65539 passed\n", checks);
        free(bus.bytes);
        return 1;
    }
    printf("world-map region search checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
