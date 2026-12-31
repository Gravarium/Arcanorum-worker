#include "core/cpu_internal.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, DP_CHECKSUM = 0x22u, SAVE_CHECKSUM = 0x7e3ffdu };

static const uint16_t kPartyRecords[7] = {
    0x0badu, 0x0c6bu, 0x0d29u, 0x0de7u, 0x0ea5u, 0x0f63u, 0x1021u
};

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    uint16_t checksum;
    unsigned default_init_calls;
    unsigned checksum_calls;
    unsigned unpack_calls;
    unsigned capsule_calls;
    unsigned mismatch_calls;
    unsigned child_calls;
} Trace;

static uint8_t Read(void *context, uint32_t address) {
    return ((Bus *)context)->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    ((Bus *)context)->bytes[address & 0x00ffffffu] = value;
}

static void Write24(Bus *bus, uint32_t address, uint32_t value) {
    for (unsigned byte = 0u; byte < 3u; ++byte)
        Write(bus, address + byte, (uint8_t)(value >> (8u * byte)));
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    ++trace->child_calls;
    if (target == 0x81ec56u) {
        ++trace->default_init_calls;
    } else if (target == 0x85de6cu) {
        ++trace->checksum_calls;
        Write((void *)trace->memory->context, DP_CHECKSUM,
              (uint8_t)trace->checksum);
        Write((void *)trace->memory->context, DP_CHECKSUM + 1u,
              (uint8_t)(trace->checksum >> 8u));
    } else if (target == 0x85c754u) {
        ++trace->unpack_calls;
    } else if (target == 0x85c8cfu) {
        ++trace->capsule_calls;
    } else if (target == 0x85c932u) {
        ++trace->mismatch_calls;
        (void)Lufia2SaveFlagPartyLevelMismatch(trace->memory, cpu);
    }

    if (frame_size == 2u)
        SimulateRtsFrame(trace->memory, cpu);
    else if (frame_size == 3u)
        SimulateRtlFrame(trace->memory, cpu);
    else {
        fprintf(stderr, "unexpected child frame %u at $%06x\n", frame_size, site);
        return 0u;
    }
    return 1u;
}

static int RunCase(int mismatch, int checksum_valid) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes)
        return 0;
    Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const uint16_t stored_checksum = 0x6a31u;
    Write(&bus, SAVE_CHECKSUM, (uint8_t)stored_checksum);
    Write(&bus, SAVE_CHECKSUM + 1u, (uint8_t)(stored_checksum >> 8u));

    for (unsigned member = 0u; member < 7u; ++member) {
        const uint32_t record = 0x7e0000u + kPartyRecords[member];
        const int flagged = mismatch && member == 3u;
        Write24(&bus, record + 0x5fu, flagged ? 0x010000u : 0u);
        Write24(&bus, record + 0x62u, flagged ? 0x010000u : 1u);
        Write(&bus, record + 0x0eu, flagged ? 20u : 1u);
    }

    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x85u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator_is_8_bit = 1u;
    cpu.index_is_8_bit = 0u;
    Trace trace = {
        .memory = &memory,
        .checksum = checksum_valid ? stored_checksum : 0x6a32u
    };
    const Lufia2ExecutionResult result =
        Lufia2SaveRestoreState(&memory, &cpu, Child, &trace);

    const int expected_restore = checksum_valid;
    const int expected_fallback = checksum_valid && mismatch;
    const int okay = result.flow == LUFIA2_EXECUTION_RETURNED &&
        result.pc == 0x85c753u &&
        trace.default_init_calls == (unsigned)(1 + expected_fallback) &&
        trace.checksum_calls == 1u &&
        trace.unpack_calls == (expected_restore ? 7u : 0u) &&
        trace.capsule_calls == (expected_restore ? 1u : 0u) &&
        trace.mismatch_calls == (expected_restore ? 7u : 0u) &&
        cpu.stack == 0x1ff0u && cpu.data_bank == 0x7eu;
    if (!okay)
        fprintf(stderr,
                "restore mismatch=%d checksum_valid=%d flow=%u pc=$%06x defaults=%u checksum=%u unpack=%u capsule=%u mismatch_checks=%u children=%u S=$%04x DB=$%02x\n",
                mismatch, checksum_valid, (unsigned)result.flow, result.pc,
                trace.default_init_calls, trace.checksum_calls, trace.unpack_calls,
                trace.capsule_calls, trace.mismatch_calls, trace.child_calls,
                cpu.stack, cpu.data_bank);
    free(bus.bytes);
    return okay;
}

int main(void) {
    if (!RunCase(0, 1) || !RunCase(1, 1) || !RunCase(1, 0))
        return 1;
    puts("save restore recovery checks: 3 passed (clean record, mismatch triggers default init, checksum mismatch skips restore)");
    return 0;
}
