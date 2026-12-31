#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include "system/wram.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, OBJECT_RECORDS = 0x7ef000,
       SOURCE_X = WRAM_FIELD_OBJECT_SOURCE_X, OBJECT_WIDTH = WRAM_FIELD_OBJECT_WIDTH };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint8_t found_region;
    uint32_t calls[3];
    unsigned call_count;
} ChildState;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}
static uint16_t Read16(const Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)site;
    if (state->call_count < 3u)
        state->calls[state->call_count] = target;
    ++state->call_count;
    if (target == 0x838874u) {
        cpu->x = 0x0040u;
        cpu->carry = state->found_region != 0u;
    } else if (target != 0x838b6au && target != 0x8389ceu) {
        return 0u;
    }
    if (frame_size == 3u) SimulateRtlFrame(state->memory, cpu);
    else SimulateRtsFrame(state->memory, cpu);
    return 1u;
}
static int RunCase(uint8_t region_found, uint16_t expected_source_x,
                   uint16_t expected_width, unsigned expected_calls) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState child = {&memory, region_found, {0u, 0u, 0u}, 0u};
    if (!bus.bytes) return 0;
    cpu.program_bank = 0x83u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    Write16(&bus, SOURCE_X, 0xaaaa); Write16(&bus, OBJECT_WIDTH, 0xbbbb);
    Write16(&bus, OBJECT_RECORDS + 0x42u, 0x1234u);
    Write16(&bus, OBJECT_RECORDS + 0x44u, 0x5678u);
    const Lufia2ExecutionResult result = Lufia2FieldApplyInitialObjectRegion(
        &memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x838760u &&
        child.call_count == expected_calls && child.calls[0] == 0x838874u &&
        (expected_calls == 1u || (child.calls[1] == 0x838b6au &&
                                  child.calls[2] == 0x8389ceu)) &&
        Read16(&bus, SOURCE_X) == expected_source_x &&
        Read16(&bus, OBJECT_WIDTH) == expected_width &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu;
    free(bus.bytes);
    return ok;
}
int main(void) {
    unsigned checks = 0u;
    checks += (unsigned)RunCase(0u, 0xaaaau, 0xbbbbu, 1u);
    checks += (unsigned)RunCase(1u, 0x1234u, 0x5678u, 3u);
    if (checks != 2u) {
        fprintf(stderr, "FAIL initial object-region cases: %u/2 passed\n", checks);
        return 1;
    }
    printf("initial object-region apply checks: %u passed\n", checks);
    return 0;
}
