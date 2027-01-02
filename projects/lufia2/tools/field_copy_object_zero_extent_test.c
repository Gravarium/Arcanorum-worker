#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, LAYER_BASE = 0x0100u,
       TILE_LIMIT = 262144u };

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint16_t product;
    uint8_t count_tile_writes;
    uint32_t tile_writes;
} Bus;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16u);
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) &&
        (uint16_t)address < 0x2000u)
        return 0x7e0000u | (uint16_t)address;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    const Bus *bus = context;
    if ((uint16_t)address == 0x4216u) return (uint8_t)bus->product;
    if ((uint16_t)address == 0x4217u) return (uint8_t)(bus->product >> 8u);
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address = Canonical(address);
    if ((uint16_t)address == 0x4202u) bus->multiply_a = value;
    if ((uint16_t)address == 0x4203u)
        bus->product = (uint16_t)bus->multiply_a * value;
    if (bus->count_tile_writes && (address >> 16u) == 0x7fu)
        ++bus->tile_writes;
    bus->bytes[address] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t width, uint8_t height, uint32_t expected_words,
                   Lufia2ExecutionFlow expected_flow, uint32_t expected_pc,
                   uint8_t expected_db, uint16_t expected_stack) {
    memset(bus->bytes, 0, BUS_SIZE);
    bus->tile_writes = 0u;
    Write(bus, WRAM_FIELD_SECTION_WIDTH, 4u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_WIDTH, width);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_HEIGHT, height);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_FLAGS, 1u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_SOURCE_X, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_SOURCE_Y, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_PENDING_OBJECT_X, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_PENDING_OBJECT_Y, 0u);
    Write16(bus, 0x7f0000u | WRAM_FIELD_LAYER_CELL_BASE, LAYER_BASE);
    for (unsigned layer = 0u; layer < 4u; ++layer)
        Write16(bus, 0x7f0000u |
            (uint16_t)(WRAM_FIELD_LAYER_SECTION_WORD + layer * 2u), 0u);
    Write(bus, 0x838c82u, 1u);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    bus->count_tile_writes = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldCopyObjectTiles(memory, &cpu);
    bus->count_tile_writes = 0u;
    const int ok = result.flow == expected_flow && result.pc == expected_pc &&
        bus->tile_writes == expected_words * 2u &&
        cpu.data_bank == expected_db && cpu.stack == expected_stack;
    if (!ok)
        fprintf(stderr,
            "zero extent %ux%u: flow=%u pc=$%06X writes=%u expected=%u DB=$%02X S=$%04X\n",
            width, height, (unsigned)result.flow, result.pc, bus->tile_writes,
            expected_words * 2u, cpu.data_bank, cpu.stack);
    return ok;
}

int main(void) {
    Bus bus = {(uint8_t *)calloc(BUS_SIZE, 1u), 0u, 0u, 0u, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const int passed =
        RunCase(&bus, &memory, 0u, 1u, 65536u,
            LUFIA2_EXECUTION_RETURNED, 0x838c81u, 0x7eu, 0x1ff0u) &&
        RunCase(&bus, &memory, 1u, 0u, 65536u,
            LUFIA2_EXECUTION_RETURNED, 0x838c81u, 0x7eu, 0x1ff0u) &&
        RunCase(&bus, &memory, 0u, 0u, TILE_LIMIT,
            LUFIA2_EXECUTION_BOUNDARY, 0x838c29u, 0x7fu, 0x1fefu);
    free(bus.bytes);
    if (!passed) return 1;
    puts("object tile zero extents: width=0 and height=0 each produce 65536 words; both zero reach the 262144-word handoff");
    return 0;
}
