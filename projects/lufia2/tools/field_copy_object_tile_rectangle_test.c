#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, LAYER_BASE = 0x0100u, SECTION_WIDTH = 4u };

static const uint8_t kListingLayerMasks[4] = {0x11u, 0x22u, 0x44u, 0x88u};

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

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   unsigned selected_layer, uint8_t flags, uint16_t copy_mask,
                   const char *mode_name) {
    memset(bus->bytes, 0, BUS_SIZE);
    /* This long-address read is bank-$00 WRAM mirror ($7E), not bank $7F. */
    Write(bus, WRAM_FIELD_SECTION_WIDTH, SECTION_WIDTH);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_WIDTH, 2u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_HEIGHT, 2u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_SOURCE_X, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_SOURCE_Y, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_PENDING_OBJECT_X, 2u);
    Write(bus, 0x7f0000u | WRAM_FIELD_PENDING_OBJECT_Y, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_FLAGS, flags);
    for (unsigned layer = 0u; layer < 4u; ++layer) {
        Write16(bus, 0x7f0000u |
            (uint16_t)(WRAM_FIELD_LAYER_CELL_BASE + layer * 2u), LAYER_BASE);
        Write16(bus, 0x7f0000u |
            (uint16_t)(WRAM_FIELD_LAYER_SECTION_WORD + layer * 2u), 0u);
        Write(bus, 0x838c82u + layer * 2u, kListingLayerMasks[layer]);
    }

    const uint16_t sources[4] = {0xa123u, 0xb456u, 0xc789u, 0xdabc};
    const uint16_t destinations[4] = {0x5abcu, 0x6defu, 0x7123u, 0x8456u};
    const uint16_t source_offsets[4] = {0u, 2u, 8u, 10u};
    const uint16_t destination_offsets[4] = {4u, 6u, 12u, 14u};
    for (unsigned i = 0u; i < 4u; ++i) {
        Write16(bus, 0x7f0000u | (uint16_t)(LAYER_BASE + source_offsets[i]), sources[i]);
        Write16(bus, 0x7f0000u | (uint16_t)(LAYER_BASE + destination_offsets[i]),
            destinations[i]);
    }
    Write16(bus, 0x7f0000u | (uint16_t)(LAYER_BASE + 16u), 0x1357u);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    const Lufia2ExecutionResult result = Lufia2FieldCopyObjectTiles(memory, &cpu);

    int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x838c81u && cpu.data_bank == 0x7eu && cpu.stack == 0x1ff0u;
    for (unsigned i = 0u; i < 4u; ++i) {
        const uint16_t expected = (uint16_t)((destinations[i] & ~copy_mask) |
                                              (sources[i] & copy_mask));
        const uint16_t actual = Read16(bus, 0x7f0000u |
            (uint16_t)(LAYER_BASE + destination_offsets[i]));
        if (actual != expected) {
            fprintf(stderr, "layer %u %s rectangle cell %u: got %04X expected %04X\n",
                selected_layer, mode_name, i, actual, expected);
            ok = 0;
        }
    }
    ok = ok && Read16(bus, 0x7f0000u | (uint16_t)(LAYER_BASE + 16u)) == 0x1357u;
    if (!ok) fprintf(stderr, "copy rectangle flow=%u pc=%06X DB=%02X S=%04X\n",
        (unsigned)result.flow, result.pc, cpu.data_bank, cpu.stack);
    return ok;
}

static int RunSceneDefaultFlags(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    Write(bus, WRAM_FIELD_SECTION_WIDTH, SECTION_WIDTH);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_WIDTH, 2u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_HEIGHT, 2u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_SOURCE_X, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_SOURCE_Y, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_PENDING_OBJECT_X, 2u);
    Write(bus, 0x7f0000u | WRAM_FIELD_PENDING_OBJECT_Y, 0u);
    /* ReadObjectRectangle writes this default before the scene-tile calls. */
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_FLAGS, 0x33u);

    const uint16_t source_offsets[4] = {0u, 2u, 8u, 10u};
    const uint16_t destination_offsets[4] = {4u, 6u, 12u, 14u};
    for (unsigned layer = 0u; layer < 4u; ++layer) {
        const uint16_t base = (uint16_t)(LAYER_BASE + layer * 0x40u);
        Write16(bus, 0x7f0000u |
            (uint16_t)(WRAM_FIELD_LAYER_CELL_BASE + layer * 2u), base);
        Write16(bus, 0x7f0000u |
            (uint16_t)(WRAM_FIELD_LAYER_SECTION_WORD + layer * 2u), 0u);
        Write(bus, 0x838c82u + layer * 2u, kListingLayerMasks[layer]);
        for (unsigned i = 0u; i < 4u; ++i) {
            const uint16_t source = (uint16_t)(0xa123u + layer * 0x111u + i);
            const uint16_t destination = (uint16_t)(0x5abcu + layer * 0x111u + i);
            Write16(bus, 0x7f0000u | (uint16_t)(base + source_offsets[i]), source);
            Write16(bus, 0x7f0000u | (uint16_t)(base + destination_offsets[i]),
                destination);
        }
    }

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x83u;
    cpu.data_bank = 0x7eu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    const Lufia2ExecutionResult result = Lufia2FieldCopyObjectTiles(memory, &cpu);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x838c81u &&
        cpu.data_bank == 0x7eu && cpu.stack == 0x1ff0u;
    for (unsigned layer = 0u; layer < 4u; ++layer) {
        const uint16_t base = (uint16_t)(LAYER_BASE + layer * 0x40u);
        for (unsigned i = 0u; i < 4u; ++i) {
            const uint16_t source = (uint16_t)(0xa123u + layer * 0x111u + i);
            const uint16_t destination = (uint16_t)(0x5abcu + layer * 0x111u + i);
            const uint16_t expected = layer < 2u
                ? (uint16_t)((destination & 0x3000u) | (source & 0xcfffu))
                : destination;
            const uint16_t actual = Read16(bus, 0x7f0000u |
                (uint16_t)(base + destination_offsets[i]));
            if (actual != expected) {
                fprintf(stderr, "scene flags layer %u cell %u: got %04X expected %04X\n",
                    layer, i, actual, expected);
                ok = 0;
            }
        }
    }
    if (!ok) fprintf(stderr, "scene flags flow=%u pc=%06X DB=%02X S=%04X\n",
        (unsigned)result.flow, result.pc, cpu.data_bank, cpu.stack);
    return ok;
}

