#include "core/cpu_internal.h"
#include "lufia2/battle.h"
#include "system/wram.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    BUS_SIZE = 1 << 24,
    ACTION_WORK = WRAM_BATTLE_ACTION_WORK,
    ACTION_RESULT = WRAM_BATTLE_DISPATCH_TARGET_COUNT,
    ACTION_WORK_BYTE = WRAM_BATTLE_ACTION_WORK_BYTE,
    ACTOR_BASE = 0x7f3000u
};

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct ChildState {
    const Lufia2Memory *memory;
    unsigned calls;
} ChildState;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t ResolveTarget(void *context, Lufia2CpuState *cpu, uint32_t target,
                             uint32_t site, uint8_t frame_size) {
    ChildState *state = context;
    if (target != 0x85c168u || site != 0x85d0d7u || frame_size != 2u || state->calls++)
        return 0u;
    cpu->x = 0x3000u;
    SimulateRtsFrame(state->memory, cpu);
    return 1u;
}

static int RunCase(uint8_t action_flags, uint8_t actor_status,
                   uint8_t initial_result, uint8_t expected_result) {
    Bus bus = { calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    ChildState child = { &memory, 0u };
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7fu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    bus.bytes[ACTION_WORK_BYTE] = 0x5au;
    bus.bytes[ACTION_WORK + 2u] = 0x20u;
    bus.bytes[ACTION_WORK + 12u] = action_flags;
    bus.bytes[ACTOR_BASE + 0x0fu] = actor_status;
    bus.bytes[0x7f0000u + ACTION_RESULT] = initial_result;

    const Lufia2ExecutionResult result = Lufia2BattleApplyTargetAction(
        &memory, &cpu, ResolveTarget, &child);
    const uint8_t expected_flags = (uint8_t)(action_flags | 1u);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x85d115u &&
        child.calls == 1u && bus.bytes[0x7f0000u + ACTION_RESULT] == expected_result &&
        bus.bytes[ACTION_WORK + 12u] == expected_flags &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x85u && cpu.data_bank == 0x7fu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit && !cpu.decimal && !cpu.direct_page;
    if (!ok) {
        fprintf(stderr, "reject flags=$%02X status=$%02X flow=%u pc=$%06X calls=%u result=$%02X flags-out=$%02X\n",
                action_flags, actor_status, (unsigned)result.flow, result.pc, child.calls,
                bus.bytes[0x7f0000u + ACTION_RESULT], bus.bytes[ACTION_WORK + 12u]);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned passed = 0u;
    passed += (unsigned)RunCase(0x10u, 0x80u, 0x5au, 3u);
    passed += (unsigned)RunCase(0x20u, 0x40u, 0x5au, 2u);
    passed += (unsigned)RunCase(0x30u, 0xc0u, 0x5au, 3u); /* first reject wins */
    if (passed != 3u) return 1;
    puts("battle target-action reject gates: 3 synthetic cases passed");
    return 0;
}
