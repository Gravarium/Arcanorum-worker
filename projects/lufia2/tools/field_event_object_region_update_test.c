#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define BUS_SIZE (1u << 24)

typedef struct TestBus {
    uint8_t *bytes;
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
    return bus->bytes[Canonical(address)];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    TestBus *bus = context;
    bus->bytes[Canonical(address)] = value;
}

static void Put16(TestBus *bus, uint32_t address, uint16_t value) {
    bus->bytes[Canonical(address)] = (uint8_t)value;
    bus->bytes[Canonical(address + 1u)] = (uint8_t)(value >> 8u);
}

static uint16_t Get16(const TestBus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[Canonical(address)] |
        ((uint16_t)bus->bytes[Canonical(address + 1u)] << 8u));
}

static int RunCase(uint8_t flags) {
    TestBus bus = {(uint8_t *)calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.bytes[WRAM_FIELD_PENDING_OBJECT_X] = 0x42u;
    bus.bytes[WRAM_FIELD_PENDING_OBJECT_Y] = 0x35u;
    Put16(&bus, WRAM_FIELD_OBJECT_SOURCE_X, 0x0210u);
    Put16(&bus, WRAM_FIELD_OBJECT_WIDTH, 0u);
    bus.bytes[WRAM_FIELD_OBJECT_FLAGS] = flags;

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x90u;
    cpu.stack = 0x1ff0u;
    cpu.y = 0x4567u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldUpdateEventObjectRegion(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80d111u && cpu.program_bank == 0x80u &&
        cpu.data_bank == 0x90u && cpu.stack == 0x1ff0u && cpu.y == 0x4567u &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit &&
        Get16(&bus, WRAM_FIELD_SAVED_OBJECT_POSITION) == 0x3542u &&
        Get16(&bus, WRAM_FIELD_SAVED_OBJECT_SOURCE) == 0x0210u &&
        Get16(&bus, WRAM_FIELD_SAVED_OBJECT_SIZE) == 0u &&
        bus.bytes[WRAM_FIELD_SAVED_OBJECT_FLAGS] == flags;
    if (!ok) fprintf(stderr,
        "object-region update: flow=%u pc=$%06X PB/DB=$%02X/$%02X S=$%04X Y=$%04X saved=$%04X,%04X,%04X,%04X flags=$%02X\n",
        (unsigned)result.flow, result.pc, cpu.program_bank, cpu.data_bank,
        cpu.stack, cpu.y, Get16(&bus, WRAM_FIELD_SAVED_OBJECT_POSITION),
        Get16(&bus, WRAM_FIELD_SAVED_OBJECT_POSITION + 2u),
        Get16(&bus, WRAM_FIELD_SAVED_OBJECT_SOURCE),
        Get16(&bus, WRAM_FIELD_SAVED_OBJECT_SIZE),
        bus.bytes[WRAM_FIELD_SAVED_OBJECT_FLAGS]);
    free(bus.bytes);
    return ok;
}

int main(void) {
    if (!RunCase(0u)) return 1;
    puts("event object-region update: 1 passed (empty region, actual save/copy/render path, CPU restore)");
    return 0;
}
