#include "core/cpu_internal.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1 << 24 };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint32_t targets[2];
    uint32_t sites[2];
    unsigned children;
    unsigned checkpoints;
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
    if (frame_size != 3u || trace->children >= 2u) return 0u;
    trace->targets[trace->children] = target;
    trace->sites[trace->children] = site;
    ++trace->children;
    SimulateRtlFrame(trace->memory, cpu);
    return 1u;
}

static uint8_t StopBeforeLoad(void *context, Lufia2CpuState *cpu,
                              uint32_t pc) {
    Trace *trace = context;
    (void)cpu;
    if (pc != 0x80942eu) return 0u;
    ++trace->checkpoints;
    return 0u;
}

static int Run(uint8_t song_id, Lufia2ExecutionFlow expected_flow,
               uint32_t expected_pc, unsigned expected_checkpoints) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Trace trace = {.memory = &memory};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = song_id;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const Lufia2ExecutionResult result = Lufia2LoadSong(
        &memory, &cpu, Child, StopBeforeLoad, &trace);
    const int ok = result.flow == expected_flow && result.pc == expected_pc &&
        trace.children == 2u && trace.targets[0] == 0x809528u &&
        trace.targets[1] == 0x8095d2u && trace.sites[0] == 0x809421u &&
        trace.sites[1] == 0x809425u && trace.checkpoints == expected_checkpoints &&
        cpu.carry == (song_id >= 100u) && cpu.accumulator == song_id &&
        cpu.data_bank == 0x80u && cpu.program_bank == 0x80u && cpu.stack == 0x1ff0u;
    if (!ok) {
        fprintf(stderr,
                "song id %u flow=%u pc=$%06X children=%u checkpoint=%u C=%u A=%02X DB=$%02X S=$%04X\n",
                song_id, result.flow, result.pc, trace.children, trace.checkpoints,
                cpu.carry, A8(&cpu), cpu.data_bank, cpu.stack);
    }
    free(bus.bytes);
    return ok;
}

int main(void) {
    if (!Run(99u, LUFIA2_EXECUTION_CHILD_UNWOUND, 0x80942eu, 1u) ||
        !Run(100u, LUFIA2_EXECUTION_RETURNED, 0x80944du, 0u) ||
        !Run(0xffu, LUFIA2_EXECUTION_RETURNED, 0x80944du, 0u)) {
        fprintf(stderr, "music song ID gate: failed\n");
        return 1;
    }
    puts("music song ID gate: 3 passed (99 checkpoint path; 100/255 reject before load)");
    return 0;
}
