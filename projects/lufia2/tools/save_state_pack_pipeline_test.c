#include "core/cpu_internal.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, CHILDREN = 9u };
typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint32_t targets[CHILDREN];
    uint32_t sites[CHILDREN];
    uint16_t cursors[CHILDREN];
    uint16_t records[CHILDREN];
    uint8_t frames[CHILDREN];
    unsigned count;
    unsigned unwind_at;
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
    trace->cursors[index] = cpu->x;
    trace->records[index] = (uint16_t)(Read((void *)trace->memory->context, 0x30u) |
        ((uint16_t)Read((void *)trace->memory->context, 0x31u) << 8u));
    trace->frames[index] = frame_size;
    if (trace->unwind_at == index + 1u) return 0u;
    if (index < 7u) cpu->x = (uint16_t)(cpu->x + 0x3du);
    else if (index == 7u) cpu->x = (uint16_t)(cpu->x + 0x17u);
    else {
        Write((void *)trace->memory->context, 0x22u, 0xefu);
        Write((void *)trace->memory->context, 0x23u, 0xbeu);
    }
    if (frame_size == 2u) SimulateRtsFrame(trace->memory, cpu);
    else if (frame_size == 3u) SimulateRtlFrame(trace->memory, cpu);
    else return 0u;
    return 1u;
}

static int Run(unsigned unwind_at) {
    static const uint32_t targets[CHILDREN] = {
        0x85ca22u, 0x85ca22u, 0x85ca22u, 0x85ca22u, 0x85ca22u,
        0x85ca22u, 0x85ca22u, 0x85cb7bu, 0x85de6cu
    };
    static const uint32_t sites[CHILDREN] = {
        0x85c9afu, 0x85c9b7u, 0x85c9bfu, 0x85c9c7u, 0x85c9cfu,
        0x85c9d7u, 0x85c9dfu, 0x85c9e7u, 0x85ca16u
    };
    static const uint16_t cursors[CHILDREN] = {
        0x3dbcu, 0x3df9u, 0x3e36u, 0x3e73u, 0x3eb0u,
        0x3eedu, 0x3f2au, 0x3f67u, 0x3fd9u
    };
    static const uint16_t records[CHILDREN] = {
        0x0badu, 0x0c6bu, 0x0d29u, 0x0de7u, 0x0ea5u,
        0x0f63u, 0x1021u, 0x119du, 0x119du
    };
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 0;
    static const uint8_t party_ids[4] = {0u, 0xffu, 1u, 0xffu};
    static const uint8_t expected_saved_header[5] = {7u, 0xffu, 1u, 0xffu, 0u};
    bus.bytes[0x7e0a7au] = 3u;
    bus.bytes[0x7e0a7fu] = 7u;
    for (unsigned slot = 0u; slot < 4u; ++slot)
        bus.bytes[0x7e0a7bu + slot] = party_ids[slot];
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    Trace trace = {.memory = &memory, .unwind_at = unwind_at};
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = 0x42u;
    cpu.x = 0x5678u;
    cpu.y = 0x9abcu;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    const uint8_t entry_status = PackStatus(&cpu);
    const Lufia2ExecutionResult result =
        Lufia2SavePackState(&memory, &cpu, Child, &trace);
    const unsigned expected_calls = unwind_at ? unwind_at : CHILDREN;
    int ok = trace.count == expected_calls;
    for (unsigned i = 0; ok && i < expected_calls; ++i)
        ok &= trace.targets[i] == targets[i] && trace.sites[i] == sites[i] &&
              trace.cursors[i] == cursors[i] && trace.records[i] == records[i] &&
              trace.frames[i] == (i == 8u ? 3u : 2u);
    if (unwind_at) {
        ok &= result.flow == LUFIA2_EXECUTION_CHILD_UNWOUND &&
              result.pc == sites[unwind_at - 1u];
    } else {
        ok &= result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x85ca21u &&
              cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu &&
              PackStatus(&cpu) == entry_status &&
              Read(&bus, 0x7e3ffdu) == 0xefu && Read(&bus, 0x7e3ffeu) == 0xbeu;
        for (unsigned byte = 0u; byte < 5u; ++byte)
            ok &= Read(&bus, 0x7e3bcdu + byte) == expected_saved_header[byte];
    }
    if (!ok)
        fprintf(stderr,
                "save-pack unwind=%u flow=%u pc=$%06X calls=%u S=$%04X DB=$%02X checksum=$%02X%02X\n",
                unwind_at, result.flow, result.pc, trace.count, cpu.stack,
                cpu.data_bank, Read(&bus, 0x7e3ffeu), Read(&bus, 0x7e3ffdu));
    free(bus.bytes);
    return ok;
}

int main(void) {
    unsigned passed = 0u;
    for (unsigned unwind_at = 0u; unwind_at <= CHILDREN; ++unwind_at)
        passed += (unsigned)Run(unwind_at);
    if (passed != CHILDREN + 1u) {
        fprintf(stderr, "save-state pack pipeline: %u/%u passed\n", passed,
                CHILDREN + 1u);
        return 1;
    }
    puts("save-state pack pipeline: 10 passed (field prefix, party-ID header order, seven party records, Capsule, tails, checksum, nine unwind boundaries)");
    return 0;
}
