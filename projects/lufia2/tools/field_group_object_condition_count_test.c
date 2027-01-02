#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, MAP_ID = 0x05ac, CONDITION_BITS = 0x7e093b,
       GROUP_TABLE = 0x94c998, CONDITION_POINTERS = 0x91b8b5 };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned select_calls;
    unsigned resolve_calls;
    uint16_t selected[3];
} ChildState;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write16(Bus *bus, uint32_t address, uint16_t value) {
    bus->bytes[address & 0x00ffffffu] = (uint8_t)value;
    bus->bytes[(address + 1u) & 0x00ffffffu] = (uint8_t)(value >> 8);
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)site;
    if (target == 0x8ec338u) {
        if (state->select_calls < 3u)
            state->selected[state->select_calls] = cpu->x;
        ++state->select_calls;
        LoadA8(cpu, 1u);
    } else if (target == 0x8ec34fu) {
        const unsigned ordinal = state->resolve_calls++;
        const uint32_t address = (CONDITION_BITS + cpu->x) & 0x00ffffffu;
        /* Condition 0 and 2 resolve true; condition 1 resolves false. */
        state->memory->write_byte(state->memory->context, address,
                             ordinal == 1u ? 0u : 1u);
        LoadA8(cpu, 1u);
    } else {
        return 0u;
    }
    SimulateRtlFrame(state->memory, cpu);
    return frame_size == 3u;
}
static int RunLowMapCase(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState child = {&memory, 0u, 0u, {0u, 0u, 0u}};
    if (!bus.bytes) return 0;
    cpu.program_bank = 0x8eu; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    cpu.x = 0x1234u; cpu.y = 0x5678u;
    bus.bytes[0x7e0000u + MAP_ID] = 1u;
    const Lufia2ExecutionResult result = Lufia2FieldCountGroupObjectConditions(
        &memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x8eb846u &&
        cpu.accumulator == 0u && cpu.x == 0x5678u && cpu.y == 0x1234u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu &&
        child.select_calls == 0u && child.resolve_calls == 0u;
    if (!ok) fprintf(stderr, "low map flow=%u pc=%06x A=%04x X=%04x Y=%04x S=%04x DB=%02x calls=%u/%u\n",
        result.flow, result.pc, cpu.accumulator, cpu.x, cpu.y, cpu.stack,
        cpu.data_bank, child.select_calls, child.resolve_calls);
    free(bus.bytes);
    return ok;
}
static int RunGroupedListsCase(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState child = {&memory, 0u, 0u, {0u, 0u, 0u}};
    if (!bus.bytes) return 0;
    cpu.program_bank = 0x8eu; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    cpu.x = 0x1234u; cpu.y = 0x5678u;
    bus.bytes[0x7e0000u + MAP_ID] = 2u;
    bus.bytes[GROUP_TABLE] = 0x44u;
    bus.bytes[GROUP_TABLE + 1u] = 0x44u;
    bus.bytes[GROUP_TABLE + 2u] = 0x44u;
    bus.bytes[GROUP_TABLE + 3u] = 0x55u;
    Write16(&bus, CONDITION_POINTERS, 0x0200u);
    Write16(&bus, CONDITION_POINTERS + 2u, 0x0220u);
    Write16(&bus, CONDITION_POINTERS + 4u, 0x0240u);
    bus.bytes[CONDITION_POINTERS + 0x200u] = 0x10u;
    bus.bytes[CONDITION_POINTERS + 0x203u] = 0x11u;
    bus.bytes[CONDITION_POINTERS + 0x206u] = 0xffu;
    bus.bytes[CONDITION_POINTERS + 0x220u] = 0x12u;
    bus.bytes[CONDITION_POINTERS + 0x223u] = 0xffu;
    bus.bytes[CONDITION_POINTERS + 0x240u] = 0x13u;
    bus.bytes[CONDITION_POINTERS + 0x243u] = 0xffu;
    const Lufia2ExecutionResult result = Lufia2FieldCountGroupObjectConditions(
        &memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x8eb846u &&
        /* M=8 return: the byte count is 1; the previous A high byte stays 2. */
        cpu.accumulator == 0x0201u && cpu.x == 0x5678u && cpu.y == 0x1234u &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu &&
        child.select_calls == 4u && child.resolve_calls == 4u &&
        child.selected[0] == 0x0200u && child.selected[1] == 0x0203u &&
        child.selected[2] == 0x0220u;
    if (!ok) fprintf(stderr, "grouped flow=%u pc=%06x A=%04x X=%04x Y=%04x S=%04x DB=%02x calls=%u/%u selected=%04x,%04x,%04x\n",
        result.flow, result.pc, cpu.accumulator, cpu.x, cpu.y, cpu.stack,
        cpu.data_bank, child.select_calls, child.resolve_calls,
        child.selected[0], child.selected[1], child.selected[2]);
    free(bus.bytes);
    return ok;
}
int main(void) {
    const unsigned checks = (unsigned)RunLowMapCase() + (unsigned)RunGroupedListsCase();
    if (checks != 2u) {
        fprintf(stderr, "FAIL field group object-condition cases: %u/2 passed\n", checks);
        return 1;
    }
    printf("field group object-condition count checks: %u passed\n", checks);
    return 0;
}