static int RunEventObjectRegionCopy(Bus *bus, const Lufia2Memory *memory) {
    memset(bus->bytes, 0, BUS_SIZE);
    Write(bus, WRAM_FIELD_SECTION_WIDTH, SECTION_WIDTH);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_WIDTH, 2u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_HEIGHT, 2u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_SOURCE_X, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_SOURCE_Y, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_PENDING_OBJECT_X, 2u);
    Write(bus, 0x7f0000u | WRAM_FIELD_PENDING_OBJECT_Y, 0u);
    /* Bit 0 selects layer 0; neither $02 nor $20 requests attribute refresh. */
    Write(bus, WRAM_FIELD_OBJECT_FLAGS, 0x11u);
    for (unsigned layer = 0u; layer < 4u; ++layer) {
        Write16(bus, 0x7f0000u |
            (uint16_t)(WRAM_FIELD_LAYER_CELL_BASE + layer * 2u), LAYER_BASE);
        Write16(bus, 0x7f0000u |
            (uint16_t)(WRAM_FIELD_LAYER_SECTION_WORD + layer * 2u), 0u);
        Write(bus, 0x838c82u + layer * 2u, kListingLayerMasks[layer]);
    }
    const uint16_t source[4] = {0xa123u, 0xb456u, 0xc789u, 0xdabcu};
    const uint16_t destination[4] = {0x5abcu, 0x6defu, 0x7123u, 0x8456u};
    const uint16_t source_offsets[4] = {0u, 2u, 8u, 10u};
    const uint16_t destination_offsets[4] = {4u, 6u, 12u, 14u};
    for (unsigned i = 0u; i < 4u; ++i) {
        Write16(bus, 0x7f0000u | (uint16_t)(LAYER_BASE + source_offsets[i]), source[i]);
        Write16(bus, 0x7f0000u |
            (uint16_t)(LAYER_BASE + destination_offsets[i]), destination[i]);
    }
    Write16(bus, 0x7f0000u | (uint16_t)(LAYER_BASE + 16u), 0x1357u);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x90u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1ff0u;
    const Lufia2ExecutionResult result =
        Lufia2FieldCopyEventObjectRegion(memory, &cpu);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80d135u && cpu.program_bank == 0x80u &&
        cpu.data_bank == 0x90u && cpu.stack == 0x1ff0u;
    for (unsigned i = 0u; i < 4u; ++i) {
        const uint16_t expected = (uint16_t)((destination[i] & 0x3000u) |
                                              (source[i] & 0xcfffu));
        const uint16_t actual = Read16(bus, 0x7f0000u |
            (uint16_t)(LAYER_BASE + destination_offsets[i]));
        if (actual != expected) {
            fprintf(stderr, "event region copy cell %u: got %04X expected %04X\n",
                i, actual, expected);
            ok = 0;
        }
    }
    ok = ok && Read16(bus, 0x7f0000u | (uint16_t)(LAYER_BASE + 16u)) == 0x1357u;
    if (!ok) fprintf(stderr, "event region copy flow=%u pc=%06X DB=%02X S=%04X\n",
        (unsigned)result.flow, result.pc, cpu.data_bank, cpu.stack);
    return ok;
}

int main(void) {
    Bus bus = {(uint8_t *)calloc(BUS_SIZE, 1u), 0u, 0u, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    int passed = 1;
    for (unsigned layer = 0u; layer < 4u && passed; ++layer) {
        const uint8_t mask = kListingLayerMasks[layer];
        passed =
            RunCase(&bus, &memory, layer, mask, 0xcfffu, "all-nonpriority") &&
            RunCase(&bus, &memory, layer, (uint8_t)(mask & 0x0fu),
                0x03ffu, "tile-number") &&
            RunCase(&bus, &memory, layer, (uint8_t)(mask & 0xf0u),
                0x0c00u, "attribute");
    }
    if (passed) passed = RunSceneDefaultFlags(&bus, &memory);
    if (passed) passed = RunEventObjectRegionCopy(&bus, &memory);
    free(bus.bytes);
    if (!passed) return 1;
    puts("object tile copy rectangle: 12 mask/mode cases, scene flags $33, and event-region copy path passed");
    return 0;
}
