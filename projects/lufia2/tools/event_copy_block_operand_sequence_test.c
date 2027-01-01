#include "core/cpu_internal.h"
#include "field/event_script_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, SCRIPT_BANK = 0x90u, SCRIPT_START = 0x9000u };

static const uint8_t kListingLayerMasks[4] = {0x11u, 0x22u, 0x44u, 0x88u};

typedef struct Bus {
    uint8_t *bytes;
    uint8_t multiply_a;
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
    const Bus *bus = context;
    if ((uint16_t)address == 0x4216u) return (uint8_t)bus->product;
    if ((uint16_t)address == 0x4217u) return (uint8_t)(bus->product >> 8u);
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    if ((uint16_t)address == 0x4202u) bus->multiply_a = value;
    if ((uint16_t)address == 0x4203u)
        bus->product = (uint16_t)bus->multiply_a * value;
    bus->bytes[Canonical(address)] = value;
}

static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    Write(bus, address, (uint8_t)value);
    Write(bus, address + 1u, (uint8_t)(value >> 8u));
}

static int RunCase(Bus *bus, const Lufia2Memory *memory,
                   uint8_t script_bank, uint16_t script_start,
                   uint8_t expected_bank, uint16_t expected_pointer,
                   uint8_t width_operand, uint8_t height_operand,
                   uint8_t expected_width, uint8_t expected_height) {
    memset(bus->bytes, 0, BUS_SIZE);
    /* flags, destination point, source point, width and height operands */
    const uint8_t script[5] = {
        0x00u, 0xe0u, 0xe1u, width_operand, height_operand};
    uint8_t stream_bank = script_bank;
    uint16_t stream_pointer = script_start;
    for (unsigned i = 0u; i < sizeof(script); ++i) {
        Write(bus, ((uint32_t)stream_bank << 16u) | stream_pointer, script[i]);
        ++stream_pointer;
        if (stream_pointer < 0x8000u) {
            ++stream_bank;
            stream_pointer = 0x8000u;
        }
    }
    Write(bus, WRAM_FIELD_EVENT_RUNNING_BANK, script_bank);
    Write(bus, WRAM_FIELD_EVENT_POINT_X, 0x11u);
    Write(bus, WRAM_FIELD_EVENT_POINT_Y, 0x33u);
    Write(bus, WRAM_FIELD_EVENT_POINT_X + 1u, 0x22u);
    Write(bus, WRAM_FIELD_EVENT_POINT_Y + 1u, 0x44u);
    Write(bus, WRAM_FIELD_EVENT_VALUE_VARIABLES, 0x03u);
    Write(bus, WRAM_FIELD_EVENT_VALUE_VARIABLES + 1u, 0x04u);
    Write(bus, WRAM_FIELD_EVENT_SLOT_VARIABLES + 8u, 0x05u);
    Write(bus, WRAM_FIELD_EVENT_SLOT_VARIABLES + 16u, 0x06u);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = script_bank;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.stack = 0x1f30u;
    cpu.y = script_start;
    uint32_t handoff = 0u;
    const unsigned result = Lufia2EventObjectAreaOpcode(
        memory, &cpu, EVENT_OP_UPDATE_OBJECT_SIZE, &handoff);
    const int ok = result == EVENT_OPCODE_HANDOFF && handoff == 0x80d0bau &&
        cpu.program_bank == 0x80u && cpu.data_bank == expected_bank &&
        Read(bus, WRAM_FIELD_EVENT_RUNNING_BANK) == expected_bank &&
        cpu.stack == 0x1f2eu && cpu.y == expected_pointer &&
        Read(bus, WRAM_FIELD_OBJECT_FLAGS) == 0u &&
        Read(bus, WRAM_FIELD_PENDING_OBJECT_X) == 0x11u &&
        Read(bus, WRAM_FIELD_PENDING_OBJECT_Y) == 0x33u &&
        Read(bus, WRAM_FIELD_OBJECT_SOURCE_X) == 0x22u &&
        Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y) == 0x44u &&
        Read(bus, WRAM_FIELD_OBJECT_WIDTH) == expected_width &&
        Read(bus, WRAM_FIELD_OBJECT_HEIGHT) == expected_height;
    if (!ok) {
        fprintf(stderr,
            "copy_block operands: status=%u handoff=$%06X PB/DB=$%02X/$%02X S=$%04X Y=$%04X dest=$%02X/$%02X source=$%02X/$%02X size=$%02Xx%02X\n",
            result, handoff, cpu.program_bank, cpu.data_bank, cpu.stack, cpu.y,
            Read(bus, WRAM_FIELD_PENDING_OBJECT_X),
            Read(bus, WRAM_FIELD_PENDING_OBJECT_Y),
            Read(bus, WRAM_FIELD_OBJECT_SOURCE_X),
            Read(bus, WRAM_FIELD_OBJECT_SOURCE_Y),
            Read(bus, WRAM_FIELD_OBJECT_WIDTH), Read(bus, WRAM_FIELD_OBJECT_HEIGHT));
    }
    return ok;
}

