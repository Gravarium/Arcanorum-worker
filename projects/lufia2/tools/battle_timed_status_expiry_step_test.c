#include "core/cpu_internal.h"
#include "lufia2/battle.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24, ACTOR = 0x7e3000u, EFFECT_RECORD = 0x7e4000u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Calls {
    const Lufia2Memory *memory;
    unsigned count;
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
    static const uint32_t targets[6] = {
        0x85d9c9u, 0x81b2b5u, 0x81b2dbu, 0x859150u, 0x859173u, 0x859114u
    };
    static const uint32_t sites[6] = {
        0x8590c2u, 0x8590d9u, 0x8590f0u, 0x859106u, 0x85910cu, 0x859110u
    };
    static const uint8_t frames[6] = {3u, 3u, 3u, 3u, 3u, 2u};
    if (calls->count >= 6u || target != targets[calls->count] ||
        site != sites[calls->count] || frame_size != frames[calls->count])
        return 0u;
    if (calls->count == 0u) cpu->x = 0xf60cu;
    if (calls->count == 1u) cpu->x = 0x3000u;
    if (calls->count == 2u) cpu->x = 0x4000u;
    ++calls->count;
    if (frame_size == 2u) SimulateRtsFrame(calls->memory, cpu);
    else SimulateRtlFrame(calls->memory, cpu);
    return 1u;
}

static int Run(uint8_t timer, uint8_t expected_status, unsigned expected_calls) {
    Bus bus = { .bytes = calloc(BUS_SIZE, 1u) };
    if (!bus.bytes) return 0;
    const Lufia2Memory memory = { Read, Write, &bus, NULL, NULL };
    Lufia2CpuState cpu = { 0 };
    Calls calls = { &memory, 0u };
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    bus.bytes[0u] = 1u; /* selected actor marker */
    bus.bytes[ACTOR + 0x0fu] = 0x80u; /* timed status, not downed */
    bus.bytes[EFFECT_RECORD + 6u] = timer;

    const Lufia2ExecutionResult result = Lufia2BattleTickStatusMessage(
        &memory, &cpu, Child, &calls);
    const int ok = result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x859113u &&
        calls.count == expected_calls && bus.bytes[ACTOR + 0x0fu] == expected_status &&
        bus.bytes[EFFECT_RECORD + 6u] == (uint8_t)(timer - 1u) &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x85u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit && !cpu.decimal && !cpu.direct_page;
    if (!ok) {
        fprintf(stderr, "timed status timer=%u flow=%u pc=$%06X calls=%u status=$%02X record_timer=%u\n",
                timer, (unsigned)result.flow, result.pc, calls.count,
                bus.bytes[ACTOR + 0x0fu], bus.bytes[EFFECT_RECORD + 6u]);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    if (!Run(2u, 0x80u, 3u) || !Run(1u, 0x00u, 6u)) return 1;
    puts("timed status expiry: nonzero timer preserves bit; zero timer clears bit and queues name/phrase/message");
    return 0;
}
