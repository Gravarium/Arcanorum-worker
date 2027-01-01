#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define BUS_SIZE (1u << 24)

typedef struct TestBus {
    uint8_t *bytes;
    unsigned attribute_writes;
    uint32_t last_attribute_address;
    uint8_t last_attribute_value;
    uint8_t multiply_a;
    uint16_t product;
} TestBus;

static uint32_t Canonical(uint32_t address) {
    address &= 0x00ffffffu;
    const uint8_t bank = (uint8_t)(address >> 16u);
    if ((bank < 0x40u || (bank >= 0x80u && bank <= 0xbfu)) &&
        (uint16_t)address < 0x2000u)
        return 0x7e0000u | (uint16_t)address;
    return address;
}

static uint8_t Read(void *context, uint32_t address) {
    const TestBus *bus = context;
    address = Canonical(address);
    if (address == 0x004216u) return (uint8_t)bus->product;
    if (address == 0x004217u) return (uint8_t)(bus->product >> 8u);
    return bus->bytes[address];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    address = Canonical(address);
    if (address >= 0x7e4000u && address < 0x7e6000u) {
        ++bus->attribute_writes;
        bus->last_attribute_address = address;
        bus->last_attribute_value = value;
    }
    if (address == 0x004202u) {
        bus->multiply_a = value;
    } else if (address == 0x004203u) {
        bus->product = (uint16_t)((uint16_t)bus->multiply_a * value);
    }
    bus->bytes[address] = value;
}

static void Put16(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[Canonical(address)] = (uint8_t)value;
    bus->bytes[Canonical(address + 1u)] = (uint8_t)(value >> 8u);
}

static uint16_t Get16(const TestBus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[Canonical(address)] |
        ((uint16_t)bus->bytes[Canonical(address + 1u)] << 8u));
}

