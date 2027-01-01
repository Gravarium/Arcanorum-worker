#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, LAYER_BASE = 0x0100u, SECTION_WIDTH = 4u };

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiply_a;
    uint8_t multiply_b;
    uint16_t product;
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
    Bus *bus = context;
    address = Canonical(address);
    if ((uint16_t)address == 0x4216u) return (uint8_t)bus->product;
    if ((uint16_t)address == 0x4217u) return (uint8_t)(bus->product >> 8u);
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    address = Canonical(address);
    if ((uint16_t)address == 0x4202u) bus->multiply_a = value;
    if ((uint16_t)address == 0x4203u) {
        bus->multiply_b = value;
        bus->product = (uint16_t)(bus->multiply_a * bus->multiply_b);
    }
    bus->bytes[address] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static uint16_t Read16(const Bus *bus, uint32_t address) {
    address = Canonical(address);
    return (uint16_t)(bus->bytes[address] |
        ((uint16_t)bus->bytes[Canonical(address + 1u)] << 8u));
}

static int RunCase(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    Write(bus, 0x7f0000u | WRAM_FIELD_SECTION_WIDTH, SECTION_WIDTH);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_WIDTH, 2u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_HEIGHT, 1u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_SOURCE_X, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_SOURCE_Y, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_PENDING_OBJECT_X, 2u);
    Write(bus, 0x7f0000u | WRAM_FIELD_PENDING_OBJECT_Y, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_FLAGS, 1u);
    Write16(bus, 0x7f0000u | WRAM_FIELD_LAYER_CELL_BASE, LAYER_BASE);
    for (unsigned layer = 0u; layer < 4u; ++layer)
        Write16(bus, 0x7f0000u |
            (uint16_t)(WRAM_FIELD_LAYER_SECTION_WORD + layer * 2u), 0u);
    Write(bus, 0x838c82u, 1u); /* Select layer 0 and copy all but priority. */

    const uint16_t sources[2] = {0xa123u, 0xb456u};
    const uint16_t destinations[2] = {0x5abcu, 0x6defu};
    const uint16_t source_offsets[2] = {0u, 2u};
    const uint16_t destination_offsets[2] = {4u, 6u};
    for (unsigned i = 0u; i < 2u; ++i) {
        Write16(bus, 0x7f0000u | (uint16_t)(LAYER_BASE + source_offsets[i]), sources[i]);
        Write16(bus, 0x7f0000u | (uint16_t)(LAYER_BASE + destination_offsets[i]),
            destinations[i]);
    }
    Write16(bus, 0x7f0000u | (uint16_t)(LAYER_BASE + 8u), 0x1357u);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    const Lufia2ExecutionResult result = Lufia2FieldCopyObjectTiles(memory, &cpu);

    int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x838c81u && cpu.data_bank == 0x7eu && cpu.stack == 0x1ff0u;
    for (unsigned i = 0u; i < 2u; ++i) {
        const uint16_t expected = (uint16_t)((destinations[i] & 0x3000u) |
                                              (sources[i] & 0xcfffu));
        const uint16_t actual = Read16(bus, 0x7f0000u |
            (uint16_t)(LAYER_BASE + destination_offsets[i]));
        if (actual != expected) {
            fprintf(stderr, "rectangle cell %u: got %04X expected %04X\n",
                i, actual, expected);
            ok = 0;
        }
    }
    ok = ok && Read16(bus, 0x7f0000u | (uint16_t)(LAYER_BASE + 8u)) == 0x1357u;
    if (!ok) fprintf(stderr, "copy rectangle flow=%u pc=%06X DB=%02X S=%04X\n",
        (unsigned)result.flow, result.pc, cpu.data_bank, cpu.stack);
    return ok;
}

int main(void) {
    Bus bus = {(uint8_t *)calloc(BUS_SIZE, 1u), 0u, 0u, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const int passed = RunCase(&bus, &memory);
    free(bus.bytes);
    if (!passed) return 1;
    puts("object tile copy rectangle: 1x2 horizontal stride/priority checks passed");
    return 0;
}