static int RunUpdateCase(Bus *bus, const Lufia2Memory *memory,
                         uint8_t flags, uint16_t copy_mask) {
    memset(bus->bytes, 0, BUS_SIZE);
    const uint8_t script[5] = {flags, 0xe0u, 0xe1u, 0x02u, 0x02u};
    for (unsigned i = 0u; i < sizeof(script); ++i)
        Write(bus, ((uint32_t)SCRIPT_BANK << 16u) | (SCRIPT_START + i), script[i]);
    Write(bus, WRAM_FIELD_EVENT_RUNNING_BANK, SCRIPT_BANK);
    Write(bus, WRAM_FIELD_EVENT_POINT_X, 2u);
    Write(bus, WRAM_FIELD_EVENT_POINT_Y, 0u);
    Write(bus, WRAM_FIELD_EVENT_POINT_X + 1u, 0u);
    Write(bus, WRAM_FIELD_EVENT_POINT_Y + 1u, 0u);
    Write(bus, WRAM_FIELD_SECTION_WIDTH, 4u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_FLAGS, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_WIDTH, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_HEIGHT, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_PENDING_OBJECT_X, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_PENDING_OBJECT_Y, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_SOURCE_X, 0u);
    Write(bus, 0x7f0000u | WRAM_FIELD_OBJECT_SOURCE_Y, 0u);
    Write16(bus, 0x7f0000u | WRAM_FIELD_LAYER_CELL_BASE, 0x0100u);
    for (unsigned layer = 0u; layer < 4u; ++layer)
        Write16(bus, 0x7f0000u |
            (uint16_t)(WRAM_FIELD_LAYER_SECTION_WORD + layer * 2u), 0u);
    for (unsigned layer = 0u; layer < 4u; ++layer)
        Write(bus, 0x838c82u + layer * 2u, kListingLayerMasks[layer]);
    const uint16_t source[4] = {0xa123u, 0xb456u, 0xc789u, 0xdabcu};
    const uint16_t destination[4] = {0x5abcu, 0x6defu, 0x7123u, 0x8456u};
    const uint16_t src_offset[4] = {0u, 2u, 8u, 10u};
    const uint16_t dst_offset[4] = {4u, 6u, 12u, 14u};
    for (unsigned i = 0u; i < 4u; ++i) {
        const uint32_t src = 0x7f0100u + src_offset[i];
        const uint32_t dst = 0x7f0100u + dst_offset[i];
        Write(bus, src, (uint8_t)source[i]);
        Write(bus, src + 1u, (uint8_t)(source[i] >> 8u));
        Write(bus, dst, (uint8_t)destination[i]);
        Write(bus, dst + 1u, (uint8_t)(destination[i] >> 8u));
    }

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = SCRIPT_BANK;
    cpu.accumulator_is_8_bit = 1u;
    cpu.stack = 0x1f70u;
    cpu.y = SCRIPT_START;
    uint32_t handoff = 0u;
    const unsigned result = Lufia2EventObjectAreaOpcode(
        memory, &cpu, EVENT_OP_UPDATE_OBJECT_SIZE, &handoff);
    int ok = result == EVENT_OPCODE_NEXT && handoff == 0u &&
        cpu.program_bank == 0x80u && cpu.data_bank == SCRIPT_BANK &&
        cpu.stack == 0x1f70u && cpu.y == SCRIPT_START + sizeof(script);
    for (unsigned i = 0u; i < 4u; ++i) {
        const uint16_t expected = (uint16_t)((destination[i] & ~copy_mask) |
                                              (source[i] & copy_mask));
        const uint32_t dst = Canonical(0x7f0100u + dst_offset[i]);
        const uint16_t actual = (uint16_t)(bus->bytes[dst] |
            ((uint16_t)bus->bytes[Canonical(dst + 1u)] << 8u));
        if (actual != expected) ok = 0;
    }
    if (!ok)
        fprintf(stderr,
            "copy_block update: result=%u handoff=$%06X PB/DB=$%02X/$%02X S=$%04X Y=$%04X dest[0]=$%04X\n",
            result, handoff, cpu.program_bank, cpu.data_bank, cpu.stack,
            cpu.y, (uint16_t)(bus->bytes[Canonical(0x7f0104u)] |
                ((uint16_t)bus->bytes[Canonical(0x7f0105u)] << 8u)));
    return ok;
}

int main(void) {
    Bus bus = {(uint8_t *)calloc(BUS_SIZE, 1u), 0u, 0u};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const int passed =
        RunCase(&bus, &memory, SCRIPT_BANK, SCRIPT_START,
            SCRIPT_BANK, SCRIPT_START + 5u, 0x02u, 0x02u, 0x02u, 0x02u) &&
        RunCase(&bus, &memory, SCRIPT_BANK, SCRIPT_START,
            SCRIPT_BANK, SCRIPT_START + 5u, 0xa0u, 0xa1u, 0x03u, 0x04u) &&
        RunCase(&bus, &memory, SCRIPT_BANK, SCRIPT_START,
            SCRIPT_BANK, SCRIPT_START + 5u, 0xfcu, 0xfdu, 0x05u, 0x06u) &&
        RunCase(&bus, &memory, SCRIPT_BANK, 0xfffdu,
            SCRIPT_BANK + 1u, 0x8002u, 0xa0u, 0xa1u, 0x03u, 0x04u) &&
        RunUpdateCase(&bus, &memory, 0x01u, 0x03ffu) &&
        RunUpdateCase(&bus, &memory, 0x10u, 0x0c00u) &&
        RunUpdateCase(&bus, &memory, 0x11u, 0xcfffu);
    free(bus.bytes);
    if (!passed) return 1;
    puts("copy_block operand/update: dimensions, bank rollover, and event-byte tile/attribute/full copy modes passed");
    return 0;
}