static int RunCase(uint8_t flags, int overlapping_object,
                   unsigned *attribute_writes) {
    TestBus bus = {(uint8_t *)calloc(BUS_SIZE, 1u), 0u, 0u, 0u, 0u, 0u};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint8_t x = flags ? 2u : 0x42u;
    const uint8_t y = flags ? 3u : 0x35u;
    const uint8_t extent = flags ? 1u : 0u;
    bus.bytes[WRAM_FIELD_PENDING_OBJECT_X] = x;
    bus.bytes[WRAM_FIELD_PENDING_OBJECT_Y] = y;
    Put16(&bus, WRAM_FIELD_OBJECT_SOURCE_X, 0x0210u);
    bus.bytes[WRAM_FIELD_OBJECT_WIDTH] = extent;
    bus.bytes[WRAM_FIELD_OBJECT_HEIGHT] = extent;
    Put16(&bus, WRAM_FIELD_SECTION_WIDTH, flags ? 32u : 0u);
    Put16(&bus, WRAM_FIELD_LAYER_CELL_BASE, 0u);
    Put16(&bus, WRAM_FIELD_METATILE_ATTRIBUTE_BASE, 0x5000u);
    bus.bytes[0x7f00c4u] = 0u;
    bus.bytes[0x7f00c5u] = 0x05u;
    bus.bytes[0x7f5100u] = 8u;
    bus.bytes[0x7e4062u] = 0xffu;
    bus.bytes[WRAM_FIELD_OBJECT_FLAGS] = flags;
    if (overlapping_object) {
        bus.bytes[WRAM_FIELD_PENDING_RECORD_FLAGS] = 0x80u;
        bus.bytes[WRAM_FIELD_PENDING_RECORD_X] = x;
        bus.bytes[WRAM_FIELD_PENDING_RECORD_Y] = y;
        bus.bytes[WRAM_FIELD_PENDING_OBJECT_RECORD] = 0x10u;
        Put16(&bus, 0x7ef016u, 0x0200u);
        bus.bytes[0x7ef200u] = 0u;
        bus.bytes[0x7ef201u] = 0u;
        Put16(&bus, 0x7ef202u, 0x0210u);
        Put16(&bus, 0x7ef204u, 0x0101u);
        Put16(&bus, 0x7e05aau, 0u);
        Put16(&bus, WRAM_FIELD_PENDING_OBJECT_TILES, 0x0011u);
    }

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x90u;
    cpu.stack = 0x1ff0u;
    cpu.y = 0x4567u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldUpdateEventObjectRegion(&memory, &cpu);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80d111u && cpu.program_bank == 0x80u &&
        cpu.data_bank == 0x90u && cpu.stack == 0x1ff0u && cpu.y == 0x4567u &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit &&
        Get16(&bus, WRAM_FIELD_SAVED_OBJECT_POSITION) ==
            (uint16_t)(((uint16_t)y << 8u) | x) &&
        Get16(&bus, WRAM_FIELD_SAVED_OBJECT_SOURCE) == 0x0210u &&
        Get16(&bus, WRAM_FIELD_SAVED_OBJECT_SIZE) ==
            (uint16_t)(((uint16_t)extent << 8u) | extent) &&
        bus.bytes[WRAM_FIELD_SAVED_OBJECT_FLAGS] == flags &&
        (!overlapping_object ||
         bus.bytes[WRAM_FIELD_PENDING_RECORD_FLAGS] == 0x80u) &&
        (!flags || (overlapping_object
            ? bus.attribute_writes > 1u
            : bus.attribute_writes == 1u &&
                    bus.last_attribute_address == 0x7e4062u &&
                    bus.last_attribute_value == 0x57u));
    if (!ok) fprintf(stderr,
        "object-region update: flow=%u pc=$%06X PB/DB=$%02X/$%02X S=$%04X Y=$%04X saved=$%04X,%04X,%04X,%04X flags=$%02X record=$%02X changed=$%02X attrs=%u\n",
        (unsigned)result.flow, result.pc, cpu.program_bank, cpu.data_bank,
        cpu.stack, cpu.y, Get16(&bus, WRAM_FIELD_SAVED_OBJECT_POSITION),
        Get16(&bus, WRAM_FIELD_SAVED_OBJECT_POSITION + 2u),
        Get16(&bus, WRAM_FIELD_SAVED_OBJECT_SOURCE),
        Get16(&bus, WRAM_FIELD_SAVED_OBJECT_SIZE),
        bus.bytes[WRAM_FIELD_SAVED_OBJECT_FLAGS],
        bus.bytes[WRAM_FIELD_PENDING_RECORD_FLAGS],
        bus.bytes[WRAM_FIELD_REGION_CHANGED_FLAGS], bus.attribute_writes);
    if (ok) {
        bus.bytes[WRAM_FIELD_PENDING_OBJECT_X] = 0xaau;
        bus.bytes[WRAM_FIELD_PENDING_OBJECT_Y] = 0xbbu;
        Put16(&bus, WRAM_FIELD_OBJECT_SOURCE_X, 0xffffu);
        bus.bytes[WRAM_FIELD_OBJECT_WIDTH] = 0xccu;
        bus.bytes[WRAM_FIELD_OBJECT_HEIGHT] = 0xddu;
        bus.bytes[WRAM_FIELD_OBJECT_FLAGS] = 0xeeu;
        const Lufia2ExecutionResult restored =
            Lufia2FieldRestoreObjectRegion(&memory, &cpu);
        ok = restored.flow == LUFIA2_EXECUTION_RETURNED &&
            restored.pc == 0x80d18bu && cpu.program_bank == 0x80u &&
            cpu.data_bank == 0x90u && cpu.stack == 0x1ff0u &&
            bus.bytes[WRAM_FIELD_PENDING_OBJECT_X] == x &&
            bus.bytes[WRAM_FIELD_PENDING_OBJECT_Y] == y &&
            Read(&bus, 0x00008fu) == x && Read(&bus, 0x000091u) == y &&
            Get16(&bus, WRAM_FIELD_OBJECT_SOURCE_X) == 0x0210u &&
            Get16(&bus, WRAM_FIELD_OBJECT_WIDTH) ==
                (uint16_t)(((uint16_t)extent << 8u) | extent) &&
            bus.bytes[WRAM_FIELD_OBJECT_FLAGS] == flags;
        if (!ok) fprintf(stderr,
            "object-region restore: flow=%u pc=$%06X PB/DB=$%02X/$%02X S=$%04X pending=$%02X/$%02X DP=$%02X/$%02X source=$%04X size=$%04X flags=$%02X\n",
            (unsigned)restored.flow, restored.pc, cpu.program_bank,
            cpu.data_bank, cpu.stack,
            bus.bytes[WRAM_FIELD_PENDING_OBJECT_X],
            bus.bytes[WRAM_FIELD_PENDING_OBJECT_Y], Read(&bus, 0x00008fu),
            Read(&bus, 0x000091u), Get16(&bus, WRAM_FIELD_OBJECT_SOURCE_X),
            Get16(&bus, WRAM_FIELD_OBJECT_WIDTH),
            bus.bytes[WRAM_FIELD_OBJECT_FLAGS]);
    }
    *attribute_writes = bus.attribute_writes;
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned baseline_attribute_writes = 0u;
    unsigned marked_attribute_writes = 0u;
    unsigned overlap_attribute_writes = 0u;
    if (!RunCase(0u, 0, &baseline_attribute_writes) ||
        !RunCase(2u, 0, &marked_attribute_writes) ||
        !RunCase(2u, 1, &overlap_attribute_writes) ||
        marked_attribute_writes <= baseline_attribute_writes ||
        overlap_attribute_writes <= marked_attribute_writes) return 1;
    printf("event object-region update: 3 passed (empty, 1x1 $02, and active overlapping record; $01 cleared after restore; save/restore pair, CPU restore)\n");
    return 0;
}
