#include "core/cpu_internal.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUS_SIZE = 1 << 24, CHILDREN = 3 };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint32_t targets[CHILDREN];
    uint32_t sites[CHILDREN];
    uint8_t frames[CHILDREN];
    unsigned count;
    unsigned unwind_at;
    unsigned checkpoints;
    uint32_t checkpoint_pc;
} Trace;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    if (trace->count >= CHILDREN) return 0u;
    const unsigned index = trace->count++;
    trace->targets[index] = target;
    trace->sites[index] = site;
    trace->frames[index] = frame_size;
    if (trace->unwind_at == index + 1u) return 0u;
    if (frame_size == 2u)
        SimulateRtsFrame(trace->memory, cpu);
    else if (frame_size == 3u)
        SimulateRtlFrame(trace->memory, cpu);
    else
        return 0u;
    return 1u;
}

static void Checkpoint(void *context, Lufia2CpuState *cpu, uint32_t pc) {
    Trace *trace = context;
    (void)cpu;
    ++trace->checkpoints;
    trace->checkpoint_pc = pc;
}

static int Run(unsigned unwind_at) {
    static const uint32_t targets[CHILDREN] = {0x8eba0du, 0x85c954u, 0x809184u};
    static const uint32_t sites[CHILDREN] = {0x8090d3u, 0x8090d7u, 0x8090dcu};
    static const uint8_t frames[CHILDREN] = {3u, 3u, 2u};
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Trace trace = {.memory = &memory, .unwind_at = unwind_at};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0x55u;
    cpu.x = 0x1234u;
    cpu.y = 0xabcdu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    cpu.carry = 1u;
    cpu.negative = 1u;
    /* C is cleared on entry; the final A pull derives N/Z from restored A. */
    cpu.carry = 0u;
    cpu.negative = 0u;
    cpu.zero = 0u;
    const uint8_t expected_status = PackStatus(&cpu);

    const Lufia2ExecutionResult result = Lufia2SaveGameFile(
        &memory, &cpu, Child, Checkpoint, &trace);
    const unsigned expected_calls = unwind_at ? unwind_at : CHILDREN;
    int ok = trace.count == expected_calls && trace.checkpoints == 1u &&
        trace.checkpoint_pc == 0x8090c9u;
    for (unsigned i = 0; i < expected_calls && i < CHILDREN; ++i)
        ok &= trace.targets[i] == targets[i] && trace.sites[i] == sites[i] &&
              trace.frames[i] == frames[i];
    if (unwind_at) {
        ok &= result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
              result.pc == sites[unwind_at - 1u];
    } else {
        ok &= result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x8090e4u &&
              cpu.accumulator == 0x55u && cpu.x == 0x1234u && cpu.y == 0xabcdu &&
              cpu.data_bank == 0x7eu && cpu.stack == 0x1ff0u &&
              PackStatus(&cpu) == expected_status;
    }
    if (!ok)
        fprintf(stderr,
                "save pipeline unwind=%u flow=%u pc=$%06X children=%u checkpoint=%u A=$%04X X=$%04X Y=$%04X DB=$%02X S=$%04X P=$%02X expectedP=$%02X\n",
                unwind_at, result.flow, result.pc, trace.count, trace.checkpoints,
                cpu.accumulator, cpu.x, cpu.y, cpu.data_bank, cpu.stack,
                PackStatus(&cpu), expected_status);
    free(bus.bytes);
    return ok;
}

static int RunRejected(uint8_t decimal, uint8_t missing_child) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Trace trace = {.memory = &memory};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0x55u;
    cpu.x = 0x1234u;
    cpu.y = 0xabcdu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.decimal = decimal;
    const Lufia2CpuState before = cpu;
    const Lufia2ExecutionResult result = Lufia2SaveGameFile(
        &memory, &cpu, missing_child ? NULL : Child, Checkpoint, &trace);
    Lufia2CpuState expected = before;
    expected.resume_pc = 0x8090c9u;
    const int ok = result.flow == LUFIA2_EXECUTION_BOUNDARY &&
        result.pc == 0x8090c9u && trace.count == 0u &&
        trace.checkpoints == 0u && memcmp(&cpu, &expected, sizeof(cpu)) == 0;
    if (!ok)
        fprintf(stderr,
                "save pipeline reject decimal=%u missing_child=%u flow=%u pc=$%06X calls=%u checkpoint=%u S=$%04X\n",
                decimal, missing_child, result.flow, result.pc, trace.count,
                trace.checkpoints, cpu.stack);
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned passed = 0u;
    for (unsigned unwind_at = 0; unwind_at <= CHILDREN; ++unwind_at)
        passed += (unsigned)Run(unwind_at);
    passed += (unsigned)RunRejected(0u, 1u);
    passed += (unsigned)RunRejected(1u, 0u);
    if (passed != CHILDREN + 3u) {
        fprintf(stderr, "save-game file pipeline: %u/%u passed\n", passed,
                CHILDREN + 3u);
        return 1;
    }
    puts("save-game file pipeline: 6 passed (capture→pack→write order, checkpoint, three child-unwind boundaries, caller state, no-child/decimal gates)");
    return 0;
}
