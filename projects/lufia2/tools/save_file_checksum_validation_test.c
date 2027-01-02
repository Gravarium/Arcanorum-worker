#include "core/cpu_internal.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, SRAM_BASE = 0x700000u,
       FILE_BYTES = 0x0800u, FILE_INDEX = 2u,
       FILE_BASE = SRAM_BASE + FILE_INDEX * FILE_BYTES };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace {
    const Lufia2Memory *memory;
    unsigned checksum_calls;
    unsigned resolver_calls;
    uint8_t malformed;
} Trace;

static uint8_t Read(void *context, uint32_t address) {
    Bus *bus = context;
    return bus->bytes[address & 0x00ffffffu];
}

static void Write(void *context, uint32_t address, uint8_t value) {
    Bus *bus = context;
    bus->bytes[address & 0x00ffffffu] = value;
}

static uint8_t Child(void *context, Lufia2CpuState *cpu, uint32_t target,
                     uint32_t site, uint8_t frame_size) {
    Trace *trace = context;
    (void)site;
    if (target == 0x8091d3u) {
        ++trace->resolver_calls;
        const Lufia2ExecutionResult resolved =
            Lufia2ResolveSaveFileAddress(trace->memory, cpu);
        if (resolved.flow != LUFIA2_EXECUTION_RETURNED) trace->malformed = 1u;
    } else if (target == 0x8090fcu) {
        ++trace->checksum_calls;
        const Lufia2ExecutionResult checksum =
            Lufia2SaveFileChecksum(trace->memory, cpu, Child, trace);
        if (checksum.flow != LUFIA2_EXECUTION_RETURNED) trace->malformed = 1u;
    } else trace->malformed = 1u;
    if (frame_size == 2u) SimulateRtsFrame(trace->memory, cpu);
    else trace->malformed = 1u;
    return trace->malformed ? 0u : 1u;
}

static int Run(const Lufia2Memory *memory, Bus *bus, uint16_t stored,
               uint8_t expected_mismatch) {
    bus->bytes[FILE_BASE + 2u] = (uint8_t)stored;
    bus->bytes[FILE_BASE + 3u] = (uint8_t)(stored >> 8u);
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = FILE_INDEX;
    cpu.accumulator_is_8_bit = 1u;
    Trace trace = {.memory = memory};
    const Lufia2ExecutionResult result = Lufia2ValidateSaveFileChecksum(
        memory, &cpu, Child, &trace);
    return result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x8090fbu &&
        !trace.malformed && trace.checksum_calls == 1u &&
        trace.resolver_calls == 2u && cpu.carry == expected_mismatch &&
        cpu.stack == 0x1ff0u && cpu.program_bank == 0x80u &&
        cpu.data_bank == 0x7eu && cpu.accumulator_is_8_bit &&
        !cpu.index_is_8_bit;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    for (unsigned offset = 0u; offset < FILE_BYTES; ++offset)
        bus.bytes[FILE_BASE + offset] = (uint8_t)(offset * 31u + (offset >> 1u));
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = FILE_INDEX;
    cpu.accumulator_is_8_bit = 1u;
    Trace trace = {.memory = &memory};
    const Lufia2ExecutionResult checksum =
        Lufia2SaveFileChecksum(&memory, &cpu, Child, &trace);
    const uint16_t expected = (uint16_t)(bus.bytes[0x56u] |
        ((uint16_t)bus.bytes[0x57u] << 8u));
    int okay = checksum.flow == LUFIA2_EXECUTION_RETURNED &&
        trace.resolver_calls == 1u && !trace.malformed &&
        Run(&memory, &bus, expected, 0u) &&
        Run(&memory, &bus, (uint16_t)(expected ^ 1u), 1u);
    free(bus.bytes);
    if (!okay) return 1;
    puts("save checksum validation checks: passed (actual checksum match and mismatch, slot resolver and return state)");
    return 0;
}
