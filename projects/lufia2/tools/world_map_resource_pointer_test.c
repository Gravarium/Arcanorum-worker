#include "core/cpu_internal.h"
#include "lufia2/world_map.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    BUS_SIZE = 1 << 24,
    RESOURCE_ID = 0x8609eau,
    RESOURCE_TABLE_OFFSET = 0x8609ebu,
    RESOURCE_INDEX_TABLE = 0x86ce36u,
    RESOURCE_SOURCE_TABLE = 0x86ce3bu,
    RESOURCE_SOURCE_BANKS = 0x86ce3du,
    RESOURCE_TILE_WORDS = 0x86ce3eu,
    RESOURCE_TILE_BANKS = 0x86ce40u,
    RESOURCE_POINTER_TABLE = 0xcffcbcu
};

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiplier_a;
    uint8_t multiplier_b;
    uint16_t product;
} Bus;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    if ((uint16_t)address == 0x4216u) return (uint8_t)bus->product;
    if ((uint16_t)address == 0x4217u) return (uint8_t)(bus->product >> 8);
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    if ((uint16_t)address == 0x4202u) bus->multiplier_a = value;
    else if ((uint16_t)address == 0x4203u) {
        bus->multiplier_b = value;
        bus->product = (uint16_t)(bus->multiplier_a * bus->multiplier_b);
    }
    bus->bytes[address & 0x00ffffffu] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}

static uint16_t Get16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        (uint16_t)((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}

static int RunCase(Bus *bus, const Lufia2Memory *memory, const char *name,
                   uint8_t resource_id, uint16_t row_offset, uint16_t resource_index,
                   uint16_t source_pointer, uint8_t source_bank,
                   uint16_t tile_word, uint8_t tile_bank,
                   uint16_t resource_pointer, uint8_t resource_bank) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->multiplier_a = 0u;
    bus->multiplier_b = 0u;
    bus->product = 0u;
    bus->bytes[RESOURCE_ID] = resource_id;
    Write16(bus, RESOURCE_TABLE_OFFSET, row_offset);
    Write16(bus, RESOURCE_INDEX_TABLE + row_offset, resource_index);
    Write16(bus, RESOURCE_SOURCE_TABLE + row_offset, source_pointer);
    bus->bytes[RESOURCE_SOURCE_BANKS + row_offset] = source_bank;
    Write16(bus, RESOURCE_TILE_WORDS + row_offset, tile_word);
    bus->bytes[RESOURCE_TILE_BANKS + row_offset] = tile_bank;
    const uint32_t pointer_entry = RESOURCE_POINTER_TABLE +
        (uint32_t)resource_index * 3u;
    Write16(bus, pointer_entry, resource_pointer);
    bus->bytes[pointer_entry + 2u] = resource_bank;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x86u;
    cpu.data_bank = 0x86u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult bind = Lufia2WorldMapBindResourcePointers(
        memory, &cpu);
    const int bind_ok = bind.flow == LUFIA2_EXECUTION_RETURNED &&
        bind.pc == 0x86ce31u && Get16(bus, RESOURCE_TABLE_OFFSET) == row_offset &&
        Get16(bus, 0x00dfu) == source_pointer &&
        Get16(bus, 0x00e3u) == (uint16_t)(source_pointer & 0x7fffu) &&
        bus->bytes[0x00e1u] == source_bank &&
        bus->bytes[0x00e4u] == (uint8_t)((source_pointer >> 8) & 0x7fu) &&
        bus->bytes[0x00e5u] == (uint8_t)(source_bank + 1u) &&
        Get16(bus, 0x00e7u) == tile_word &&
        Get16(bus, 0x00eau) == (uint16_t)(tile_word + 2u) &&
        Get16(bus, 0x00edu) == (uint16_t)(tile_word + 3u) &&
        bus->bytes[0x00e9u] == tile_bank &&
        bus->bytes[0x00ecu] == tile_bank && bus->bytes[0x00efu] == tile_bank;
    const Lufia2ExecutionResult result = Lufia2WorldMapResolveResourcePointer(
        memory, &cpu);
    const int ok = bind_ok && result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x869f54u && cpu.x == resource_pointer &&
        cpu.data_bank == resource_bank && bus->bytes[0x10u] == resource_bank &&
        cpu.stack == 0x1ff0u && !cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit && !cpu.decimal && !cpu.carry;
    if (!ok) fprintf(stderr,
        "%s: bind=%u/$%06X offset=$%04X src=$%04X/$%02X next=$%04X/$%02X/$%02X tile=$%04X,$%04X,$%04X banks=$%02X/$%02X/$%02X resolve=%u/$%06X X=$%04X bank=$%02X dp10=$%02X S=$%04X C=%u\n",
        name, bind_ok, (unsigned)bind.pc, Get16(bus, RESOURCE_TABLE_OFFSET),
        Get16(bus, 0x00dfu), bus->bytes[0x00e1u], Get16(bus, 0x00e3u),
        bus->bytes[0x00e4u], bus->bytes[0x00e5u], Get16(bus, 0x00e7u),
        Get16(bus, 0x00eau), Get16(bus, 0x00edu), bus->bytes[0x00e9u],
        bus->bytes[0x00ecu], bus->bytes[0x00efu], (unsigned)result.flow, (unsigned)result.pc,
        cpu.x, cpu.data_bank, bus->bytes[0x10u], cpu.stack, cpu.carry);
    return ok;
}

int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u), 0u, 0u, 0u};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    unsigned checks = 0u;
    checks += (unsigned)RunCase(&bus, &memory, "resource 0 / row 0 / index 0",
        0u, 0u, 0u, 0x1111u, 0x7eu, 0x2220u, 0x7eu, 0x1234u, 0x7eu);
    checks += (unsigned)RunCase(&bus, &memory, "resource 1 / row 1 / index 1",
        1u, 18u, 1u, 0x2345u, 0x7du, 0x3300u, 0x7fu, 0xabcdu, 0x7fu);
    checks += (unsigned)RunCase(&bus, &memory, "resource 255 / nonzero triple index",
        255u, 255u * 18u, 0x0234u, 0x4567u, 0x6eu, 0x4400u, 0x6eu,
        0x7654u, 0x7du);
    free(bus.bytes);
    if (checks != 3u) {
        fprintf(stderr, "world-map resource pointer checks: %u/3 passed\n", checks);
        return 1;
    }
    puts("world-map resource pointer checks: 3 passed (resource ID, 18-byte bind, triple index, bank)");
    return 0;
}
