#include "core/cpu_internal.h"
#include "field/event_script_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, SCRIPT_BANK = 0x90u, SCRIPT_START = 0x9000u };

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
            SCRIPT_BANK + 1u, 0x8002u, 0xa0u, 0xa1u, 0x03u, 0x04u);
    free(bus.bytes);
    if (!passed) return 1;
    puts("copy_block operand sequence: literal, global/local variable dimensions, and cross-bank rollover passed");
    return 0;
}
