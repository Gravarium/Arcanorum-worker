#include "core/cpu_internal.h"
#include "lufia2/field.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, OBJECT_CONTROL_COUNT = 64 };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint8_t active[OBJECT_CONTROL_COUNT];
    uint8_t checked[OBJECT_CONTROL_COUNT];
    uint8_t applied[OBJECT_CONTROL_COUNT];
    unsigned control_checks;
    unsigned header_calls;
    unsigned region_calls;
    uint8_t pending_index;
} ChildState;
static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}
static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)site;
    if (target == 0x838ac9u) {
        const uint8_t index = (uint8_t)cpu->accumulator;
        if (index >= OBJECT_CONTROL_COUNT) return 0u;
        state->checked[index] = 1u;
        ++state->control_checks;
        LoadA8(cpu, state->active[index] ? 1u : 0u);
    } else if (target == 0x838848u) {
        state->pending_index = (uint8_t)cpu->accumulator;
        ++state->header_calls;
    } else if (target == 0x83873fu) {
        state->applied[state->pending_index] = 1u;
        ++state->region_calls;
    } else {
        return 0u;
    }
    if (frame_size == 3u) SimulateRtlFrame(state->memory, cpu);
    else SimulateRtsFrame(state->memory, cpu);
    return 1u;
}
static int RunCase(const uint8_t *active, unsigned active_count) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState child = {&memory, {0}, {0}, {0}, 0u, 0u, 0u, 0u};
    if (!bus.bytes) return 0;
    for (unsigned i = 0u; i < active_count; ++i)
        child.active[active[i]] = 1u;
    cpu.program_bank = 0x83u; cpu.data_bank = 0x7eu; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2FieldApplySavedObjectControls(
        &memory, &cpu, Child, &child);
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x83873eu &&
        child.control_checks == OBJECT_CONTROL_COUNT &&
        child.header_calls == active_count && child.region_calls == active_count &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu;
    for (unsigned index = 0u; index < OBJECT_CONTROL_COUNT; ++index) {
        const uint8_t expected_active = child.active[index];
        if (!child.checked[index] || child.applied[index] != expected_active)
            ok = 0;
    }
    free(bus.bytes);
    return ok;
}
int main(void) {
    static const uint8_t active[] = {0u, 17u, 63u};
    unsigned checks = 0u;
    checks += (unsigned)RunCase(NULL, 0u);
    checks += (unsigned)RunCase(active, sizeof active / sizeof active[0]);
    if (checks != 2u) {
        fprintf(stderr, "FAIL saved object-control cases: %u/2 passed\n", checks);
        return 1;
    }
    printf("saved object-control checks: %u passed (64 slots each)\n", checks);
    return 0;
}
