#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, ACTION_WORK = 0x7ff44e, SCRIPT_CONTEXT = 0x0a13, BIAS_RESULT = 0x09fc };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState { const Lufia2Memory *memory; uint8_t results[2]; unsigned bias_calls; unsigned actor_lookups; } ChildState;
static uint8_t Read(void *ctx, uint32_t address) { return ((Bus *)ctx)->bytes[address & 0x00ffffffu]; }
static void Write(void *ctx, uint32_t address, uint8_t value) { ((Bus *)ctx)->bytes[address & 0x00ffffffu] = value; }
static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target, uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    (void)site;
    if (target == 0x85d080u) {
        if (state->bias_calls >= 2u) return 0u;
        LoadA8(cpu, state->results[state->bias_calls++]);
    } else if (target == 0x85c168u) {
        ++state->actor_lookups;
        cpu->x = 0x3000u;
    } else return 0u;
    if (frame_size == 2u) SimulateRtsFrame(state->memory, cpu);
    else SimulateRtlFrame(state->memory, cpu);
    return 1u;
}
static uint16_t Read16(Bus *bus, uint32_t address) {
    return (uint16_t)(bus->bytes[address & 0x00ffffffu] |
        ((uint16_t)bus->bytes[(address + 1u) & 0x00ffffffu] << 8));
}
static int RunCase(uint8_t script_context, uint8_t action_flags, uint8_t target_bias_flag,
                   uint16_t expected, unsigned expected_resolver_calls) {
    Bus bus = { calloc(BUS_SIZE, 1u) };
    Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    ChildState child = { &memory, {1u, 1u}, 0u, 0u };
    if (!bus.bytes) return 0;
    cpu.program_bank = 0x85u;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[SCRIPT_CONTEXT] = script_context;
    bus.bytes[ACTION_WORK] = 0x02u;
    bus.bytes[ACTION_WORK + 2u] = 0x05u;
    bus.bytes[ACTION_WORK + 12u] = action_flags;
    bus.bytes[0x3010u] = target_bias_flag;
    const Lufia2ExecutionResult result = Lufia2BattleCalculateActionBias(&memory, &cpu, Child, &child);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x85d07fu &&
        Read16(&bus, ACTION_WORK + 4u) == expected &&
        child.bias_calls == expected_resolver_calls && child.actor_lookups == 1u &&
        bus.bytes[BIAS_RESULT] == ((expected_resolver_calls == 2u && !(action_flags & 0x40u)) ? 0x80u : 0u);
    free(bus.bytes);
    return ok;
}
int main(void) {
    unsigned checks = 0u;
    checks += (unsigned)RunCase(1u, 0u, 1u, 0x00e0u, 2u); /* (1+1)*64 + $60 */
    checks += (unsigned)RunCase(1u, 0u, 0u, 0x0080u, 2u); /* bias only */
    checks += (unsigned)RunCase(1u, 0x40u, 1u, 0x0060u, 0u); /* compute disabled, target offset retained */
    checks += (unsigned)RunCase(1u, 0x80u, 1u, 0x0080u, 2u); /* $60 addition disabled */
    checks += (unsigned)RunCase(0u, 0u, 0u, 0u, 0u); /* no script-context bias */
    if (checks != 5u) {
        fprintf(stderr, "FAIL action bias cases: %u/5 passed\n", checks);
        return 1;
    }
    printf("battle action bias checks: %u passed\n", checks);
    return 0;
}
