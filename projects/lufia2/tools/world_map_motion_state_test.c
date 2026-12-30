#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    DISCARDED_MOTION_READ = 0x8616cfu,
    TERM_LOW = 0x861244u,
    TERM_HIGH = 0x861245u,
    TILE_X = 0x8611f2u,
    TILE_Y = 0x8611f4u,
    SAVED_TILE_X = 0x8611f6u,
    SAVED_TILE_Y = 0x8611f7u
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

static int RunSumCase(Bus *bus, const Lufia2Memory *memory,
                      uint8_t low_byte, uint8_t shared_byte,
                      uint8_t high_byte) {
    memset(bus->bytes, 0, BUS_SIZE);
    Set16(bus, DISCARDED_MOTION_READ, 0xbeefu);
    bus->bytes[TERM_LOW] = low_byte;
    bus->bytes[TERM_LOW + 1u] = shared_byte;
    bus->bytes[TERM_HIGH + 1u] = high_byte;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const uint16_t first = (uint16_t)(low_byte |
        (uint16_t)((uint16_t)shared_byte << 8));
    const uint16_t second = (uint16_t)(shared_byte |
        (uint16_t)((uint16_t)high_byte << 8));
    const uint32_t sum = (uint32_t)first + second;
    const Lufia2ExecutionResult result = Lufia2WorldMapSumMotionTerms(
        memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x86995au && cpu.accumulator == (uint16_t)sum &&
        cpu.carry == (sum > 0xffffu) && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && cpu.data_bank == 0x86u && cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr, "sum [$%02X,$%02X,$%02X] ($%04X+$%04X): A=$%04X C=%u pc=$%06X\n",
                low_byte, shared_byte, high_byte, first, second,
                cpu.accumulator, cpu.carry, (unsigned)result.pc);
    }
    return ok;
}

static int RunRememberTile(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->bytes[TILE_X] = 0x9au;
    bus->bytes[TILE_Y] = 0xbcu;
    bus->bytes[SAVED_TILE_X] = 0x11u;
    bus->bytes[SAVED_TILE_Y] = 0x22u;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2WorldMapRememberTilePosition(
        memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x869a50u && bus->bytes[SAVED_TILE_X] == 0x9au &&
        bus->bytes[SAVED_TILE_Y] == 0xbcu && cpu.data_bank == 0x86u &&
        cpu.stack == 0x1ff0u && cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
    if (!ok)
        fprintf(stderr, "remember tile: pc=$%06X saved=$%02X/$%02X\n",
                (unsigned)result.pc, bus->bytes[SAVED_TILE_X], bus->bytes[SAVED_TILE_Y]);
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    checks += (unsigned)RunSumCase(&bus, &memory, 0x00u, 0x00u, 0x00u);
    checks += (unsigned)RunSumCase(&bus, &memory, 0x34u, 0x21u, 0x43u);
    checks += (unsigned)RunSumCase(&bus, &memory, 0xffu, 0xffu, 0xffu);
    checks += (unsigned)RunSumCase(&bus, &memory, 0xffu, 0xffu, 0x00u);
    checks += (unsigned)RunSumCase(&bus, &memory, 0x00u, 0x80u, 0x7fu);
    checks += (unsigned)RunRememberTile(&bus, &memory);
    if (checks != 6u) {
        fprintf(stderr, "world-map motion state checks: %u/6 passed\n", checks);
        free(bus.bytes);
        return 1;
    }
    printf("world-map motion state checks: %u passed\n", checks);
    free(bus.bytes);
    return 0;
}
