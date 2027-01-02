#include "core/cpu_internal.h"
#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24 };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Calls {
    const Lufia2Memory *memory;
    unsigned count;
    uint8_t masks[11];
    uint8_t recovery;
} Calls;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Calls *calls = context;
    if (frame_size != 3u || calls->count >= 22u) return 0u;
    const unsigned slot = calls->count / 2u;
    const uint32_t expected_target = (calls->count & 1u) ? 0x81b2b5u : 0x85d9c9u;
    const uint32_t expected_site = (calls->count & 1u)
        ? (calls->recovery ? 0x858fa7u : 0x8590d9u)
        : (calls->recovery ? 0x858f90u : 0x8590c2u);
    if (target != expected_target || site != expected_site) return 0u;
    if (calls->count & 1u) {
        calls->masks[slot] = (uint8_t)cpu->accumulator;
        cpu->x = 0u; /* no actor record is selected */
    } else {
        cpu->x = 0xf60cu;
    }
    ++calls->count;
    SimulateRtlFrame(calls->memory, cpu);
    return 1u;
}

static int Run(uint8_t recovery) {
    static const uint8_t expected_masks[11] = {
        0x10u, 0x08u, 0x04u, 0x02u, 0x01u,
        0xa0u, 0x90u, 0x88u, 0x84u, 0x82u, 0x81u
    };
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    Calls calls = { &memory, 0u, {0}, recovery };
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    const Lufia2ExecutionResult result = recovery
        ? Lufia2BattleRecoverStatuses(&memory, &cpu, Child, &calls)
        : Lufia2BattleExpireStatuses(&memory, &cpu, Child, &calls);
    const uint32_t expected_pc = recovery ? 0x858f89u : 0x8590bbu;
    int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == expected_pc &&
        calls.count == 22u && cpu.stack == 0x1ff0u && cpu.program_bank == 0x85u &&
        cpu.data_bank == 0x7eu && cpu.accumulator_is_8_bit && !cpu.index_is_8_bit &&
        !cpu.decimal && !cpu.direct_page;
    for (unsigned i = 0u; i < 11u; ++i)
        if (calls.masks[i] != expected_masks[i]) ok = 0;
    if (!ok) {
        fprintf(stderr, "status scan recovery=%u flow=%u pc=$%06X calls=%u mask0=$%02X mask10=$%02X\n",
                recovery, (unsigned)result.flow, result.pc, calls.count,
                calls.masks[0], calls.masks[10]);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    if (!Run(0u) || !Run(1u)) return 1;
    puts("battle empty status scans: expiry/recovery each visited 5 ally and 6 enemy masks with balanced child frames");
    return 0;
}
