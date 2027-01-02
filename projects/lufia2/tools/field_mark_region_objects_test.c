#include "lufia2/field.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define BUS_SIZE (1u << 24)

typedef struct TestBus { uint8_t *bytes; } TestBus;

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

static void Record(TestBus *bus, unsigned slot, uint8_t flags,
                   uint8_t x, uint8_t y) {
    bus->bytes[WRAM_FIELD_PENDING_RECORD_FLAGS + slot] = flags;
    bus->bytes[WRAM_FIELD_PENDING_RECORD_X + slot] = x;
    bus->bytes[WRAM_FIELD_PENDING_RECORD_Y + slot] = y;
}

static int RunBoundsCase(void) {
    TestBus bus = {(uint8_t *)calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.bytes[WRAM_FIELD_PENDING_OBJECT_X] = 10u;
    bus.bytes[WRAM_FIELD_PENDING_OBJECT_Y] = 20u;
    bus.bytes[WRAM_FIELD_OBJECT_WIDTH] = 4u;
    bus.bytes[WRAM_FIELD_OBJECT_HEIGHT] = 2u;
    Record(&bus, 0u, 0x80u, 10u, 20u);
    Record(&bus, 1u, 0x80u, 13u, 22u);
    Record(&bus, 2u, 0x80u, 14u, 20u);
    Record(&bus, 3u, 0x80u, 10u, 23u);
    Record(&bus, 4u, 0x00u, 11u, 21u);
    Record(&bus, 47u, 0x80u, 11u, 21u);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x90u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldMarkRegionObjects(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80d273u && cpu.program_bank == 0x80u &&
        cpu.data_bank == 0x90u && cpu.stack == 0x1ff0u &&
        cpu.accumulator == 0x81u && cpu.negative &&
        Read(&bus, 0x000054u) == 0x81u &&
        bus.bytes[WRAM_FIELD_PENDING_RECORD_FLAGS + 0u] == 0x81u &&
        bus.bytes[WRAM_FIELD_PENDING_RECORD_FLAGS + 1u] == 0x81u &&
        bus.bytes[WRAM_FIELD_PENDING_RECORD_FLAGS + 2u] == 0x80u &&
        bus.bytes[WRAM_FIELD_PENDING_RECORD_FLAGS + 3u] == 0x80u &&
        bus.bytes[WRAM_FIELD_PENDING_RECORD_FLAGS + 4u] == 0x00u &&
        bus.bytes[WRAM_FIELD_PENDING_RECORD_FLAGS + 47u] == 0x81u;
    free(bus.bytes);
    return ok;
}

static int RunWrappedXCase(void) {
    TestBus bus = {(uint8_t *)calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    bus.bytes[WRAM_FIELD_PENDING_OBJECT_X] = 0xfeu;
    bus.bytes[WRAM_FIELD_PENDING_OBJECT_Y] = 20u;
    bus.bytes[WRAM_FIELD_OBJECT_WIDTH] = 4u;
    bus.bytes[WRAM_FIELD_OBJECT_HEIGHT] = 2u;
    Record(&bus, 0u, 0x80u, 0xffu, 21u);
    Record(&bus, 1u, 0x80u, 0x01u, 21u);

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x90u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result =
        Lufia2FieldMarkRegionObjects(&memory, &cpu);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x80d273u && cpu.program_bank == 0x80u &&
        cpu.data_bank == 0x90u && cpu.stack == 0x1ff0u &&
        cpu.accumulator == 0u && !cpu.negative &&
        Read(&bus, 0x000054u) == 0u &&
        bus.bytes[WRAM_FIELD_PENDING_RECORD_FLAGS] == 0x80u &&
        bus.bytes[WRAM_FIELD_PENDING_RECORD_FLAGS + 1u] == 0x80u;
    free(bus.bytes);
    return ok;
}

int main(void) {
    if (!RunBoundsCase() || !RunWrappedXCase()) {
        fputs("field mark-region synthetic case failed\n", stderr);
        return 1;
    }
    puts("field mark-region objects: 2 passed (48-slot reverse scan, half-open bounds, active gate, 8-bit wrap)");
    return 0;
}
