#include "core/cpu_internal.h"
#include "field/field_internal.h"
#include "lufia2/field_trigger_continuations.h"
#include "lufia2/field.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24 };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    uint32_t targets[3];
    uint16_t event_x, event_y;
    unsigned calls;
    uint8_t order_ok;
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
    if (state->calls < 3u) state->targets[state->calls] = target;
    if (target == 0x80e722u) {
        state->event_x = cpu->x;
        state->event_y = cpu->y;
    }
    ++state->calls;
    const uint8_t return_bank = cpu->program_bank;
    cpu->program_bank = (uint8_t)(target >> 16);
    if (frame_size == 3u) {
        cpu->program_bank = return_bank;
        SimulateRtlFrame(state->memory, cpu);
    } else {
        SimulateRtsFrame(state->memory, cpu);
    }
    return 1u;
}
int main(void) {
    Bus bus = {calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Lufia2CpuState cpu = {0};
    ChildState state = {&memory, {0u, 0u, 0u}, 0u, 0u, 0u, 0u};
    cpu.program_bank = 0x83u; cpu.data_bank = 0x83u; cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u; cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2FieldContinueTriggerChecks(
        &memory, &cpu, 0x83822au, Child, &state);
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY && result.pc == 0x83823bu &&
        state.calls == 3u && state.targets[0] == 0x83c0efu &&
        state.targets[1] == 0x80e722u && state.targets[2] == 0x80cbaeu &&
        state.event_x == 0u && state.event_y == 0u && cpu.x == 0u && cpu.y == 0u &&
        cpu.program_bank == 0x83u && cpu.data_bank == 0x83u && cpu.stack == 0x1ff0u;
    if (!ok) fprintf(stderr, "FAIL pending continuation: flow=%u pc=%06x calls=%u targets=%06x/%06x/%06x eventXY=%04x/%04x finalXY=%04x/%04x PB=%02x DB=%02x S=%04x\n",
        result.flow, result.pc, state.calls, state.targets[0], state.targets[1],
        state.targets[2], state.event_x, state.event_y, cpu.x, cpu.y,
        cpu.program_bank, cpu.data_bank, cpu.stack);
    free(bus.bytes);
    if (!ok) return 1;
    puts("pending-event continuation checks: 1 passed (start, reset event position, timer update order)");
    return 0;
}
