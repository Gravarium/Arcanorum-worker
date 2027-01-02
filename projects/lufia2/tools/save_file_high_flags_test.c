#include "core/cpu_internal.h"
#include "lufia2/system.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

enum { BUS_SIZE = 1u << 24, SRAM_BASE = 0x700000u, FILE_BYTES = 0x0800u };

typedef struct Bus { uint8_t *bytes; } Bus;
typedef struct Trace { const Lufia2Memory *memory; unsigned resolver_calls; uint8_t malformed; } Trace;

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
    if (target != 0x8091d3u || frame_size != 2u) trace->malformed = 1u;
    else {
        ++trace->resolver_calls;
        const Lufia2ExecutionResult result =
            Lufia2ResolveSaveFileAddress(trace->memory, cpu);
        if (result.flow != LUFIA2_EXECUTION_RETURNED) trace->malformed = 1u;
    }
    SimulateRtsFrame(trace->memory, cpu);
    return trace->malformed ? 0u : 1u;
}

static int Run(const Lufia2Memory *memory, Bus *bus, uint8_t index,
               uint8_t header, uint8_t expected_carry) {
    bus->bytes[SRAM_BASE + (unsigned)index * FILE_BYTES] = header;
    Lufia2CpuState cpu = {0};
    cpu.program_bank = 0x80u;
    cpu.data_bank = 0x7eu;
    cpu.stack = 0x1ff0u;
    cpu.accumulator = index;
    cpu.x = 0x3489u;
    cpu.accumulator_is_8_bit = 1u;
    Trace trace = {.memory = memory};
    const Lufia2ExecutionResult result =
        Lufia2SaveTestFileHighFlags(memory, &cpu, Child, &trace);
    return result.flow == LUFIA2_EXECUTION_RETURNED && result.pc == 0x809072u &&
        !trace.malformed && trace.resolver_calls == 1u &&
        cpu.carry == expected_carry && cpu.x == 0x3489u && cpu.stack == 0x1ff0u &&
        cpu.program_bank == 0x80u && cpu.data_bank == 0x7eu &&
        cpu.accumulator_is_8_bit && !cpu.index_is_8_bit;
}

int main(void) {
    Bus bus = {.bytes = calloc(BUS_SIZE, 1u)};
    if (!bus.bytes) return 2;
    const Lufia2Memory memory = {Read, Write, &bus, NULL, NULL};
    const int okay = Run(&memory, &bus, 0u, 0x00u, 0u) &&
        Run(&memory, &bus, 1u, 0x0fu, 0u) &&
        Run(&memory, &bus, 2u, 0x10u, 1u) &&
        Run(&memory, &bus, 3u, 0xf5u, 1u);
    free(bus.bytes);
    if (!okay) return 1;
    puts("save high-flags checks: passed (all four slot bases, high-nibble gate and register return)");
    return 0;
}
